#include "scythe/data/arena.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string_view>

#include "scythe/data/aligned_buffer.h"
#include "scythe/data/strand.h"

namespace scythe {

Arena::Arena(size_t block_size) : block_size_(block_size) {
  blocks_.emplace_back(block_size_);
  curr_ = blocks_[0].data();
  end_ = curr_ + block_size_;
}

uint8_t* Arena::Allocate(size_t bytes) {
  if (bytes > block_size_) {
    return AllocateOversized(bytes);
  }

  if (bytes <= static_cast<size_t>(end_ - curr_)) {
    return (curr_ += bytes) - bytes;
  }

  NewBlock();

  return (curr_ += bytes) - bytes;
}

Strand Arena::Store(std::string_view bytes) {
  if (bytes.size() <= Strand::kInlineCapacity) {
    return Strand(bytes.data(), bytes.size());
  }

  uint8_t* dest = Allocate(bytes.size());
  std::memcpy(dest, bytes.data(), bytes.size());

  return Strand(reinterpret_cast<const char*>(dest), bytes.size());
}

void Arena::Reset() {
  curr_block_ = 0;
  curr_ = blocks_[curr_block_].data();
  end_ = curr_ + block_size_;
  oversized_blocks_.clear();
}

size_t Arena::BytesReserved() const {
  size_t bytes = blocks_.size() * block_size_;
  for (const AlignedBuffer& block : oversized_blocks_) {
    bytes += block.size();
  }

  return bytes;
}

void Arena::NewBlock() {
  if (++curr_block_ >= blocks_.size()) {
    blocks_.push_back(AlignedBuffer(block_size_));
  }

  curr_ = blocks_[curr_block_].data();
  end_ = curr_ + block_size_;
}

uint8_t* Arena::AllocateOversized(size_t bytes) {
  return oversized_blocks_.emplace_back(bytes).data();
}

}  // namespace scythe
