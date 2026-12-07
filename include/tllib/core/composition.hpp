#pragma once
#include <concepts>
#include <cstddef>
#include <functional>
#include <limits>
#include <span>
#include <tllib/core/representation.hpp>
#include <type_traits>
#include <utility>
#include <vector>

namespace tllib::core {
// Structural selection returns indices, not a geometric projection or a copy
// of the selected values. Order and repeated occurrences are significant.
inline Result<std::vector<std::size_t>> select_indices(std::size_t extent,
                                                       std::span<const std::size_t> indices) {
  for (auto index : indices)
    if (index >= extent)
      return Error{ErrorCode::out_of_range, "Selection index outside extent", {}, {}};
  return std::vector<std::size_t>(indices.begin(), indices.end());
}

// Distinct descriptors: ordered block extents versus tensor factor extents.
// Neither descriptor implies a geometry, allocation or numerical operation.
struct BlockProduct {
  std::vector<std::size_t> extents;
};
struct TensorProduct {
  std::vector<std::size_t> extents;
};
inline Result<std::size_t> coordinate_count(const BlockProduct& product) {
  std::size_t total = 0;
  for (auto extent : product.extents) {
    if (extent > std::numeric_limits<std::size_t>::max() - total)
      return Error{ErrorCode::invalid_shape, "Block extent overflow", {}, {}};
    total += extent;
  }
  return total;
}
inline Result<std::size_t> coordinate_count(const TensorProduct& product) {
  for (auto extent : product.extents)
    if (extent == 0)
      return std::size_t{0};
  std::size_t total = 1;
  for (auto extent : product.extents) {
    if (extent > std::numeric_limits<std::size_t>::max() / total)
      return Error{ErrorCode::invalid_shape, "Tensor extent overflow", {}, {}};
    total *= extent;
  }
  return total;
}

// Inputs are images of the supplied finite maps, in original occurrence order.
// The caller supplies equality on the common base; no semantic equality inferred.
// Only index pairs are returned (left-major order). No input references retained.
template <class LeftImage, class RightImage, class Equal>
  requires std::same_as<std::invoke_result_t<Equal&, const LeftImage&, const RightImage&>,
                        Result<bool>>
Result<std::vector<std::pair<std::size_t, std::size_t>>>
finite_join(std::span<const LeftImage> left, std::span<const RightImage> right,
            const SpaceSignature& left_base, const SpaceSignature& right_base, Equal equal) {
  auto base = require_same_space(left_base, right_base);
  if (!base)
    return *base.error_if();
  std::vector<std::pair<std::size_t, std::size_t>> pairs;
  for (std::size_t i = 0; i < left.size(); ++i)
    for (std::size_t j = 0; j < right.size(); ++j) {
      auto match = std::invoke(equal, left[i], right[j]); // Result<bool>, not an inferred predicate
      if (!match)
        return *match.error_if();
      if (*match.value_if())
        pairs.emplace_back(i, j);
    }
  return pairs;
}
} // namespace tllib::core
