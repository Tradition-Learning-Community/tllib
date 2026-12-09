#include <tllib/build_info.hpp>
#include <tllib/core/array_view.hpp>

#include <algorithm>
#include <array>
#include <cassert>
#include <chrono>
#include <cstring>
#include <iomanip>
#include <iostream>
#include <string_view>
#include <vector>

using Clock = std::chrono::steady_clock;
using namespace tllib::core;
volatile std::size_t sink = 0;
std::size_t inspect(std::span<const std::byte> bytes, std::size_t n);
using CopyFn = void* (*)(void*, const void*, std::size_t);
CopyFn volatile copy_bytes = std::memcpy;

template <class F> void measure(std::string_view name, std::size_t loops, F fn) {
  for (std::size_t i = 0; i < std::min(loops, std::size_t{1000}); ++i)
    fn();
  std::array<double, 9> ns{};
  for (auto& sample : ns) {
    auto start = Clock::now();
    for (std::size_t i = 0; i < loops; ++i)
      fn();
    auto end = Clock::now();
    sample =
        std::chrono::duration<double, std::nano>(end - start).count() / static_cast<double>(loops);
  }
  auto sorted = ns;
  std::sort(sorted.begin(), sorted.end());
  std::cout << name << ',' << loops << ',' << sorted.front() << ',' << sorted[4] << ','
            << sorted.back();
  for (auto n : ns)
    std::cout << ',' << n;
  std::cout << '\n';
}

int main() {
  constexpr std::size_t n = 131072;
  std::vector<double> src(n, 1.25), dst(n);
  auto bytes = std::as_bytes(std::span(src));
  const std::array<std::size_t, 1> shape{n};
  const std::array<std::ptrdiff_t, 1> steps{sizeof(double)};
  const auto info = tllib::native_build_info();
  assert(!info.version.empty());
  const auto view = ArrayView::create(bytes, 0, DType::float64, shape, steps);
  assert(view && view.value_if()->data() == bytes.data());
  copy_bytes(dst.data(), src.data(), bytes.size());
  assert(dst == src && dst.data() != src.data());
  std::cout << "version=" << info.version << " snapshot=" << info.specs_commit
            << " bytes=" << bytes.size() << " repetitions=9 warmup=min(1000,iterations)\n";
  std::cout << "operation,iterations,min_ns,median_ns,max_ns,raw_ns_1..9\n"
            << std::fixed << std::setprecision(3);
  measure("loop_baseline", 1000000, [&] { sink = info.catalog_feature_count; });
  measure("native_build_info", 1000000,
          [] { sink = tllib::native_build_info().catalog_feature_count; });
  // Volatile function pointer prevents elision or inlining of the copy.
  measure("explicit_memcpy_1MiB", 1000, [&] {
    copy_bytes(dst.data(), src.data(), bytes.size());
    sink = dst.size();
  });
  // Separate translation unit, no LTO: validation and one call boundary.
  measure("arrayview_create_inspect_1MiB", 100000, [&] { sink = inspect(bytes, n); });
  assert(dst == src);
}
