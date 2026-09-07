#pragma once

#include <cstddef>
#include <string>
#include <type_traits>
#include <utility>

#include "pulse/core/stringify.h"
#include "pulse/strings/cat.h"
#include "scythe/data/aligned_buffer.h"
#include "scythe/data/arena.h"
#include "scythe/data/buffer_view.h"
#include "scythe/data/ref_counted.h"
#include "scythe/data/storage_args.h"
#include "scythe/data/type_traits.h"
#include "scythe/data/validity_mask.h"
#include "scythe/schema/types.h"

namespace scythe {

namespace internal {

template <PhysicalType P>
struct FlatStorage {
  RefCounted<AlignedBuffer> buffer;
  BufferView<P> view;
  ValidityMask mask;
};

struct NoArena {};

template <PhysicalType P>
using ArenaSlot =
    std::conditional_t<P == PhysicalType::kVarchar, RefCounted<Arena>, NoArena>;

}  // namespace internal

template <PhysicalType P>
class Vector {
 public:
  using ValueType = typename PhysicalTypeTraits<P>::CppType;

  // Non-varchar constructor. Disabled for kVarchar so a caller can't
  // construct a Strand-backed Vector without an arena and silently get one
  // that dangles the moment a non-inline Strand shows up.
  Vector(RefCounted<AlignedBuffer> values, size_t size)
    requires(P != PhysicalType::kVarchar)
      : size_(size), storage_(MakeStorage(std::move(values), size)) {}

  // kVarchar constructor. `arena` is the arena that produced any non-inline
  // Strands stored in `values` (via Arena::Store) — Vector keeps it alive.
  Vector(RefCounted<AlignedBuffer> values, RefCounted<Arena> arena, size_t size)
    requires(P == PhysicalType::kVarchar)
      : size_(size),
        storage_(MakeStorage(std::move(values), size)),
        arena_(std::move(arena)) {}

  Vector(const Vector&) = delete;
  Vector& operator=(const Vector&) = delete;

  size_t size() const { return size_; }

  bool IsValid(size_t row) const { return storage_.mask.IsValid(row); }

  ValueType GetValue(size_t row) const { return storage_.view.data[row]; }

  internal::FlatStorageArgs<P> FlatArgs() const {
    return internal::FlatStorageArgs<P>{
        .values = {storage_.view.data, storage_.view.count},
        .mask = storage_.mask};
  }

 private:
  friend struct pulse::Stringify<Vector<P>>;
  friend struct pulse::Stringify<internal::FlatStorage<P>>;

  static internal::FlatStorage<P> MakeStorage(RefCounted<AlignedBuffer> values,
                                              size_t size) {
    BufferView<P> view(*values, size);
    return internal::FlatStorage<P>{
        .buffer = std::move(values), .view = view, .mask = ValidityMask(size)};
  }

  size_t size_;
  // TODO(other storage types)
  internal::FlatStorage<P> storage_;
  [[no_unique_address]] internal::ArenaSlot<P> arena_;
};

}  // namespace scythe

template <>
struct pulse::Stringify<scythe::internal::NoArena> {
  static std::string ToString(const scythe::internal::NoArena&) {
    return "scythe::internal::NoArena{}";
  }
};

template <scythe::PhysicalType P>
struct pulse::Stringify<scythe::internal::FlatStorage<P>> {
  static std::string ToString(const scythe::internal::FlatStorage<P>& s) {
    return pulse::strings::Cat(
        "scythe::internal::FlatStorage{.buffer=", s.buffer, ",.view=", s.view,
        ",.mask=", s.mask, "}");
  }
};

template <scythe::PhysicalType P>
struct pulse::Stringify<scythe::Vector<P>> {
  static std::string ToString(const scythe::Vector<P>& vec) {
    return pulse::strings::Cat("scythe::Vector<", P, ">{.size_=", vec.size_,
                               ",.storage_=", vec.storage_,
                               ",.arena_=", vec.arena_, "}");
  }
};
