#pragma once
#include <tllib/runtime/registry.hpp>

// Test-only forwarding handler. No TLC-FC implementation, scientific result,
// default provider or extra ProviderRegistry is installed.
namespace tllib::test {
class ForwardProvider final : public runtime::FeatureHandler {
public:
  core::Result<std::string> execute(const runtime::Invocation& invocation,
                                   runtime::ProviderAccess& access,
                                   const runtime::ExecutionContext&) const override {
    const auto cap = providers::CapabilityId::parse("test.cap");
    if (!cap)
      return *cap.error_if();
    auto result = access.invoke(*cap.value_if(), invocation.payload);
    if (!result)
      return *result.error_if();
    return std::move(result).take_value().payload;
  }
};

inline core::Result<std::string> dispatch_provider_fixture(const providers::ProviderRegistry& registry,
                                                         const runtime::ExecutionContext& context) {
  // Synthetic identity and contracts for the transport test only.
  const auto fid = core::FeatureId::parse("TLC-FC-99-FIXTURE-001");
  const auto domain = core::DomainId::parse("fixture");
  const auto snapshot = core::Fingerprint::parse(std::string(40, 'a'));
  const auto cap = providers::CapabilityId::parse("test.cap");
  if (!fid || !domain || !snapshot || !cap)
    return core::invalid("Invalid test fixture");
  const auto validate_input = [](std::string_view input) {
    return input == std::string_view("in\0", 3);
  };
  const auto validate_output = [](std::string_view output) {
    return output == std::string_view("out\0", 4);
  };
  runtime::FeatureImplementation fixture{
      *fid.value_if(),
      *domain.value_if(),
      {1, 0, 0},
      *snapshot.value_if(),
      core::ExecutionStatus::conditionally_executable,
      "test fixture only",
      "test.operation",
      {{*cap.value_if(), {1, 0, 0}, "test.input", "test.output"}},
      {},
      std::make_shared<ForwardProvider>(),
      validate_input,
      validate_output,
      false,
      core::PackageStatus::finalized,
      core::ScientificStatus::external_provider_required};
  runtime::FeatureRegistry::Builder builder(*snapshot.value_if());
  auto added = builder.add(std::move(fixture));
  if (!added)
    return *added.error_if();
  auto frozen = builder.freeze();
  if (!frozen)
    return *frozen.error_if();
  const std::string payload("in\0", 3);
  const runtime::Invocation invocation{*fid.value_if(), "test.operation", payload, "trace-1"};
  // Production dispatch/ProviderAccess consume the exact borrowed registry and context.
  return frozen.value_if()->dispatch(invocation, registry, context);
}
} // namespace tllib::test
