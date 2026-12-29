#include "signature_carver.h"
#include <algorithm>
#include <array>
#include <limits>
namespace recoverysuite::recovery {
namespace {
// Contiguous window over the unconsumed source bytes. Dropping bytes from the
// front only moves an index, so skipping a candidate one byte at a time does
// not shift the whole window (up to 16 MiB) each time.
class PendingBytes {
public:
  using iterator = std::vector<uint8_t>::iterator;
  iterator begin() { return data_.begin() + static_cast<std::ptrdiff_t>(head_); }
  iterator end() { return data_.end(); }
  size_t size() const { return data_.size() - head_; }
  bool empty() const { return !size(); }
  uint8_t operator[](size_t at) const { return data_[head_ + at]; }
  void append(const uint8_t *first, const uint8_t *last) {
    // Reclaim dropped space only once it outweighs what has to be moved.
    if (head_ >= size()) {
      data_.erase(data_.begin(), begin());
      head_ = 0;
    }
    data_.insert(data_.end(), first, last);
  }
  void drop(size_t count) { head_ += count; }

private:
  std::vector<uint8_t> data_;
  size_t head_ = 0;
};
} // namespace
CarvingSummary carveSignatures(
    disk::IDiskReader &reader, uint64_t startSector, uint64_t numSectors,
    const std::function<void(const std::string &, const std::vector<uint8_t> &)>
        &onItem,
    const std::function<void(uint64_t)> &onProgress,
    const std::function<bool()> &cancelled,
    const std::function<void(uint64_t, const std::string &,
                             const std::vector<uint8_t> &)> &onLocated,
    CarvingCheckpoint *checkpoint) {
  const uint64_t sectorSize = reader.getSectorSize(),
                 total = reader.getTotalSectors();
  if (!reader.isOpen() || !sectorSize || sectorSize > 65536 || !numSectors ||
      startSector >= total || numSectors > total - startSector ||
      startSector > std::numeric_limits<uint64_t>::max() / sectorSize ||
      numSectors >
          std::numeric_limits<uint64_t>::max() / sectorSize - startSector)
    throw std::invalid_argument("Invalid carving range");
  constexpr size_t kChunkBytes = 64 * 1024,
                   kMaximumCandidate = 16 * 1024 * 1024;
  const std::array<std::vector<uint8_t>, 3> headers{
      {{0xFF, 0xD8, 0xFF}, {'%', 'P', 'D', 'F', '-'}, {'P', 'K', 3, 4}}};
  const std::array<std::vector<uint8_t>, 3> endings{
      {{0xFF, 0xD9}, {'%', '%', 'E', 'O', 'F'}, {'P', 'K', 5, 6}}};
  const std::array<const char *, 3> extensions{{"jpg", "pdf", "zip"}};
  CarvingSummary summary;
  PendingBytes pending;
  // Per signature kind, no end marker starts between the last searched
  // candidate and this source offset, so later candidates resume from here
  // instead of rescanning the window.
  std::array<uint64_t, 3> noEndingBefore{};
  uint64_t pendingOffset = checkpoint ? checkpoint->offset : 0;
  if (pendingOffset > numSectors * sectorSize)
    throw std::invalid_argument("Invalid carving checkpoint");
  summary.foundItems = checkpoint ? checkpoint->foundItems : 0;
  summary.processedBytes = pendingOffset / sectorSize * sectorSize;
  bool firstRead = true;
  size_t activeKind = headers.size(), endSearchFrom = 0;
  const auto shouldCancel = [&] { return cancelled && cancelled(); };
  for (uint64_t sector = pendingOffset / sectorSize; sector < numSectors;) {
    if (shouldCancel()) {
      summary.cancelled = true;
      return summary;
    }
    const uint64_t count =
        std::min<uint64_t>(numSectors - sector, kChunkBytes / sectorSize);
    std::vector<std::byte> bytes;
    if (!reader.readSectors(startSector + sector, count, bytes) ||
        bytes.size() != count * sectorSize)
      throw disk::DiskException("Short read while carving image");
    const auto skip = firstRead ? pendingOffset % sectorSize : 0;
    firstRead = false;
    const auto *raw = reinterpret_cast<const uint8_t *>(bytes.data());
    pending.append(raw + skip, raw + bytes.size());
    sector += count;
    summary.processedBytes += bytes.size();
    while (!pending.empty()) {
      if (shouldCancel()) {
        summary.cancelled = true;
        return summary;
      }
      if (activeKind == headers.size()) {
        // One pass for all three signatures; their first bytes differ.
        size_t first = pending.size();
        for (size_t at = 0; at < pending.size(); ++at) {
          const uint8_t lead = pending[at];
          const size_t candidate = lead == 0xFF  ? 0
                                   : lead == '%' ? 1
                                   : lead == 'P' ? 2
                                                 : headers.size();
          if (candidate == headers.size() ||
              pending.size() - at < headers[candidate].size() ||
              !std::equal(headers[candidate].begin(), headers[candidate].end(),
                          pending.begin() + static_cast<std::ptrdiff_t>(at)))
            continue;
          first = at;
          activeKind = candidate;
          break;
        }
        if (first == pending.size()) {
          if (pending.size() > 4) {
            pendingOffset += pending.size() - 4;
            pending.drop(pending.size() - 4);
          }
          break;
        }
        pendingOffset += first;
        pending.drop(first);
        endSearchFrom = headers[activeKind].size();
        if (noEndingBefore[activeKind] > pendingOffset + endSearchFrom)
          endSearchFrom = std::min(
              pending.size(),
              static_cast<size_t>(noEndingBefore[activeKind] - pendingOffset));
      }
      const size_t kind = activeKind;
      auto end = std::search(
          pending.begin() + static_cast<std::ptrdiff_t>(endSearchFrom),
          pending.end(), endings[kind].begin(), endings[kind].end());
      endSearchFrom =
          end == pending.end()
              ? std::max(headers[kind].size(),
                         pending.size() - (endings[kind].size() - 1))
              : static_cast<size_t>(end - pending.begin());
      noEndingBefore[kind] = pendingOffset + endSearchFrom;
      size_t length = end == pending.end()
                          ? 0
                          : static_cast<size_t>(end - pending.begin()) +
                                endings[kind].size();
      // PDF writers end the file with "%%EOF" plus an optional end-of-line
      // marker (CR, LF or CRLF); keep it so the carved file matches the original.
      if (length && kind == 1 && sector < numSectors &&
          pending.size() < length + 2) {
        length = 0; // the end-of-line may be in the next read
      } else if (length && kind == 1) {
        if (length < pending.size() && pending[length] == '\r')
          ++length;
        if (length < pending.size() && pending[length] == '\n')
          ++length;
      }
      if (length && kind == 2) {
        const size_t record = length - 4;
        if (pending.size() < record + 22)
          length = 0;
        else {
          const size_t comment =
              pending[record + 20] | (size_t{pending[record + 21]} << 8);
          length = record + 22 + comment;
          if (length > pending.size())
            length = 0;
        }
      }
      if (length && length <= kMaximumCandidate) {
        const std::vector<uint8_t> data(
            pending.begin(),
            pending.begin() + static_cast<std::ptrdiff_t>(length));
        const auto name = "carved_" + std::to_string(summary.foundItems) + "." +
                          extensions[kind];
        if (onLocated)
          onLocated(pendingOffset, name, data);
        if (onItem)
          onItem(name, data);
        ++summary.foundItems;
        pendingOffset += length;
        pending.drop(length);
        activeKind = headers.size();
        endSearchFrom = 0;
      } else if (pending.size() > kMaximumCandidate) {
        ++summary.skippedCandidates;
        ++pendingOffset;
        pending.drop(1);
        activeKind = headers.size();
        endSearchFrom = 0;
      } else
        break;
    }
    if (checkpoint)
      *checkpoint = {pendingOffset, summary.foundItems};
    if (onProgress)
      onProgress(summary.processedBytes);
  }
  if (shouldCancel())
    summary.cancelled = true;
  if (activeKind != headers.size())
    ++summary.skippedCandidates;
  if (!summary.cancelled && checkpoint)
    *checkpoint = {numSectors * sectorSize, summary.foundItems};
  return summary;
}
} // namespace recoverysuite::recovery
