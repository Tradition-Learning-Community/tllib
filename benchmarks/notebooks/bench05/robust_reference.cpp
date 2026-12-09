#define main original_main
#include "numerical_dynamics.cpp"
#undef main
#include <iomanip>
#include <limits>
#include <random>
// Independent numerical reference on fully supplied finite rows. Not a replacement
// for tllib's typed failures, traceability or compatibility checks.
Output stable_reference(const Row& x) {
  for (double v : x)
    if (!std::isfinite(v))
      throw std::domain_error("nonfinite input");
  double sa = 0, sb = 0, dd = 0, aa = 0, bb = 0, ab = 0;
  for (int j = 0; j < 12; ++j) {
    sa = std::max(sa, std::abs(x[j]));
    sb = std::max(sb, std::abs(x[j + 12]));
    double diff = x[j] - x[j + 12];
    if (!std::isfinite(diff))
      throw std::domain_error("difference");
    dd = std::hypot(dd, diff);
  }
  if (sa == 0 || sb == 0 || x[47] <= 0)
    throw std::domain_error("denominator");
  for (int j = 0; j < 12; ++j) {
    const double a = x[j] / sa, b = x[j + 12] / sb;
    aa = std::hypot(aa, a);
    bb = std::hypot(bb, b);
    ab += a * b;
  }
  double health = 0, resistance = 0;
  for (int j = 0; j < 5; ++j)
    health += x[24 + j] * x[29 + j];
  for (int j = 34; j < 38; ++j)
    resistance += x[j];
  const auto rate = x[46] / x[47];
  Output out{dd,
             ab / (aa * bb),
             health,
             resistance,
             double(x[38] > .6),
             double(x[39] > .75),
             std::min({x[40], x[41], x[42]}),
             (x[43] + x[44] + x[45]) / 3,
             rate,
             double((rate > 1) - (rate < 1))};
  for (double v : out)
    if (!std::isfinite(v))
      throw std::domain_error("nonfinite output");
  return out;
}
int main(int argc, char** argv) {
  if (argc != 3)
    return 2;
  const auto n = std::stoull(argv[2]);
  std::vector<Row> in(n);
  std::vector<Output> out(n), ref(n);
  std::ifstream f(argv[1], std::ios::binary);
  f.read(reinterpret_cast<char*>(in.data()), n * sizeof(Row));
  if (!f)
    return 3;
  for (std::size_t i = 0; i < n; ++i)
    ref[i] = native(in[i]);
  using F = Output (*)(const Row&);
  const std::array<std::pair<const char*, F>, 3> variants{
      {{"cpp_direct", direct}, {"cpp_scaled_finite", stable_reference}, {"tllib_cpp", native}}};
  std::vector<int> order;
  for (int i = 0; i < 5; ++i)
    for (int k = 0; k < 3; ++k)
      order.push_back(k);
  std::mt19937 rng(42);
  std::shuffle(order.begin(), order.end(), rng);
  std::cout << std::setprecision(17);
  for (auto k : order) {
    auto fn = variants[k].second;
    for (std::size_t i = 0; i < n; ++i)
      out[i] = fn(in[i]);
    const auto start = std::chrono::steady_clock::now();
    for (std::size_t i = 0; i < n; ++i)
      out[i] = fn(in[i]);
    const auto stop = std::chrono::steady_clock::now();
    double maxerr = 0;
    for (std::size_t i = 0; i < n; ++i)
      for (std::size_t j = 0; j < 10; ++j) {
        double e = std::abs(out[i][j] - ref[i][j]);
        maxerr = std::max(maxerr, e);
        if (e > 2e-13 + 2e-13 * std::abs(ref[i][j]))
          return 4;
      }
    std::cout << variants[k].first << ','
              << std::chrono::duration<double, std::milli>(stop - start).count() << ',' << maxerr
              << '\n';
  }
  return 0;
}
