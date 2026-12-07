#pragma once
#include <atomic>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <tllib/core/identity.hpp>
#include <tllib/runtime/execution_context.hpp>
#include <tllib/runtime/resources/binding.hpp>
#include <utility>

namespace tllib::shared {
struct DescriptorEnvelope;
struct OpaqueValue;
struct ScientificReference;
} // namespace tllib::shared

namespace tllib::providers {
class CapabilityId {
 public:
  static core::Result<CapabilityId> parse(std::string_view text) {
    if(text.empty()) return core::invalid("Capability identifier cannot be empty");
    for(unsigned char c : text) if(c < 0x21 || c == 0x7f)
      return core::invalid("Capability identifier contains control or whitespace");
    return CapabilityId(std::string(text));
  }
  const std::string& str() const noexcept {return id_;}
  friend bool operator==(const CapabilityId&,const CapabilityId&)=default;
 private:
  explicit CapabilityId(std::string value):id_(std::move(value)){}
  std::string id_;
};
struct ProviderDescriptor {
  CapabilityId capability;
  core::Version interface_version;
  std::string provider_id;
  std::string input_contract;
  std::string output_contract;
  std::string provenance;
  bool concurrent_safe{false};
};
// Optional typed examination arguments. No scientific interpretation occurs
// at the port; provider adapters must preserve these supplied values.
struct ExaminationArguments {
  std::shared_ptr<const shared::DescriptorEnvelope> reference_bundle{};
  std::shared_ptr<const shared::OpaqueValue> opaque_input{};
  std::shared_ptr<const shared::ScientificReference> external_symbol{};
  std::string dependency_domain{};
};
struct ProviderRequest {
  core::FeatureId feature_id;
  CapabilityId capability;
  std::string operation_id;
  std::string input_contract;
  std::string payload;
  std::string specs_fingerprint;
  std::string correlation_id;
  // Empty selects only the original explicitly registered M00 port.
  std::string resource_id{};
  std::string expected_output_contract{};
  // Populated from the selected binding by the registry, not by the caller.
  std::map<std::string, std::string> configuration{};
  ExaminationArguments examination{};
};
struct ProviderResponse {
  std::string output_contract;
  std::string payload;
  std::string resource_id{};
  std::string provider_id{};
  // Present only when the evaluator declares a status; never inferred.
  std::optional<std::string> evaluation_status{};
};
class Provider {
 public:
  virtual ~Provider() = default;
  virtual core::Result<ProviderResponse> invoke(const ProviderRequest& request,
                                                const runtime::ExecutionContext& context) const = 0;
};
using PayloadValidator=std::function<bool(std::string_view)>;
struct ProviderRegistration {
  ProviderDescriptor descriptor;
  std::shared_ptr<const Provider> implementation;
  PayloadValidator input_validator;
  PayloadValidator output_validator;
  std::optional<runtime::resources::ResourceBinding> binding{};
};
class ProviderRegistry {
  using Key = std::pair<std::string, std::string>;
  using KeyView = std::pair<std::string_view, std::string_view>;
  struct KeyLess {
    using is_transparent = void;
    bool operator()(KeyView left, KeyView right) const noexcept {
      return left < right;
    }
  };
  struct Slot {
    ProviderRegistration registration;
    std::shared_ptr<std::atomic_flag> active=std::make_shared<std::atomic_flag>();
  };
 public:
  class Builder {
   public:
    core::Result<bool> add(ProviderRegistration registration) {
      if(frozen_) return failure("PROVIDER_REGISTRY_FROZEN","Provider registry was frozen");
      auto& d=registration.descriptor;
      if(d.provider_id.empty() || d.input_contract.empty() || d.output_contract.empty() ||
         d.provenance.empty() || !registration.implementation || !registration.input_validator || !registration.output_validator)
        return failure("INVALID_PROVIDER_DESCRIPTOR","Provider requires identity, contracts, provenance, ownership and validators");
      const auto& binding = registration.binding;
      if (binding) {
        using namespace runtime::resources;
        if (!valid_resource_id(binding->resource_id) ||
            (binding->mode != AccessMode::read && binding->mode != AccessMode::write))
          return failure("INVALID_RESOURCE_BINDING", "Invalid resource identity or access mode");
        // Verify the declared alias topology at registration. The host must
        // attest real-resource identity; pointer/owner equality is not proof.
        for (const auto& entry : slots_) {
          const auto& existing = entry.second.registration.binding;
          if (existing && ((existing->resource_id == binding->resource_id) !=
                           existing->access.same_resource(binding->access)))
            return failure("RESOURCE_ALIAS_MISMATCH",
                           "Inconsistent resource identity or access gate");
        }
      }
      // Keep the legacy M00 port usable without allowing it to become an
      // implicit fallback for a capability with resource-specific bindings.
      for (const auto& entry : slots_) {
        if (entry.first.first == d.capability.str() &&
            entry.second.registration.binding.has_value() != binding.has_value())
          return failure("PROVIDER_SELECTION_CONFLICT",
                         "Cannot mix bound and unbound ports for one capability");
      }
      const Key key{d.capability.str(), binding ? binding->resource_id : std::string{}};
      if (slots_.contains(key))
        return failure("DUPLICATE_PROVIDER", "Capability already registered for selected resource");
      slots_.emplace(key,Slot{std::move(registration),std::make_shared<std::atomic_flag>()});
      return true;
    }
    core::Result<ProviderRegistry> freeze() {
      if(frozen_)return failure("PROVIDER_REGISTRY_FROZEN","Provider registry was already frozen");
      frozen_=true;
      return ProviderRegistry(std::move(slots_));
    }
   private:
    bool frozen_{false};
    std::map<Key, Slot, KeyLess> slots_;
  };
  [[nodiscard]] const ProviderDescriptor* find(const CapabilityId& id) const noexcept {
    return find(id, {});
  }
  [[nodiscard]] const ProviderDescriptor* find(const CapabilityId& id,
                                               const std::string& resource_id) const noexcept {
    const auto* slot = find_slot(id, resource_id);
    return slot ? &slot->registration.descriptor : nullptr;
  }
  [[nodiscard]] const runtime::resources::ResourceBinding*
  binding(const CapabilityId& id, const std::string& resource_id) const noexcept {
    const auto* slot = find_slot(id, resource_id);
    return slot && slot->registration.binding ? &*slot->registration.binding : nullptr;
  }
  [[nodiscard]] core::Result<ProviderResponse> invoke(const ProviderRequest& request,
      const core::Version& expected_interface, const runtime::ExecutionContext& context) const {
    auto fail=[&](std::string code,std::string message) -> core::Error {
      return {core::ErrorCode::unavailable_capability,std::move(message),request.feature_id.str(),
              request.specs_fingerprint,{{"capability",request.capability.str()},{"correlation_id",request.correlation_id}},std::move(code)};
    };
    if(auto e=context.check()) {
      e->feature_id=request.feature_id.str();e->provenance=request.specs_fingerprint;
      return *e;
    }
    const auto* selected = find_slot(request.capability, request.resource_id);
    if (!selected)
      return fail("PROVIDER_REQUIRED",
                  "No provider for the explicitly selected capability and resource");
    const auto& slot = *selected;
    const auto& d=slot.registration.descriptor;
    if (d.interface_version != expected_interface || request.input_contract != d.input_contract ||
        (!request.expected_output_contract.empty() &&
         request.expected_output_contract != d.output_contract) ||
        request.operation_id.empty() || request.specs_fingerprint.empty())
      return fail("PROVIDER_INCOMPATIBLE","Provider interface or request contract differs");
    std::optional<runtime::resources::ResourceLease> lease;
    const auto& binding = slot.registration.binding;
    if (binding) {
      using namespace runtime::resources;
      if (!authorized(*binding))
        return fail("RESOURCE_ACCESS_DENIED", "Resource access is not authorized");
      // #351 must qualify external mutations before they are enabled.
      if (binding->mode == AccessMode::write)
        return fail("EXTERNAL_MUTATION_UNSUPPORTED",
                    "External mutation requires reconciliation support");
      auto acquired = binding->access.acquire(binding->mode, binding->rights, context);
      if (!acquired) {
        auto error = *acquired.error_if();
        error.feature_id = request.feature_id.str();
        error.provenance = request.specs_fingerprint;
        error.context.emplace("resource_id", request.resource_id);
        return error;
      }
      lease.emplace(std::move(acquired).take_value());
    }
    if(!d.concurrent_safe && slot.active->test_and_set(std::memory_order_acquire))
      return fail("PROVIDER_BUSY","Non-concurrent provider is already executing");
    struct Guard {
      std::shared_ptr<std::atomic_flag> flag;
      bool release;
      ~Guard(){if(release)flag->clear(std::memory_order_release);}
    } guard{slot.active,!d.concurrent_safe};
    try {
      if(!slot.registration.input_validator(request.payload))
        return fail("INVALID_PROVIDER_INPUT","Provider input failed declared validation");
      if (auto e = context.check()) {
        e->feature_id = request.feature_id.str();
        e->provenance = request.specs_fingerprint;
        return *e;
      }
      // Callbacks receive the registry's configuration, never caller overrides.
      auto effective = request;
      effective.configuration =
          binding ? binding->configuration : std::map<std::string, std::string>{};
      auto response = slot.registration.implementation->invoke(effective, context);
      if (auto e = context.after_external_call()) {
        e->feature_id = request.feature_id.str();
        e->provenance = request.specs_fingerprint;
        return *e;
      }
      if(!response) {
        auto e=*response.error_if();
        e.feature_id=request.feature_id.str();e.provenance=request.specs_fingerprint;
        if(!e.stable_code)e.stable_code="PROVIDER_EXECUTION_FAILED";
        return e;
      }
      const auto& data=*response.value_if();
      if (data.output_contract != d.output_contract)
        return fail("INVALID_PROVIDER_OUTPUT", "Provider response failed declared validation");
      const bool output_valid = slot.registration.output_validator(data.payload);
      // A validator may execute externally after the provider has had effects.
      // Cancellation/expiry at this safe point must not publish false success.
      if (auto e = context.after_external_call()) {
        e->feature_id = request.feature_id.str();
        e->provenance = request.specs_fingerprint;
        return *e;
      }
      if (!output_valid)
        return fail("INVALID_PROVIDER_OUTPUT", "Provider response failed declared validation");
      auto result = std::move(response).take_value();
      // The port identifies the actual selected provider and resource; these
      // fields are not interpreted as a scientific effect or qualification.
      result.resource_id = request.resource_id;
      result.provider_id = d.provider_id;
      return result;
    } catch (...) {
      const char* message = "Provider callback threw; external effects are unknown "
                            "and require reconciliation";
      auto error = fail("OUTCOME_INDETERMINATE", message);
      error.context.emplace("retry", "reconciliation_required");
      return error;
    }
  }
 private:
   // Avoid allocating a temporary composite key inside the noexcept lookup.
   [[nodiscard]] const Slot* find_slot(const CapabilityId& id,
                                       std::string_view resource_id) const noexcept {
     // The catalog is frozen. No callbacks, locks or resource consumption.
     const auto it = slots_.find(KeyView{id.str(), resource_id});
     return it == slots_.end() ? nullptr : &it->second;
   }
   explicit ProviderRegistry(std::map<Key, Slot, KeyLess> slots) : slots_(std::move(slots)) {}
   static core::Error failure(std::string code, std::string message) {
     return {
         core::ErrorCode::unavailable_capability, std::move(message), {}, {}, {}, std::move(code)};
   }
  std::map<Key, Slot, KeyLess> slots_;
};

// Native entry point for adapters. The supplied registry and context are borrowed
// for this synchronous call; there is no replacement registry or token.
[[nodiscard]] core::Result<ProviderResponse>
invoke_registered(const ProviderRegistry& registry, const ProviderRequest& request,
                  const core::Version& expected_interface,
                  const runtime::ExecutionContext& context);

} // namespace tllib::providers
