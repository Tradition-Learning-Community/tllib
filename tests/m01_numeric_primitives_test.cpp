#include "detail/numeric/information.hpp"
#include "detail/numeric/reduction.hpp"
#include "detail/numeric/vector.hpp"
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string_view>
namespace n = tllib::detail::numeric;
using tllib::core::Error;
using tllib::core::ErrorCode;
using tllib::core::Result;
namespace {
const Error invalid{ErrorCode::out_of_range, "test numeric failure", {}, "fixture", {},
                    "TEST_NUMERIC"};
const Error zero{ErrorCode::invalid_argument, "test zero", {}, "fixture", {}, "TEST_ZERO"};
const Error empty{ErrorCode::invalid_argument, "test empty", {}, "fixture", {}, "TEST_EMPTY"};
const Error mismatch{ErrorCode::invalid_shape, "test mismatch", {}, "fixture", {}, "TEST_SHAPE"};
const Error undefined_term{ErrorCode::invalid_domain, "test undefined KL term", {}, "fixture", {},
                           "TEST_KL_DOMAIN"};
void check(bool passed, std::string_view label) {
  if (!passed) {
    std::cerr << label << '\n';
    std::exit(1);
  }
}
void value(const Result<double>& r, double expected) {
  check(r && *r.value_if() == expected, "unexpected result");
}
void failure(const Result<double>& r, const Error& e) {
  check(!r && !r.value_if() && r.error_if() && r.error_if()->code == e.code &&
            r.error_if()->stable_code == e.stable_code && r.error_if()->provenance == e.provenance,
        "unexpected error or partial result");
}
} // namespace
int main(int argc, char** argv) {
  const std::string_view group = argc == 2 ? argv[1] : "all";
  const auto max = std::numeric_limits<double>::max(),
             nan = std::numeric_limits<double>::quiet_NaN(),
             inf = std::numeric_limits<double>::infinity();
  if (group == "scalar" || group == "all") {
    value(n::add(1, 2, invalid), 3);
    value(n::subtract(2, 3, invalid), -1);
    value(n::multiply(-2, 3, invalid), -6);
    value(n::divide_nonzero(2, 4, zero, invalid), 0.5);
    value(n::divide_nonzero(2, -4, zero, invalid), -0.5);
    failure(n::divide_nonzero(1, 0, zero, invalid), zero);
    failure(n::divide_nonzero(1, -0., zero, invalid), zero);
    failure(n::divide_nonzero(max, 0.5, zero, invalid), invalid);
    value(n::divide_nonzero(1e-200, 1e-200, zero, invalid), 1);
    failure(n::add(max, max, invalid), invalid);
    failure(n::subtract(-max, max, invalid), invalid);
    failure(n::multiply(max, 2, invalid), invalid);
    failure(n::add(nan, 1, invalid), invalid);
    failure(n::multiply(1, inf, invalid), invalid);
    value(n::exponential(0, invalid), 1);
    failure(n::exponential(1000, invalid), invalid);
    failure(n::exponential(inf, invalid), invalid);
    const auto ratio = n::divide_nonzero(4, 2, zero, invalid);
    check(static_cast<bool>(ratio), "ratio");
    const auto product = n::multiply(*ratio.value_if(), 0.5, invalid);
    check(static_cast<bool>(product), "product");
    value(n::add(1, *product.value_if(), invalid), 2);
  }
  if (group == "reduction" || group == "all") {
    const std::array a{1., 2., 3., 4.}, weights{2., 3., 4., 5.}, z{0., 0., 0., 0.};
    const std::array ordered{1e16, -1e16, 1.}, reversed{1e16, 1., -1e16}, candidates{3., 1., 2.};
    const std::array bad{1., nan}, overflow{max, max}, elder{2., 4.};
    value(n::sum_nonempty(a, empty, invalid), 10);
    value(n::sum_nonempty(ordered, empty, invalid), 1);
    value(n::sum_nonempty(reversed, empty, invalid), 0);
    value(n::weighted_sum_nonempty(a, weights, mismatch, empty, invalid), 40);
    value(n::weighted_sum_nonempty(a, z, mismatch, empty, invalid), 0);
    failure(n::weighted_sum_nonempty(a, elder, mismatch, empty, invalid), mismatch);
    failure(n::weighted_sum_nonempty({}, {}, mismatch, empty, invalid), empty);
    failure(n::sum_nonempty({}, empty, invalid), empty);
    failure(n::sum_nonempty(bad, empty, invalid), invalid);
    failure(n::sum_nonempty(overflow, empty, invalid), invalid);
    value(n::minimum_nonempty(candidates, empty, invalid), 1);
    failure(n::minimum_nonempty({}, empty, invalid), empty);
    failure(n::minimum_nonempty(bad, empty, invalid), invalid);
    value(n::mean_nonempty(elder, empty, invalid), 3);
    failure(n::mean_nonempty({}, empty, invalid), empty);
    failure(n::mean_nonempty(overflow, empty, invalid), invalid);
    // Native PC14/15 primitives: distinct norm, dot, distance and cosine.
    const std::array x{3., 4.}, y{0., 4.}, zeros{0., 0.}, negative_x{-3., -4.};
    value(n::norm(x, empty, invalid), 5);
    value(n::norm(zeros, empty, invalid), 0);
    value(n::dot(x, y, mismatch, empty, invalid), 16);
    value(n::euclidean(x, y, mismatch, empty, invalid), 3);
    value(n::euclidean(x, x, mismatch, empty, invalid), 0);
    const auto aligned = n::cosine(x, x, mismatch, empty, zero, invalid);
    const auto opposite = n::cosine(x, negative_x, mismatch, empty, zero, invalid);
    check(aligned && std::abs(*aligned.value_if() - 1) < 1e-15, "cosine aligned");
    check(opposite && std::abs(*opposite.value_if() + 1) < 1e-15, "cosine opposite");
    const std::array huge{max, 0.}, small{std::numeric_limits<double>::denorm_min(), 0.};
    value(n::norm(huge, empty, invalid), max);
    value(n::norm(small, empty, invalid), small[0]);
    value(n::cosine(huge, small, mismatch, empty, zero, invalid), 1);
    // Independent exact-form oracle: mixed extreme scales, no overflowing
    // product or underflow of the nonzero denominator. Both signs are tested.
    const std::array extreme_left{max, max, small[0], -small[0]};
    const std::array extreme_right{small[0], 0., -max, max};
    const auto mixed_extreme =
        n::cosine(extreme_left, extreme_right, mismatch, empty, zero, invalid);
    check(mixed_extreme && *mixed_extreme.value_if() == 0., "cosine mixed extremes");
    const std::array huge_pair{max, max}, tiny_pair{small[0], small[0]};
    const auto parallel = n::cosine(huge_pair, tiny_pair, mismatch, empty, zero, invalid);
    check(parallel && std::abs(*parallel.value_if() - 1.) < 1e-15, "cosine mixed parallel");
    const std::array orthogonal{max, -max};
    value(n::cosine(huge_pair, orthogonal, mismatch, empty, zero, invalid), 0.);

    failure(n::norm({}, empty, invalid), empty);
    failure(n::norm(bad, empty, invalid), invalid);
    failure(n::norm(overflow, empty, invalid), invalid);
    failure(n::dot(x, a, mismatch, empty, invalid), mismatch);
    failure(n::dot({}, {}, mismatch, empty, invalid), empty);
    failure(n::euclidean(x, a, mismatch, empty, invalid), mismatch);
    failure(n::euclidean({}, {}, mismatch, empty, invalid), empty);
    failure(n::euclidean(huge, std::array{-max, 0.}, mismatch, empty, invalid), invalid);
    failure(n::cosine(x, zeros, mismatch, empty, zero, invalid), zero);
    failure(n::cosine(x, bad, mismatch, empty, zero, invalid), invalid);
    failure(n::cosine(x, a, mismatch, empty, zero, invalid), mismatch);
    failure(n::cosine({}, {}, mismatch, empty, zero, invalid), empty);
    // Raw weighted sum is not a normalized weighted mean.
    const std::array signed_weights{1., -1., 0., 0.};
    value(n::weighted_sum_nonempty(a, signed_weights, mismatch, empty, invalid), -1);

    const auto kl = [](std::span<const double> p, std::span<const double> q) {
      return n::kl_natural_positive(p, q, mismatch, empty, undefined_term, invalid);
    };
    const std::array p{0.25, 0.75}, q{0.5, 0.5}, support_gap{0., 1.};
    const std::array negative{-0.25, 1.25}, nonfinite{nan, 1.}, infinite{inf, 1.};
    const std::array late_gap{1., 0.}, late_nonfinite{1., nan};
    value(kl(p, p), 0);
    const auto forward = kl(p, q), reverse = kl(q, p);
    check(forward &&
              std::abs(*forward.value_if() - (0.25 * std::log(0.5) + 0.75 * std::log(1.5))) < 1e-15,
          "KL forward oracle");
    check(reverse && std::abs(*reverse.value_if() - 0.5 * std::log(4. / 3.)) < 1e-15,
          "KL reverse oracle");
    failure(kl(p, support_gap), undefined_term);
    failure(kl(p, late_gap), undefined_term);
    failure(kl(p, late_nonfinite), invalid);
    failure(kl(support_gap, p), undefined_term);
    failure(kl(support_gap, support_gap), undefined_term);
    failure(kl(negative, q), undefined_term);
    failure(kl(p, negative), undefined_term);
    failure(kl(nonfinite, q), invalid);
    failure(kl(p, infinite), invalid);
    failure(kl(p, std::span(q).first(1)), mismatch);
    failure(kl({}, {}), empty);

    // Adjacent positive float64 values at small scale: log(p)-log(q) can
    // round to zero even though the arithmetic term is representable.
    const double base = std::ldexp(1., -600);
    const std::array anchor{base};
    for (double adjacent : {std::nextafter(base, 0.), std::nextafter(base, inf)}) {
      const std::array near{adjacent};
      const double first_order = adjacent * ((adjacent - base) / base);
      const auto term = kl(near, anchor);
      // For adjacent floats, the relative error of log(1+x) ~ x is < epsilon.
      check(term && std::abs((*term.value_if() - first_order) / first_order) <
                        4 * std::numeric_limits<double>::epsilon(),
            "KL adjacent positive operands");
    }
    // Extremely disparate operands must not require forming an overflowing ratio.
    const std::array tiny{std::numeric_limits<double>::denorm_min()}, one{1.};
    const auto extreme = kl(one, tiny);
    check(extreme && std::abs(*extreme.value_if() + std::log(tiny[0])) < 1e-12, "KL extreme ratio");
  }
  check(group == "scalar" || group == "reduction" || group == "all", "unknown group");
}
