#include "Disk/Access/read_ahead.h"
#include <atomic>
#include <cassert>
#include <mutex>
#include <vector>

using namespace recoverysuite::disk;

namespace {
std::byte expected(uint64_t offset) {
  return static_cast<std::byte>(offset * 7 + offset / 251);
}

struct Source {
  uint64_t size = 1 << 20;
  uint64_t bad = UINT64_MAX;
  std::atomic<unsigned> calls{0};
  ReadAhead::Fetch fetch() {
    return [this](uint64_t offset, std::byte *out, size_t length) {
      ++calls;
      assert(offset + length <= size);
      if (bad >= offset && bad < offset + length)
        return false;
      for (size_t i = 0; i < length; ++i)
        out[i] = expected(offset + i);
      return true;
    };
  }
};

bool check(ReadAhead &cache, uint64_t offset, size_t length) {
  const auto buffer = alignedBuffer(length);
  if (!cache.read(offset, buffer.get(), length))
    return false;
  for (size_t i = 0; i < length; ++i)
    assert(buffer.get()[i] == expected(offset + i));
  return true;
}
} // namespace

int main() {
  { // sequential reads are served from chunks, including straddling ones
    Source source;
    ReadAhead cache(source.fetch(), source.size, 65536, 4 * 65536, 2);
    for (uint64_t at = 0; at < source.size; at += 6144)
      assert(check(cache, at,
                   size_t(std::min<uint64_t>(6144, source.size - at))));
    assert(source.calls < 30);
    assert(check(cache, 512, 4096)); // evicted and read again
  }
  { // a bad sector fails only the reads that cover it
    Source source;
    source.bad = 300000;
    ReadAhead cache(source.fetch(), source.size, 65536, 4 * 65536, 2);
    for (uint64_t at = 0; at < source.size; at += 4096) {
      const bool covers = source.bad >= at && source.bad < at + 4096;
      assert(check(cache, at, 4096) == !covers);
    }
  }
  { // a chunk loaded in front of a cached one stops where that one begins
    std::mutex mutex;
    std::vector<unsigned> loads(1 << 20, 0); // chunk loads of each byte
    {
      ReadAhead cache(
          [&](uint64_t offset, std::byte *out, size_t length) {
            std::lock_guard lock(mutex);
            if (length > 4096) // smaller reads bypass the cache
              for (size_t i = 0; i < length; ++i)
                ++loads[offset + i];
            std::memset(out, 0, length);
            return true;
          },
          loads.size(), 65536, loads.size(), 2);
      const auto buffer = alignedBuffer(4096);
      for (const uint64_t at : {131072, 135168, 98304, 102400})
        assert(cache.read(at, buffer.get(), 4096));
    } // joins the background loads
    for (const unsigned count : loads)
      assert(count <= 1);
  }
  return 0;
}
