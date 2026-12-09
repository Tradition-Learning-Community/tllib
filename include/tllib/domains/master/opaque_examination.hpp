#pragma once
#include <tllib/domains/master/opaque_contracts.hpp>
#include <tllib/runtime/registry.hpp>
#include <tllib/shared/contracts.hpp>

namespace tllib::domains::master {
// Local examination of supplied references only. No Master is constructed,
// recognized or qualified, and no dynamics are executed by this wrapper.
enum class ExaminationMode { unresolved, evaluated };
struct OpaqueExaminationRequest {
  core::FeatureId feature_id;
  shared::ReferenceCollection objects, relations;
  std::vector<shared::UnresolvedItem> unresolved;
  shared::Traceability source_provenance;
  std::optional<shared::OpaqueValue> opaque_inputs{};
};
// The caller supplies an already resolved, read-only external symbol. The
// actual resolution/authority must be supplied by #288/#344 at integration;
// this local API does not resolve or qualify a scientific entity.
struct SuppliedReadOnlySymbol {
  std::string domain;
  shared::ScientificReference reference;
};
struct OpaqueEvaluationSelection {
  runtime::CapabilityRequirement requirement;
  std::string resource_id;
};
class OpaqueExaminationResult final {
public:
  [[nodiscard]] const shared::DescriptorEnvelope& descriptor() const& noexcept {
    return descriptor_;
  }
  [[nodiscard]] const std::string& evaluation_status() const& noexcept {
    return status_;
  }
  [[nodiscard]] const std::optional<providers::ProviderResponse>&
  provider_response() const& noexcept {
    return response_;
  }
  [[nodiscard]] const std::optional<SuppliedReadOnlySymbol>& external_symbol() const& noexcept {
    return symbol_;
  }
  const shared::DescriptorEnvelope& descriptor() const&& = delete;
  const std::string& evaluation_status() const&& = delete;
  const std::optional<providers::ProviderResponse>& provider_response() const&& = delete;
  const std::optional<SuppliedReadOnlySymbol>& external_symbol() const&& = delete;

private:
  friend core::Result<OpaqueExaminationResult>
  examine_opaque(std::string_view, const OpaqueExaminationRequest&, ExaminationMode,
                 const providers::ProviderRegistry&, const runtime::ExecutionContext&,
                 const std::optional<OpaqueEvaluationSelection>&,
                 const std::optional<SuppliedReadOnlySymbol>&);
  OpaqueExaminationResult(shared::DescriptorEnvelope descriptor, std::string status,
                          std::optional<providers::ProviderResponse> response,
                          std::optional<SuppliedReadOnlySymbol> symbol)
      : descriptor_(std::move(descriptor)), status_(std::move(status)),
        response_(std::move(response)), symbol_(std::move(symbol)) {}
  shared::DescriptorEnvelope descriptor_;
  std::string status_;
  std::optional<providers::ProviderResponse> response_;
  std::optional<SuppliedReadOnlySymbol> symbol_;
};
namespace detail {
inline bool exact_ids(const shared::ReferenceCollection& collection,
                      std::span<const std::string_view> expected) {
  if (collection.validate() || collection.members.size() != expected.size())
    return false;
  // Sets/maps with no ordering guarantee cannot attest the exact order.
  if (collection.kind != shared::CollectionKind::sequence &&
      collection.kind != shared::CollectionKind::ordered_set)
    return false;
  for (std::size_t i = 0; i < expected.size(); ++i) {
    const auto& member = collection.members[i];
    if (const auto* id = std::get_if<std::string>(&member)) {
      if (*id != expected[i])
        return false;
    } else {
      const auto& reference = std::get<shared::ScientificReference>(member);
      if (!reference.object_id || *reference.object_id != expected[i])
        return false;
    }
  }
  return true;
}
inline bool exact_unresolved(const std::vector<shared::UnresolvedItem>& items,
                             std::span<const std::string_view> expected) {
  if (items.size() != expected.size())
    return false;
  for (std::size_t i = 0; i < expected.size(); ++i)
    if (items[i].validate() || items[i].unresolved_id != expected[i])
      return false;
  return true;
}
} // namespace detail
[[nodiscard]] inline core::Result<OpaqueExaminationResult>
examine_opaque(std::string_view contract_id, const OpaqueExaminationRequest& request,
               ExaminationMode mode, const providers::ProviderRegistry& registry,
               const runtime::ExecutionContext& context,
               const std::optional<OpaqueEvaluationSelection>& selection = {},
               const std::optional<SuppliedReadOnlySymbol>& symbol = {}) {
  auto fail = [&](std::string code, std::string message,
                  core::ErrorCode category = core::ErrorCode::invalid_argument) -> core::Error {
    return {category, std::move(message), request.feature_id.str(), std::string(specs_snapshot),
            {},       std::move(code)};
  };
  if (auto cancelled = context.check())
    return *cancelled;
  const auto* contract = find_opaque_contract(contract_id);
  if (!contract || request.feature_id.str() != contract->feature_id)
    return fail("MASTER_INVALID_FEATURE_ID", "Feature identity does not match opaque contract");
  if (!detail::exact_ids(request.objects, contract->objects) ||
      !detail::exact_ids(request.relations, contract->relations))
    return fail("MASTER_REFERENCE_SET_MISMATCH",
                "Exact ordered object or relation references differ");
  if (!detail::exact_unresolved(request.unresolved, contract->unresolved))
    return fail(contract->unresolved.empty() ? "MASTER_REFERENCE_SET_MISMATCH"
                                             : "MASTER_UNRESOLVED_SET_MISMATCH",
                "Exact ordered unresolved references differ");
  if (request.source_provenance.validate() ||
      std::none_of(request.source_provenance.categories.begin(),
                   request.source_provenance.categories.end(),
                   [](const auto& category) { return !category.empty(); }) ||
      (request.opaque_inputs && request.opaque_inputs->validate()))
    return fail("MASTER_PRESERVATION_VIOLATION",
                "Missing or invalid source provenance or opaque input");
  shared::DescriptorEnvelope envelope{
      request.feature_id,
      "opaque_evaluation_result",
      {{"scientific_object_refs", request.objects}, {"relation_refs", request.relations}},
      request.unresolved,
      {},
      request.source_provenance};
  if (!contract->dependency.empty())
    envelope.dependencies.emplace_back(contract->dependency);
  envelope.package_status = core::PackageStatus::finalized;
  envelope.scientific_status = contract->unresolved.empty()
                                   ? core::ScientificStatus::external_provider_required
                                   : core::ScientificStatus::preserved_unresolved;
  envelope.execution_status = core::ExecutionStatus::conditionally_executable;
  if (auto error = envelope.validate())
    return fail("MASTER_PRESERVATION_VIOLATION", error->message);
  if (mode == ExaminationMode::unresolved) {
    return OpaqueExaminationResult(std::move(envelope), "unresolved", {}, {});
  }
  if (mode != ExaminationMode::evaluated)
    return fail("MASTER_PRESERVATION_VIOLATION", "Unknown examination mode");
  if (!contract->dependency.empty() &&
      (!symbol || symbol->domain != contract->dependency || symbol->reference.validate() ||
       !symbol->reference.object_id || symbol->reference.object_id->empty()))
    return fail("MASTER_EXTERNAL_DEPENDENCY_UNAVAILABLE",
                "Required read-only external symbol unavailable",
                core::ErrorCode::unavailable_capability);
  if (!selection || selection->resource_id.empty() ||
      !registry.find(selection->requirement.id, selection->resource_id))
    return fail("MASTER_OPAQUE_PROVIDER_REQUIRED",
                "Explicit resource-bound opaque provider required",
                core::ErrorCode::unavailable_capability);
  const auto* binding = registry.binding(selection->requirement.id, selection->resource_id);
  if (!binding || binding->mode != runtime::resources::AccessMode::read || !binding->rights.read)
    return fail("MASTER_OPAQUE_PROVIDER_FAILURE",
                "Evaluation requires an authorized read-only binding",
                core::ErrorCode::unavailable_capability);
  providers::ExaminationArguments arguments;
  arguments.reference_bundle = std::make_shared<const shared::DescriptorEnvelope>(envelope);
  if (request.opaque_inputs)
    arguments.opaque_input = std::make_shared<const shared::OpaqueValue>(*request.opaque_inputs);
  if (!contract->dependency.empty()) {
    arguments.external_symbol =
        std::make_shared<const shared::ScientificReference>(symbol->reference);
    arguments.dependency_domain = symbol->domain;
  }
  const std::vector<runtime::CapabilityRequirement> declared{selection->requirement};
  runtime::ProviderAccess access(request.feature_id, contract->operation_id, specs_snapshot,
                                 context.correlation_id, declared, registry, context,
                                 {{selection->requirement.id.str(), selection->resource_id}});
  auto response = access.invoke(
      selection->requirement.id,
      request.opaque_inputs ? request.opaque_inputs->payload : std::string{}, std::move(arguments));
  if (!response) {
    const auto& error = *response.error_if();
    const auto code = error.stable_code.value_or("");
    if (code == "OUTCOME_INDETERMINATE" || code == "CANCELLED" || code == "TIMEOUT")
      return error;
    auto mapped = fail(code == "PROVIDER_REQUIRED"         ? "MASTER_OPAQUE_PROVIDER_REQUIRED"
                       : code == "INVALID_PROVIDER_OUTPUT" ? "MASTER_PRESERVATION_VIOLATION"
                                                           : "MASTER_OPAQUE_PROVIDER_FAILURE",
                       "Opaque provider unavailable, failed or incompatible",
                       core::ErrorCode::unavailable_capability);
    mapped.context = error.context;
    mapped.context.emplace("cause", code);
    return mapped;
  }
  // All nine pinned optimized IRs declare exactly evaluated/unresolved.
  // This is the provider's reported status, not a scientific qualification.
  const auto& reported = response.value_if()->evaluation_status;
  if (!reported || (*reported != "evaluated" && *reported != "unresolved"))
    return fail("MASTER_PRESERVATION_VIOLATION", "Evaluator did not supply a valid status");
  auto value = std::move(response).take_value();
  auto status = *value.evaluation_status; // Preserve even a provider's unresolved response.
  return OpaqueExaminationResult(std::move(envelope), std::move(status), std::move(value),
                                 contract->dependency.empty() ? std::nullopt : symbol);
}
} // namespace tllib::domains::master
