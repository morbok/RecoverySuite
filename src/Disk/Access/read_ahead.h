#pragma once
#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <exception>
#include <functional>
#include <future>
#include <iterator>
#include <map>
#include <memory>
#include <new>
#include <utility>

namespace recoverysuite::disk {

// Buffer alignment required by uncached (O_DIRECT) device reads.
inline constexpr std::align_val_t kReadAlignment{4096};
struct AlignedDelete {
  void operator()(std::byte *data) const noexcept {
    ::operator delete(data, kReadAlignment);
  }
};
using AlignedBuffer = std::unique_ptr<std::byte, AlignedDelete>;
inline AlignedBuffer alignedBuffer(size_t length) {
  return AlignedBuffer(
      static_cast<std::byte *>(::operator new(length, kReadAlignment)));
}

// RAM cache for a read-only source. Sequential readers are served from large
// chunks that are loaded in the background ahead of them; isolated reads go
// straight to the source. After the first failed chunk the cache switches off,
// so a damaged disk sees exactly the small reads its caller asked for.
//
// read() must not be called concurrently. `fetch` must be safe to call from
// several threads, and must fill the whole range or return false.
class ReadAhead {
public:
  using Fetch = std::function<bool(uint64_t offset, std::byte *out,
                                   size_t length)>;
  ReadAhead(Fetch fetch, uint64_t size, size_t chunkBytes = 8 * 1024 * 1024,
            size_t capacityBytes = 512 * 1024 * 1024, unsigned chunksAhead = 4)
      : fetch_(std::move(fetch)), size_(size), chunk_(chunkBytes),
        capacity_(capacityBytes), ahead_(chunksAhead) {
    streams_.fill(UINT64_MAX);
  }

  // `out` must be aligned to kReadAlignment and the range must be in bounds.
  bool read(uint64_t offset, std::byte *out, size_t length) {
    if (disabled_)
      return fetch_(offset, out, length);
    const bool sequential = follow(offset, length);
    if (!sequential && !covering(offset))
      return fetch_(offset, out, length);
    try {
      size_t done = 0;
      while (done < length) {
        const uint64_t at = offset + done;
        Chunk *chunk = covering(at);
        if (!chunk)
          chunk = load(at);
        if (!chunk->ready.get())
          return disable(offset, out, length);
        chunk->used = ++clock_;
        const size_t skip = size_t(at - chunk->start);
        const size_t n = std::min(length - done, chunk->length - skip);
        std::memcpy(out + done, chunk->data.get() + skip, n);
        done += n;
      }
      if (sequential)
        prefetch(offset + length);
      return true;
    } catch (const std::exception &) {
      // Out of memory or no thread available: continue without caching.
      return disable(offset, out, length);
    }
  }

private:
  struct Chunk {
    uint64_t start = 0;
    size_t length = 0;
    uint64_t used = 0;
    AlignedBuffer data;
    // Declared after data: destroying it waits for the load, which writes data.
    std::shared_future<bool> ready;
  };

  bool disable(uint64_t offset, std::byte *out, size_t length) {
    disabled_ = true;
    chunks_.clear();
    bytes_ = 0;
    return fetch_(offset, out, length);
  }
  // Tracks a few interleaved sequential readers.
  bool follow(uint64_t offset, size_t length) {
    for (auto &end : streams_)
      if (end == offset) {
        end = offset + length;
        return true;
      }
    streams_[next_++ % streams_.size()] = offset + length;
    return false;
  }
  Chunk *covering(uint64_t at) {
    auto it = chunks_.upper_bound(at);
    if (it == chunks_.begin())
      return nullptr;
    Chunk *chunk = std::prev(it)->second.get();
    return at - chunk->start < chunk->length ? chunk : nullptr;
  }
  Chunk *load(uint64_t start) {
    // Stop where the next cached chunk begins, so nothing is read twice.
    const auto next = chunks_.upper_bound(start);
    const uint64_t end = next == chunks_.end() ? size_ : next->first;
    const size_t length =
        static_cast<size_t>(std::min<uint64_t>(chunk_, end - start));
    evict(length);
    auto chunk = std::make_unique<Chunk>();
    chunk->start = start;
    chunk->length = length;
    chunk->used = ++clock_;
    chunk->data = alignedBuffer(length);
    std::byte *data = chunk->data.get();
    chunk->ready = std::async(std::launch::async, [this, start, data, length] {
                     return fetch_(start, data, length);
                   }).share();
    Chunk *result = chunk.get();
    bytes_ += length;
    chunks_[start] = std::move(chunk);
    return result;
  }
  void evict(size_t incoming) {
    while (!chunks_.empty() && bytes_ + incoming > capacity_) {
      auto oldest = chunks_.end();
      for (auto it = chunks_.begin(); it != chunks_.end(); ++it)
        if (it->second->ready.wait_for(std::chrono::seconds(0)) ==
                std::future_status::ready &&
            (oldest == chunks_.end() || it->second->used < oldest->second->used))
          oldest = it;
      if (oldest == chunks_.end())
        return;
      bytes_ -= oldest->second->length;
      chunks_.erase(oldest);
    }
  }
  void prefetch(uint64_t from) {
    const uint64_t limit = from + uint64_t{chunk_} * ahead_;
    for (uint64_t at = from; at < size_ && at < limit;) {
      Chunk *chunk = covering(at);
      if (!chunk)
        chunk = load(at);
      at = chunk->start + chunk->length;
    }
  }

  Fetch fetch_;
  uint64_t size_;
  size_t chunk_, capacity_;
  unsigned ahead_;
  std::array<uint64_t, 4> streams_{};
  size_t next_ = 0, bytes_ = 0;
  uint64_t clock_ = 0;
  bool disabled_ = false;
  // Last member: destroyed first, joining loads while fetch_ is still alive.
  std::map<uint64_t, std::unique_ptr<Chunk>> chunks_;
};

} // namespace recoverysuite::disk
