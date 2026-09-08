#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>

#include "pulse/core/stringify.h"
#include "scythe/data/selection_vector.h"
#include "scythe/data/type_traits.h"
#include "scythe/data/validity_mask.h"
#include "scythe/schema/types.h"

namespace scythe {

// Writes the indices of rows satisfying `Pred(value)` into `out`.
//
// NOTE: Assumes `out` has enough capacity for at least `args.values.size()`.
template <PhysicalType P, typename Pred>
struct SelectPredicate {
  template <typename Args>
  void operator()(const Args& args) const {
    uint32_t* dest = out->data();
    size_t n = 0;
    if (args.mask.AllValid()) {
      for (size_t i = 0; i < args.values.size(); i++) {
        dest[n] = static_cast<uint32_t>(i);
        n += Pred{}(args.values[i]);
      }
    } else {
      for (size_t i = 0; i < args.values.size(); i++) {
        dest[n] = static_cast<uint32_t>(i);
        n += (Pred{}(args.values[i]) && args.mask.IsValid(i));
      }
    }

    out->set_count(n);
  }

  SelectionVector* out;
};

// Writes the indices of rows satisfying `Op(value, rhs)` into `out`, where
// `rhs` is a scalar constant.
//
// NOTE: Assumes `out` has enough capacity for at least `args.values.size()`.
template <PhysicalType P, typename Op>
struct SelectCompareConstant {
  using ValueType = typename PhysicalTypeTraits<P>::CppType;

  template <typename Args>
  void operator()(const Args& args) const {
    uint32_t* dest = out->data();
    size_t n = 0;
    if (args.mask.AllValid()) {
      for (size_t i = 0; i < args.values.size(); i++) {
        dest[n] = static_cast<uint32_t>(i);
        n += Op{}(args.values[i], rhs);
      }
    } else {
      for (size_t i = 0; i < args.values.size(); i++) {
        dest[n] = static_cast<uint32_t>(i);
        n += (Op{}(args.values[i], rhs) && args.mask.IsValid(i));
      }
    }

    out->set_count(n);
  }

  ValueType rhs;
  SelectionVector* out;
};

// Writes the indices of rows satisfying `Op(lhs[i], rhs[i])` into `out`.
//
// NOTE: Assumes `rhs` and `args.values` have the same length, and that `out`
// has capacity for at least `args.values.size()`.
template <PhysicalType P, typename Op>
struct SelectCompareVectors {
  using ValueType = typename PhysicalTypeTraits<P>::CppType;

  template <typename Args>
  void operator()(const Args& args) const {
    uint32_t* dest = out->data();
    size_t n = 0;
    if (args.mask.AllValid() && rhs_mask.AllValid()) {
      for (size_t i = 0; i < args.values.size(); i++) {
        dest[n] = static_cast<uint32_t>(i);
        n += Op{}(args.values[i], rhs[i]);
      }
    } else {
      for (size_t i = 0; i < args.values.size(); i++) {
        dest[n] = static_cast<uint32_t>(i);
        n += (Op{}(args.values[i], rhs[i]) && args.mask.IsValid(i) &&
              rhs_mask.IsValid(i));
      }
    }

    out->set_count(n);
  }

  std::span<const ValueType> rhs;
  const ValidityMask& rhs_mask;
  SelectionVector* out;
};

}  // namespace scythe

template <scythe::PhysicalType P, typename Pred>
struct pulse::Stringify<scythe::SelectPredicate<P, Pred>> {
  static std::string ToString(const scythe::SelectPredicate<P, Pred>& k) {
    return pulse::strings::Cat("scythe::SelectPredicate<", P, ",",
                               pulse::TypeName<Pred>(),
                               ">{.out=", static_cast<const void*>(k.out), "}");
  }
};

template <scythe::PhysicalType P, typename Op>
struct pulse::Stringify<scythe::SelectCompareConstant<P, Op>> {
  static std::string ToString(const scythe::SelectCompareConstant<P, Op>& k) {
    return pulse::strings::Cat("scythe::SelectCompareConstant<", P, ",",
                               pulse::TypeName<Op>(), ">{.rhs=", k.rhs,
                               ",.out=", static_cast<const void*>(k.out), "}");
  }
};

template <scythe::PhysicalType P, typename Op>
struct pulse::Stringify<scythe::SelectCompareVectors<P, Op>> {
  static std::string ToString(const scythe::SelectCompareVectors<P, Op>& k) {
    return pulse::strings::Cat(
        "scythe::SelectCompareVectors<", P, ",", pulse::TypeName<Op>(),
        ">{.rhs=", static_cast<const void*>(k.rhs.data()),
        ",.rhs_size=", k.rhs.size(), ",.rhs_mask=", pulse::ToString(k.rhs_mask),
        ",.out=", static_cast<const void*>(k.out), "}");
  }
};
