#pragma once
#include <tllib/shared/preserved_evidence.hpp>
namespace tllib::domains::community {
inline constexpr std::string_view science_path = "maths/02-community/community.md";
struct SpecificationRequest {
  std::string feature_id, operation;
  std::vector<shared::OpaqueValue> opaque_values;
  std::optional<shared::Traceability> supplied_source_references;
};
namespace detail {
inline std::string feature(unsigned n) {
  return shared::detail::padded_id("TLC-FC-02-COMMUNITY-", n);
}
inline std::array<std::vector<std::string>, 8> paths(unsigned n) {
  auto id = feature(n);
  auto p = shared::detail::standard_paths("community", id, science_path,
                                          "registry/ir/" + id + "/ir.yaml",
                                          "registry/test-plans/" + id + "/test-plan.yaml");
  p[2].push_back("ir/" + id + "/ir.candidate.json");
  p[7] = {"registry/domain-finalization/community/decision-required.yaml",
          "registry/domain-finalization/community/manifest.yaml"};
  return p;
}
inline std::vector<std::string> objects(unsigned n) {
  std::vector<std::string> r;
  for (auto i : n == 3 ? std::array<unsigned, 3>{29, 40, 44} : std::array<unsigned, 3>{27, 28, 30})
    r.push_back(shared::detail::padded_id("TLC-SO-COMMUNITY-", i));
  return r;
}
inline std::vector<std::string> unresolved_ids() {
  std::vector<std::string> r;
  for (unsigned i = 1; i <= 29; ++i)
    r.push_back(shared::detail::padded_id("TLC-UT-COMMUNITY-", i));
  return r;
}
} // namespace detail
class CommunitySpecificationResult final {
public:
  [[nodiscard]] static core::Result<CommunitySpecificationResult>
  process_003(SpecificationRequest r, shared::Traceability t,
              std::vector<shared::UnresolvedItem> u) {
    return process(3, std::move(r), std::move(t), std::move(u));
  }
  [[nodiscard]] static core::Result<CommunitySpecificationResult>
  process_004(SpecificationRequest r, shared::Traceability t,
              std::vector<shared::UnresolvedItem> u) {
    return process(4, std::move(r), std::move(t), std::move(u));
  }
  [[nodiscard]] std::string feature_id() const {
    return detail::feature(n_);
  }
  // Completion of the structural request is distinct from scientific status.
  [[nodiscard]] static constexpr std::string_view state() noexcept {
    return "completed";
  }
  [[nodiscard]] static constexpr std::string_view status() noexcept {
    return "preserved_unresolved";
  }
  [[nodiscard]] static std::vector<std::string> dependencies() {
    return {};
  }
  [[nodiscard]] static constexpr bool deterministic_serialization() noexcept {
    return true;
  }
  [[nodiscard]] std::vector<std::string> source_objects() const {
    return detail::objects(n_);
  }
  [[nodiscard]] const std::vector<shared::OpaqueValue>& opaque_values() const& noexcept {
    return opaque_;
  }
  const std::vector<shared::OpaqueValue>& opaque_values() const&& = delete;
  [[nodiscard]] const std::vector<shared::UnresolvedItem>& unresolved() const& noexcept {
    return unresolved_;
  }
  const std::vector<shared::UnresolvedItem>& unresolved() const&& = delete;
  [[nodiscard]] const shared::Traceability& provenance() const& noexcept {
    return trace_;
  }
  const shared::Traceability& provenance() const&& = delete;
  [[nodiscard]] const shared::Traceability& source_artifacts() const& noexcept {
    return trace_;
  }
  const shared::Traceability& source_artifacts() const&& = delete;
  [[nodiscard]] const shared::Traceability& traceability() const& noexcept {
    return trace_;
  }
  const shared::Traceability& traceability() const&& = delete;
  [[nodiscard]] std::string canonical() const {
    shared::wire::Writer w(feature_id());
    w.add(status());
    shared::detail::write_strings(w, source_objects());
    w.sequence(opaque_);
    w.sequence(unresolved_);
    w.add(trace_.canonical());
    return std::move(w.data);
  }
  [[nodiscard]] static core::Result<CommunitySpecificationResult> from_wire(std::string_view bytes,
                                                                            unsigned n) {
    auto id = detail::feature(n);
    auto d = shared::wire::decode(bytes, id);
    if (!d)
      return *d.error_if();
    shared::detail::EvidenceReader reader{*d.value_if()};
    std::string status;
    std::vector<std::string> objects;
    SpecificationRequest r{id, "validate_feature_specification", {}, {}};
    shared::Traceability t;
    std::vector<shared::UnresolvedItem> u;
    if (!reader.string(status) || !reader.strings(objects) ||
        !reader.sequence(r.opaque_values, shared::wire::read_opaque) ||
        !reader.sequence(u, shared::wire::read_unresolved) || !reader.trace(t) || !reader.done())
      return core::invalid("Invalid specification transport");
    return shared::detail::verify_roundtrip(process(n, std::move(r), std::move(t), std::move(u)),
                                            bytes);
  }

private:
  CommunitySpecificationResult(unsigned n, std::vector<shared::OpaqueValue> v,
                               shared::Traceability t, std::vector<shared::UnresolvedItem> u)
      : n_(n), opaque_(std::move(v)), trace_(std::move(t)), unresolved_(std::move(u)) {}
  static core::Result<CommunitySpecificationResult> process(unsigned n, SpecificationRequest r,
                                                            shared::Traceability t,
                                                            std::vector<shared::UnresolvedItem> u) {
    auto id = detail::feature(n);
    auto err = [&](std::string code, std::string msg,
                   core::ErrorCode kind = core::ErrorCode::invalid_argument) {
      return shared::source_record_error(id, "COMMUNITY_ERR_" + std::move(code), std::move(msg),
                                         kind);
    };
    if ((n != 3 && n != 4) || r.feature_id != id)
      return err("FEATURE_ID_MISMATCH", "Unexpected feature identity");
    if (r.operation == "request_scientific_execution")
      return err("UNSUPPORTED_EXECUTION_REQUEST", "No scientific execution",
                 core::ErrorCode::unavailable_capability);
    if (r.operation != "describe_feature_specification" &&
        r.operation != "validate_feature_specification")
      return err("UNSUPPORTED_EXECUTION_REQUEST", "Unknown specification operation");
    if (!shared::detail::trace_paths(t, detail::paths(n)))
      return err("SOURCE_ARTIFACT_MISSING", "Source artifact missing");
    auto& source = t.categories[0][0];
    const auto range = n == 3 ? shared::LineRange{67, 134} : shared::LineRange{49, 76};
    if (source.line_range != range || (r.supplied_source_references &&
                                       r.supplied_source_references->canonical() != t.canonical()))
      return err("TRACEABILITY_INCOMPLETE", "Source reference mismatch");
    if (!shared::detail::unresolved_ids(u, detail::unresolved_ids()))
      return err("UNRESOLVED_NOT_PRESERVED", "Expected all 29 unresolved entries in source order");
    if (!shared::detail::opaque_valid(r.opaque_values))
      return err("OPAQUE_VALUE_INTERPRETATION", "Invalid opaque evidence");
    return CommunitySpecificationResult(n, std::move(r.opaque_values), std::move(t), std::move(u));
  }
  unsigned n_;
  std::vector<shared::OpaqueValue> opaque_;
  shared::Traceability trace_;
  std::vector<shared::UnresolvedItem> unresolved_;
};
} // namespace tllib::domains::community
