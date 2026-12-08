#include "detail/numeric/information.hpp"
#include "detail/numeric/vector.hpp"
#include <array>
#include <cassert>
#include <limits>
#include <string_view>

int main() {
  using namespace tllib;
  using namespace detail::numeric;
  int calls = 0;
  const auto error = [&](std::string_view name) {
    return [&, name] {
      ++calls;
      return core::Error{core::ErrorCode::invalid_argument,
                         std::string(name),
                         "feature",
                         "source",
                         {{"key", "value"}},
                         "stable"};
    };
  };
  const auto bad = error("invalid"), zero = error("zero"), empty = error("empty"),
             mismatch = error("mismatch"), undefined = error("undefined");
  const std::array<double, 2> a{1, 2}, b{2, 3}, zeros{0, 0},
      nonfinite{std::numeric_limits<double>::infinity(), 0};
  assert(add(1, 2, bad) && divide_nonzero(2, 1, zero, bad));
  assert(sum_nonempty(a, empty, bad) && weighted_sum_nonempty(a, b, mismatch, empty, bad));
  assert(norm(a, empty, bad) && cosine(a, b, mismatch, empty, zero, bad));
  assert(kl_natural_positive(a, b, mismatch, empty, undefined, bad));
  assert(calls == 0);
  const auto check = [&](const auto& result, std::string_view expected, int count) {
    assert(!result && calls == count);
    const auto& e = *result.error_if();
    assert(e.code == core::ErrorCode::invalid_argument && e.message == expected);
    assert(e.feature_id == "feature" && e.provenance == "source" && e.stable_code == "stable");
    assert(e.context.at("key") == "value");
  };
  check(divide_nonzero(nonfinite[0], 0, zero, bad), "invalid", 1);
  check(divide_nonzero(1, 0, zero, bad), "zero", 2);
  check(cosine(a, {}, mismatch, empty, zero, bad), "mismatch", 3);
  check(cosine({}, {}, mismatch, empty, zero, bad), "empty", 4);
  check(cosine(zeros, nonfinite, mismatch, empty, zero, bad), "invalid", 5);
  check(cosine(zeros, a, mismatch, empty, zero, bad), "zero", 6);
  check(kl_natural_positive(zeros, a, mismatch, empty, undefined, bad), "undefined", 7);
}
