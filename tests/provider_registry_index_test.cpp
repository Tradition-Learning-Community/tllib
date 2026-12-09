#include <cassert>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <tllib/providers/provider.hpp>
#include <utility>

namespace {
using namespace tllib;
using namespace tllib::providers;
using namespace tllib::runtime;
using namespace tllib::runtime::resources;

class Echo final : public Provider {
public:
  core::Result<ProviderResponse> invoke(const ProviderRequest& request,
                                        const ExecutionContext&) const override {
    assert(request.configuration.empty());
    return ProviderResponse{"out", request.payload};
  }
};
CapabilityId capability(std::string_view name) {
  return std::move(CapabilityId::parse(name)).take_value();
}
ProviderRegistration registration(std::string_view name,
                                  std::optional<ResourceBinding> binding = {}) {
  return {{capability(name), {1, 0, 0}, "provider", "in", "out", "fixture", true},
          std::make_shared<Echo>(),
          [](std::string_view) { return true; },
          [](std::string_view) { return true; },
          std::move(binding)};
}
ProviderRegistration bound(std::string_view name, std::string id, const ResourceAccess& access) {
  return registration(name, ResourceBinding{std::move(id), access, {true, false}});
}
void refusal(const core::Result<bool>& result, std::string_view code) {
  assert(!result && result.error_if()->stable_code == code);
}
} // namespace

int main() {
  // A common owner is not a common gate. Both alias directions must be checked.
  auto owner = std::make_shared<int>(1);
  auto a = std::move(ResourceAccess::create(owner)).take_value();
  auto b = std::move(ResourceAccess::create(owner)).take_value();
  auto c = std::move(ResourceAccess::create(owner)).take_value();
  ProviderRegistry::Builder original;
  assert(original.add(bound("one", "a", a)));
  assert(original.add(bound("two", "a", a)));
  refusal(original.add(bound("one", "a", b)), "RESOURCE_ALIAS_MISMATCH");
  refusal(original.add(bound("one", "b", a)), "RESOURCE_ALIAS_MISMATCH");
  refusal(original.add(bound("one", "a", a)), "DUPLICATE_PROVIDER");
  refusal(original.add(registration("one")), "PROVIDER_SELECTION_CONFLICT");
  assert(original.add(registration("legacy")));
  refusal(original.add(bound("legacy", "bad", a)), "RESOURCE_ALIAS_MISMATCH");
  refusal(original.add(bound("legacy", "b", b)), "PROVIDER_SELECTION_CONFLICT");
  assert(original.add(bound("one", "b", b)));

  // Failed registrations cannot leave stale entries in either index.
  assert(original.add(bound("new", "bad", c)));
  auto copied = original;
  ProviderRegistry::Builder assigned;
  assigned = copied;
  auto moved = std::move(assigned);
  refusal(moved.add(bound("third", "a", c)), "RESOURCE_ALIAS_MISMATCH");
  assert(moved.add(bound("third", "a", a)));
  auto frozen = moved.freeze();
  assert(frozen && frozen.value_if()->find(capability("third"), "a"));
  refusal(moved.add(registration("other")), "PROVIDER_REGISTRY_FROZEN");

  // A moved-from access has no identity. Preserve the existing null-gate semantics.
  auto invalid = c;
  auto valid = std::move(invalid);
  assert(!invalid.same_resource(invalid));
  assert(original.add(bound("null1", "null1", invalid)));
  refusal(original.add(bound("null2", "null1", invalid)), "RESOURCE_ALIAS_MISMATCH");
  assert(original.add(bound("null2", "null2", invalid)));
  assert(original.add(bound("three", "bad", valid)));
  auto complete = original.freeze();
  assert(complete && complete.value_if()->find(capability("one"), "b"));
  assert(complete.value_if()->binding(capability("two"), "a")->access.same_resource(a));
  // Caller configuration is discarded without mutating the caller's request.
  auto feature = std::move(core::FeatureId::parse("TLC-FC-00-MASTER-003")).take_value();
  ProviderRequest request{feature, capability("legacy"), "op", "in", "data", "specs", "corr"};
  request.configuration.emplace("forged", "caller");
  const auto response = complete.value_if()->invoke(request, {1, 0, 0}, {});
  assert(response && response.value_if()->payload == "data");
  assert(request.configuration.at("forged") == "caller");
}
