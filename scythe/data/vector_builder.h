#pragma once

#include <cstddef>
#include <cstring>
#include <string_view>
#include <type_traits>
#include <utility>

#include "scythe/data/aligned_buffer.h"
#include "scythe/data/arena.h"
#include "scythe/data/physical_types.h"
#include "scythe/data/ref_counted.h"
#include "scythe/data/strand.h"
#include "scythe/data/validity_mask.h"
#include "scythe/data/vector.h"
#include "scythe/schema/logical_types.h"

namespace scythe {

class VectorBuilder {
 public:
  explicit VectorBuilder(LogicalType type)
      : type_(type),
        width_(ByteWidthOf(ToPhysicalType(type.kind))),
        buffer_(MakeRefCounted<AlignedBuffer>(Vector::kCapacity * width_)),
        mask_(Vector::kCapacity),
        arena_(ToPhysicalType(type.kind) == PhysicalType::kVarchar
                   ? MakeRefCounted<Arena>()
                   : nullptr) {}

  VectorBuilder(const VectorBuilder&) = delete;
  VectorBuilder& operator=(const VectorBuilder&) = delete;

  VectorBuilder(VectorBuilder&&) = default;
  VectorBuilder& operator=(VectorBuilder&&) = default;

  size_t size() const { return size_; }

  template <PhysicalTag P>
    requires(!std::is_same_v<P, physical::Varchar>)
  VectorBuilder& Append(typename P::CppType value) {
    reinterpret_cast<typename P::CppType*>(buffer_->data())[size_++] = value;

    return *this;
  }

  VectorBuilder& Append(std::string_view value) {
    reinterpret_cast<Strand*>(buffer_->data())[size_++] = arena_->Store(value);

    return *this;
  }

  VectorBuilder& AppendNull() {
    std::memset(buffer_->data() + size_ * width_, 0, width_);
    mask_.SetNull(size_++);

    return *this;
  }

  Vector operator*() && {
    mask_.Truncate(size_);
    return Vector(type_, std::move(buffer_), std::move(mask_),
                  std::move(arena_));
  }

 private:
  LogicalType type_;
  size_t width_;
  RefCounted<AlignedBuffer> buffer_;
  ValidityMask mask_;
  RefCounted<Arena> arena_;
  size_t size_ = 0;
};

}  // namespace scythe
