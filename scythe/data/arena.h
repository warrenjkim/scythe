#pragma once

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

#include "pulse/core/stringify.h"
#include "pulse/strings/cat.h"
#include "scythe/data/aligned_buffer.h"
#include "scythe/data/strand.h"

namespace scythe {

// Arena for tracking variable-width data within a batch.
//
// NOTE: This class is not thread-safe.
class Arena {
 public:
  static constexpr size_t kBlockSize = 64 * 1024;

  explicit Arena(size_t block_size = kBlockSize);

  Arena(const Arena&) = delete;
  Arena& operator=(const Arena&) = delete;

  // Returns `bytes` of uninitialized storage, valid until the next Reset().
  //
  // NOTE: There are no alignment guarantees beyond 1. Allocations are exact
  // bumps.
  [[nodiscard]] uint8_t* Allocate(size_t bytes);

  // Copies `bytes` and returns a view of the copy. Inlined strings live in the
  // `Strand` and are not tracked by the arena. Non-inlined strings are copied
  // into the arena, with the prefix duplicated. `Strand::ptr` will always point
  // to the start of the string.
  //
  // NOTE: The max size of an oversized block is bound by the max size of
  // `Strand::size`.
  [[nodiscard]] Strand Store(std::string_view bytes);

  // Regular blocks are retained and reused. Oversized blocks are freed.
  void Reset();

  // Total bytes held in the arena, including unused space.
  [[nodiscard]] size_t BytesReserved() const;

 private:
  friend struct pulse::Stringify<Arena>;

  // Advances to the next block. Reuses a retained block if it exists.
  // Otherwise, appends a new block.
  void NewBlock();

  // Stores any block larger than `block_size_`.
  uint8_t* AllocateOversized(size_t bytes);

  // Bump cursor for blocks_[curr_block_]. Only used for `blocks_`.
  uint8_t* curr_{nullptr};
  uint8_t* end_{nullptr};

  size_t curr_block_{0};
  const size_t block_size_{kBlockSize};

  // Never empty
  std::vector<AlignedBuffer> blocks_;

  // Always freed on `Reset()`.
  std::vector<AlignedBuffer> oversized_blocks_;
};

}  // namespace scythe

template <>
struct pulse::Stringify<scythe::Arena> {
  static std::string ToString(const scythe::Arena& a) {
    // TODO(Stringify overload for const void*)
    auto addr = [](const void* p) {
      char buf[2 + sizeof(void*) * 2 + 1];
      std::snprintf(buf, sizeof(buf), "%p", p);
      return std::string(buf);
    };

    return pulse::strings::Cat(
        "Arena{curr=", addr(a.curr_), ", end=", addr(a.end_),
        ", curr_block=", a.curr_block_, ", block_size=", a.block_size_,
        ", blocks=", pulse::ToString(a.blocks_),
        ", oversized_blocks=", pulse::ToString(a.oversized_blocks_), "}");
  }
};
