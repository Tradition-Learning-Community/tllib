#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <tllib/domains/cohort/metrics.hpp>
#include <tllib/domains/evaluation/health.hpp>
#include <tllib/domains/expansion/resistance.hpp>
#include <tllib/domains/fairness/contextual_threshold.hpp>
#include <tllib/domains/fidelity_to_invariant_core/local_metrics.hpp>
#include <tllib/domains/generational_propagation/reproduction.hpp>
#include <tllib/domains/robustness/health_threshold.hpp>
#include <vector>
using namespace tllib;
namespace d = tllib::domains;
using Row = std::array<double, 48>;
using Output = std::array<double, 10>;
template <class T> T require(core::Result<T> r) {
  if (!r)
    throw std::runtime_error(r.error_if()->message);
  return *r.value_if();
}
Output native(const Row& x) {
  auto m = require(d::cohort::cohort_metrics({x.data(), 12}, {x.data() + 12, 12}));
  auto h = require(d::evaluation::system_health(
      {x[24], x[25], x[26], x[27], x[28], x[29], x[30], x[31], x[32], x[33]}));
  auto r = require(d::expansion::resistance_total({x[34], x[35], x[36], x[37]}));
  const std::array<d::fidelity_to_invariant_core::ArtifactDistance, 3> a{
      {{true, x[40]}, {true, x[41]}, {true, x[42]}}};
  const std::array<std::optional<double>, 3> e{x[43], x[44], x[45]};
  auto rate = require(d::generational_propagation::reproduction_rate(
      static_cast<std::uint64_t>(x[46]), static_cast<std::uint64_t>(x[47])));
  return {
      m.euclidean_distance,
      m.cosine_similarity,
      h,
      r,
      static_cast<double>(require(d::fairness::assess_fairness_017(x[38]))),
      static_cast<double>(require(d::robustness::evaluate_robustness_034(x[39]))),
      require(d::fidelity_to_invariant_core::artifact_reference(a)),
      require(d::fidelity_to_invariant_core::elder_average(e)),
      rate,
      static_cast<double>(
          static_cast<int>(require(d::generational_propagation::reproduction_regime(rate))) - 1)};
}
// Arithmetic-only baseline; no general validation, provenance or error contract.
Output direct(const Row& x) {
  double aa = 0, bb = 0, ab = 0, dd = 0, h = 0, r = 0;
  for (int j = 0; j < 12; ++j) {
    aa += x[j] * x[j];
    bb += x[j + 12] * x[j + 12];
    ab += x[j] * x[j + 12];
    dd += (x[j] - x[j + 12]) * (x[j] - x[j + 12]);
  }
  for (int j = 0; j < 5; ++j)
    h += x[24 + j] * x[29 + j];
  for (int j = 34; j < 38; ++j)
    r += x[j];
  const auto rate = x[46] / x[47];
  return {std::sqrt(dd),
          ab / (std::sqrt(aa) * std::sqrt(bb)),
          h,
          r,
          double(x[38] > .6),
          double(x[39] > .75),
          std::min({x[40], x[41], x[42]}),
          (x[43] + x[44] + x[45]) / 3,
          rate,
          double((rate > 1) - (rate < 1))};
}
int main(int argc, char** argv) {
  if (argc != 5)
    return 2;
  const std::size_t n = std::stoull(argv[2]);
  std::vector<Row> in(n);
  std::vector<Output> out(n);
  std::ifstream input(argv[1], std::ios::binary);
  input.read(reinterpret_cast<char*>(in.data()), n * sizeof(Row));
  if (!input)
    return 3;
  const std::string mode(argv[3]);
  auto f = mode == "native" ? native : direct;
  for (std::size_t i = 0; i < n; ++i)
    out[i] = f(in[i]); // warmup
  const auto start = std::chrono::steady_clock::now();
  for (std::size_t i = 0; i < n; ++i)
    out[i] = f(in[i]);
  const auto stop = std::chrono::steady_clock::now();
  std::ofstream output(argv[4], std::ios::binary);
  output.write(reinterpret_cast<const char*>(out.data()), n * sizeof(Output));
  if (!output)
    return 4;
  std::cout << std::chrono::duration<double, std::milli>(stop - start).count() << '\n';
}
