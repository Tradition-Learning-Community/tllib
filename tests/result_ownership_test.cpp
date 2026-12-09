#include <cassert>
#include <memory>
#include <stdexcept>
#include <string>
#include <tllib/core/result.hpp>
#include <type_traits>
#include <utility>

using tllib::core::Error;
using tllib::core::ErrorCode;
using tllib::core::Result;

namespace {
struct Tracked {
  explicit Tracked(int& count) : destructions(count) {}
  Tracked(const Tracked&) = delete;
  Tracked& operator=(const Tracked&) = delete;
  ~Tracked() {
    ++destructions;
  }
  int& destructions;
};
struct ThrowingValue {
  explicit ThrowingValue(int n) : value(n) {}
  ThrowingValue(const ThrowingValue& other) : value(other.value) {
    if (fail)
      throw std::runtime_error("copy");
  }
  ThrowingValue(ThrowingValue&& other) : value(other.value) {
    if (fail)
      throw std::runtime_error("move");
  }
  ThrowingValue& operator=(const ThrowingValue&) = default;
  ThrowingValue& operator=(ThrowingValue&&) = default;
  static inline bool fail = false;
  int value;
};
} // namespace

int main() {
  static_assert(!std::is_copy_constructible_v<Result<std::unique_ptr<Tracked>>>);
  static_assert(std::is_move_constructible_v<Result<std::unique_ptr<Tracked>>>);
  static_assert(std::is_nothrow_move_constructible_v<Result<int>>);
  int destructions = 0;
  {
    Result<std::unique_ptr<Tracked>> result(std::make_unique<Tracked>(destructions));
    assert(result && result.value_if() && *result.value_if());
    const auto* identity = result.value_if()->get();
    auto owner = std::move(result).take_value();
    assert(owner.get() == identity && destructions == 0);
    assert(result.has_value() && !*result.value_if() && !result.error_if());
    owner.reset();
    assert(destructions == 1);
  }
  assert(destructions == 1);

  Result<int> copyable(42);
  assert(std::move(copyable).take_value() == 42);
  const Result<std::string> original(std::string{"copiable"});
  auto copy = original;
  assert(std::move(copy).take_value() == "copiable");
  assert(original && *original.value_if() == "copiable" && !original.error_if());
  Result<std::unique_ptr<Tracked>> failed(Error{ErrorCode::invalid_domain,
                                                "incompatible",
                                                "TLC-FC-00-MASTER-003",
                                                "snapshot",
                                                {{"reason", "test"}},
                                                "INCOMPATIBLE_DOMAIN"});
  assert(!failed && failed.error_if() && !failed.value_if());
  try {
    (void)std::move(failed).take_value();
    return 1;
  } catch (const std::bad_variant_access&) {
    const auto* error = failed.error_if();
    assert(error && error->stable_code == "INCOMPATIBLE_DOMAIN");
    assert(error->code == ErrorCode::invalid_domain && error->message == "incompatible");
    assert(error->feature_id == "TLC-FC-00-MASTER-003");
    assert(error->provenance == "snapshot" && error->context.at("reason") == "test");
  }
  assert(destructions == 1);
  const Error prior = *failed.error_if();
  auto moved_failure = std::move(failed);
  assert(!moved_failure && moved_failure.error_if()->context == prior.context);
  assert(!failed && failed.error_if()->stable_code == prior.stable_code);
  failed = std::move(moved_failure);
  assert(!failed && failed.error_if()->context == prior.context);
  assert(!moved_failure && moved_failure.error_if()->message == prior.message);
  Result<int> error_copy(prior);
  const auto error_copy2 = error_copy;
  error_copy = Result<int>(42);
  assert(error_copy && *error_copy.value_if() == 42);
  assert(!error_copy2 && error_copy2.error_if()->context == prior.context);
  error_copy = error_copy2;
  assert(!error_copy && error_copy.error_if()->stable_code == prior.stable_code);
  Error independent = prior;
  Result<int> captured(independent);
  independent.context.clear();
  assert(captured.error_if()->context == prior.context);
  Result<ThrowingValue> target(prior);
  Result<ThrowingValue> source(ThrowingValue{7});
  ThrowingValue::fail = true;
  for (const bool move : {false, true}) {
    try {
      if (move)
        target = std::move(source);
      else
        target = source;
      return 1;
    } catch (const std::runtime_error&) {
      assert(!target.has_value() && !target.value_if());
      const auto* error = target.error_if();
      assert(error && error->code == prior.code && error->message == prior.message);
      assert(error->feature_id == prior.feature_id && error->provenance == prior.provenance);
      assert(error->context == prior.context && error->stable_code == prior.stable_code);
    }
  }
  ThrowingValue::fail = false;
  target = source;
  assert(target && target.value_if()->value == 7 && !target.error_if());
  target = Result<ThrowingValue>(prior);
  assert(!target && target.error_if()->stable_code == prior.stable_code);
  target = std::move(source);
  assert(target && target.value_if()->value == 7);
  return 0;
}
