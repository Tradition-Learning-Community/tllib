#define main original_main
#include "numerical_dynamics.cpp"
#undef main
#include <atomic>
#include <cstdlib>
#include <new>
static thread_local bool counting = false;
static thread_local std::size_t allocations = 0, bytes = 0;
void* operator new(std::size_t n) {
  if (counting) {
    ++allocations;
    bytes += n;
  }
  if (void* p = std::malloc(n ? n : 1))
    return p;
  throw std::bad_alloc();
}
void* operator new[](std::size_t n) {
  return ::operator new(n);
}
void operator delete(void* p) noexcept {
  std::free(p);
}
void operator delete[](void* p) noexcept {
  std::free(p);
}
void operator delete(void* p, std::size_t) noexcept {
  std::free(p);
}
void operator delete[](void* p, std::size_t) noexcept {
  std::free(p);
}
int main() {
  const std::size_t n = 100000;
  std::vector<Row> x(n);
  std::vector<double> o(n);
  for (std::size_t i = 0; i < n; ++i)
    for (std::size_t j = 0; j < 48; ++j)
      x[i][j] = 1. + double((i + j) % 71) / 100.;
  auto measure = [&](const char* name, auto f) {
    for (int rep = 0; rep < 5; ++rep) {
      auto start = std::chrono::steady_clock::now();
      for (std::size_t i = 0; i < n; ++i)
        o[i] = f(x[i]);
      auto stop = std::chrono::steady_clock::now();
      double sum = 0;
      for (auto v : o)
        sum += v;
      std::cout << name << ',' << rep << ','
                << std::chrono::duration<double, std::nano>(stop - start).count() / n << ',' << sum
                << '\n';
    }
    allocations = bytes = 0;
    counting = true;
    double sum = 0;
    for (std::size_t i = 0; i < n; ++i)
      sum += f(x[i]);
    counting = false;
    std::cout << name << ",alloc," << double(allocations) / n << ',' << double(bytes) / n << ','
              << sum << '\n';
  };
  measure("cohort", [](const Row& r) {
    auto m = require(d::cohort::cohort_metrics({r.data(), 12}, {r.data() + 12, 12}));
    return m.euclidean_distance + m.cosine_similarity;
  });
  measure("health", [](const Row& r) {
    return require(d::evaluation::system_health(
        {r[24], r[25], r[26], r[27], r[28], r[29], r[30], r[31], r[32], r[33]}));
  });
  measure("resistance", [](const Row& r) {
    return require(d::expansion::resistance_total({r[34], r[35], r[36], r[37]}));
  });
  measure("fairness",
          [](const Row& r) { return double(require(d::fairness::assess_fairness_017(r[38]))); });
  measure("robustness", [](const Row& r) {
    return double(require(d::robustness::evaluate_robustness_034(r[39])));
  });
  measure("artifact", [](const Row& r) {
    const std::array<d::fidelity_to_invariant_core::ArtifactDistance, 3> a{
        {{true, r[40]}, {true, r[41]}, {true, r[42]}}};
    return require(d::fidelity_to_invariant_core::artifact_reference(a));
  });
  measure("elder", [](const Row& r) {
    const std::array<std::optional<double>, 3> a{r[43], r[44], r[45]};
    return require(d::fidelity_to_invariant_core::elder_average(a));
  });
  measure("reproduction", [](const Row& r) {
    return require(d::generational_propagation::reproduction_rate(
        static_cast<std::uint64_t>(r[46] * 100), static_cast<std::uint64_t>(r[47] * 100)));
  });
  measure("regime", [](const Row& r) {
    return double(
        static_cast<int>(require(d::generational_propagation::reproduction_regime(r[46] / r[47]))));
  });
  return 0;
}
