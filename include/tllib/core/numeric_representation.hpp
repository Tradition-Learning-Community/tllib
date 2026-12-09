#pragma once
#include <optional>
#include <tllib/core/array_view.hpp>
#include <tllib/core/representation.hpp>

namespace tllib::core {
// Metadata only; never stores a pointer to a borrowed ArrayView allocation.
// The original ArrayView remains the authority for checked memory access.
struct NumericRepresentation {
  RepresentationSignature signature;
  Layout layout;
  std::vector<std::ptrdiff_t> strides;
  bool writable;
};
inline Result<NumericRepresentation> describe_array(const ArrayView& array, SpaceSignature space,
                                                    std::vector<std::string> axes = {}) {
  if (!complete_space_signature(space))
    return Error{ErrorCode::invalid_domain, "Incomplete declared numeric space", {}, {}};
  const auto dtype = array.dtype() == DType::int32 ? "int32" : "float64";
  RepresentationSignature signature{
      std::move(space), {array.shape().begin(), array.shape().end()}, dtype, std::move(axes)};
  auto valid = require_same_representation(signature, signature);
  if (!valid)
    return *valid.error_if();
  return NumericRepresentation{std::move(signature),
                               array.layout(),
                               {array.strides().begin(), array.strides().end()},
                               array.writable()};
}
// Validate the actual array against the expected semantic representation.
// Layout/stride restrictions are separate, explicit, technical preconditions.
inline Result<SignatureMatch> require_array(const ArrayView& array, const SpaceSignature& space,
                                            const RepresentationSignature& expected,
                                            std::optional<Layout> layout = {},
                                            bool writable = false,
                                            std::vector<std::string> axes = {}) {
  auto actual = describe_array(array, space, std::move(axes));
  if (!actual)
    return *actual.error_if();
  auto match = require_same_representation(expected, actual.value_if()->signature);
  if (!match)
    return *match.error_if();
  if (layout && *layout != array.layout())
    return Error{ErrorCode::invalid_shape, "Incompatible array layout", {}, {}};
  if (writable && !array.writable())
    return Error{ErrorCode::invalid_argument, "Writable array required", {}, {}, {},
                 "READ_ONLY_BUFFER"};
  return match;
}
} // namespace tllib::core
