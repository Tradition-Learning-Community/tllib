#pragma once
#include <algorithm>
#include <cstddef>
#include <string>
#include <tllib/core/result.hpp>
#include <vector>

namespace tllib::core {
// Explicitly supplied semantic identifiers. The identifiers must be qualified
// in the caller's declared vocabulary; an empty identifier is not a wildcard.
// This signature carries no payload and establishes no scientific property.
struct SpaceSignature {
  std::string space, basis, domain, unit, convention;
  friend bool operator==(const SpaceSignature&, const SpaceSignature&) = default;
};
inline bool complete_space_signature(const SpaceSignature& value) {
  return !value.space.empty() && !value.basis.empty() && !value.domain.empty() &&
         !value.unit.empty() && !value.convention.empty();
}
struct RepresentationSignature {
  SpaceSignature space;
  std::vector<std::size_t> shape;
  std::string scalar_type;
  // Optional ordered axis identities supplied by the representation's owner.
  // An absent declaration is not a wildcard for a declared axis sequence.
  std::vector<std::string> axes{};
  friend bool operator==(const RepresentationSignature&, const RepresentationSignature&) = default;
};
// This establishes exact declared signature compatibility only, not equality of
// payloads, equivalent bases, safe buffer access, or a permissible conversion.
// Incompatible signatures require a separately supplied, qualified passage.
enum class SignatureMatch { exact };
inline Result<SignatureMatch> require_same_space(const SpaceSignature& left,
                                                 const SpaceSignature& right) {
  if (!complete_space_signature(left) || !complete_space_signature(right))
    return Error{ErrorCode::invalid_domain, "Incomplete space signature", {}, {}};
  if (left != right)
    return Error{ErrorCode::invalid_domain, "Incompatible space signatures", {}, {}};
  return SignatureMatch::exact;
}
inline Result<SignatureMatch> require_same_representation(const RepresentationSignature& left,
                                                          const RepresentationSignature& right) {
  auto space = require_same_space(left.space, right.space);
  if (!space)
    return *space.error_if();
  if (left.scalar_type.empty() || right.scalar_type.empty() ||
      left.scalar_type != right.scalar_type)
    return Error{ErrorCode::invalid_argument, "Incompatible scalar representations", {}, {}};
  if (left.shape != right.shape)
    return Error{ErrorCode::invalid_shape, "Incompatible representation shapes", {}, {}};
  const auto valid_axes = [](const RepresentationSignature& value) {
    return value.axes.empty() || (value.axes.size() == value.shape.size() &&
                                  std::none_of(value.axes.begin(), value.axes.end(),
                                               [](const auto& axis) { return axis.empty(); }));
  };
  if (!valid_axes(left) || !valid_axes(right) || left.axes != right.axes)
    return Error{ErrorCode::invalid_domain, "Incompatible representation axes", {}, {}};
  return SignatureMatch::exact;
}
} // namespace tllib::core
