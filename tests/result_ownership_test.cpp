#include <cassert>
#include <memory>
#include <string>
#include <tllib/core/result.hpp>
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
} // namespace

int main() {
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
  return 0;
}
