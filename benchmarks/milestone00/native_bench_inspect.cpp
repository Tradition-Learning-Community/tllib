#include <tllib/core/array_view.hpp>

#include <array>
#include <cassert>

std::size_t inspect(std::span<const std::byte> bytes, std::size_t n) {
  using namespace tllib::core;
  const std::array<std::size_t, 1> shape{n};
  const std::array<std::ptrdiff_t, 1> stride{sizeof(double)};
  auto r = ArrayView::create(bytes, 0, DType::float64, shape, stride);
  assert(r && r.value_if()->data() == bytes.data());
  return r.value_if()->shape()[0];
}
