#pragma once

#include <algorithm>
#include <sstream>
#include <string>
#include <string_view>
#include <tllib/generated/feature_metadata.hpp>
#include <tllib/shared/contracts.hpp>
#include <vector>

namespace tllib::domains::scientific_boundaries {

// A local description of the locked scientific boundary, never a system graph.
struct DependencyBoundary {
  std::vector<int> confirmed, unresolved, nonproven, runtime, downstream, companions, unpublished;
  friend bool operator==(const DependencyBoundary&, const DependencyBoundary&) = default;
};
struct BoundaryDeclaration {
  const shared::DescriptorEnvelope envelope;
  const DependencyBoundary dependencies;
  const std::vector<shared::OpaqueValue> claims;
  const std::vector<std::string> forbidden;
  const std::string refusal_code;
  // Feature-local unresolved scientific dependencies, distinct from domain scope.
  const std::vector<int> feature_scientific_unresolved;
};

namespace detail {
struct Spec {
  std::string_view suffix, source, objects, relations, unresolved_prefix, unresolved, statement,
      forbidden, refusal;
  DependencyBoundary dependencies;
  std::size_t first{}, last{};
};
inline const std::vector<Spec>& specs() {
  static const std::vector<Spec> values = {
      {"17-CASCADE-TRANSMISSION-039",
       "maths/17-cascade-transmission/cascade-transmission-system.md",
       "TLC-SO-CAS-175 TLC-SO-CAS-153 TLC-SO-CAS-023 TLC-SO-CAS-157 TLC-SO-CAS-176 TLC-SO-CAS-177 "
       "TLC-SO-CAS-178",
       "TLC-SR-CAS-043",
       "TLC-UR-CAS-",
       "032 033 041 045 061 062 083 087 091",
       "Conservation of the dynamic essential: preserve the source hypotheses and conclusion, not "
       "a proof.",
       "execute_proof",
       "ScientificBoundaryPartial",
       {{}, {4}, {9, 19, 22, 24, 29, 34}, {}, {}, {}, {}},
       219,
       219},
      {"17-CASCADE-TRANSMISSION-040",
       "maths/17-cascade-transmission/cascade-transmission-system.md",
       "TLC-SO-CAS-280 TLC-SO-CAS-281 TLC-SO-CAS-175",
       "TLC-SR-CAS-067",
       "TLC-UR-CAS-",
       "007 008 044 057 061 062 070 082 092",
       "The conservation proof invokes an undefined norm on time-dependent sets and derivative "
       "hypotheses.",
       "select_norm complete_proof",
       "ScientificBoundaryUnresolved",
       {{}, {4}, {9, 19, 22, 24, 29, 34}, {}, {}, {}, {}},
       297,
       297},
      {"17-CASCADE-TRANSMISSION-041",
       "maths/17-cascade-transmission/cascade-transmission-system.md",
       "TLC-SO-CAS-179 TLC-SO-CAS-180 TLC-SO-CAS-181 TLC-SO-CAS-182 TLC-SO-CAS-183 TLC-SO-CAS-188 "
       "TLC-SO-CAS-189 TLC-SO-CAS-190 TLC-SO-CAS-184 TLC-SO-CAS-185 TLC-SO-CAS-186 TLC-SO-CAS-187",
       "TLC-SR-CAS-044 TLC-SR-CAS-045",
       "TLC-UR-CAS-",
       "018 019 024 026 029 051 057 064 067 073",
       "Existence of the optimum of the source objective under the supplied concavity and "
       "compactness assumptions.",
       "execute_optimizer infer_uniqueness infer_kkt infer_hessian invent_search_space",
       "ScientificBoundaryPartial",
       {{}, {4}, {9, 19, 22, 24, 29, 34}, {}, {}, {}, {}},
       220,
       227},
      {"17-CASCADE-TRANSMISSION-042",
       "maths/17-cascade-transmission/cascade-transmission-system.md",
       "TLC-SO-CAS-179 TLC-SO-CAS-180 TLC-SO-CAS-181 TLC-SO-CAS-182 TLC-SO-CAS-183 TLC-SO-CAS-188 "
       "TLC-SO-CAS-189 TLC-SO-CAS-190 TLC-SO-CAS-184 TLC-SO-CAS-185 TLC-SO-CAS-186 TLC-SO-CAS-187",
       "TLC-SR-CAS-044 TLC-SR-CAS-045",
       "TLC-UR-CAS-",
       "013 014 016 020 022 028 034 040 043 049 050 056 057 058 059 060 065 066",
       "No optimization procedure or admissible set construction is defined.",
       "invent_optimizer invent_tie_breaking invent_tolerance invent_gradient invent_kkt "
       "invent_convergence",
       "ScientificBoundaryUnresolved",
       {{}, {4}, {9, 19, 22, 24, 29, 34}, {}, {}, {}, {}},
       220,
       227},
      {"17-CASCADE-TRANSMISSION-043",
       "maths/17-cascade-transmission/cascade-transmission-system.md",
       "TLC-SO-CAS-191 TLC-SO-CAS-192 TLC-SO-CAS-193 TLC-SO-CAS-194 TLC-SO-CAS-195 TLC-SO-CAS-197 "
       "TLC-SO-CAS-196 TLC-SO-CAS-200 TLC-SO-CAS-198 TLC-SO-CAS-201 TLC-SO-CAS-199",
       "TLC-SR-CAS-046",
       "TLC-UR-CAS-",
       "030 031 047 059 061 067 068 069 070 087 088",
       "Adaptive resilience: preserve the perturbation hypothesis and recovery time bound as a "
       "claim.",
       "identify_spectral_and_legitimacy_L identify_preservation_and_perturbation_P",
       "ProviderRequired",
       {{}, {4}, {9, 19, 22, 24, 29, 34}, {}, {}, {}, {}},
       228,
       233},
      {"17-CASCADE-TRANSMISSION-044",
       "maths/17-cascade-transmission/cascade-transmission-system.md",
       "TLC-SO-CAS-191 TLC-SO-CAS-192 TLC-SO-CAS-193 TLC-SO-CAS-194 TLC-SO-CAS-195 TLC-SO-CAS-197 "
       "TLC-SO-CAS-196 TLC-SO-CAS-200 TLC-SO-CAS-198 TLC-SO-CAS-201 TLC-SO-CAS-199",
       "TLC-SR-CAS-046",
       "TLC-UR-CAS-",
       "017 020 028 049 057 062 067 068 069 082 086 087 088 089",
       "L, norms, gradients and zero denominators remain undefined.",
       "select_laplacian select_norm insert_epsilon invent_infinity_convention "
       "invent_denominator_fallback",
       "ScientificBoundaryUnresolved",
       {{}, {4}, {9, 19, 22, 24, 29, 34}, {}, {}, {}, {}},
       228,
       233},
      {"17-CASCADE-TRANSMISSION-064",
       "maths/17-cascade-transmission/cascade-transmission-system.md",
       "TLC-SO-CAS-004 TLC-SO-CAS-114 TLC-SO-CAS-053 TLC-SO-CAS-003 TLC-SO-CAS-039 TLC-SO-CAS-040 "
       "TLC-SO-CAS-041 TLC-SO-CAS-072 TLC-SO-CAS-073 TLC-SO-CAS-074 TLC-SO-CAS-075 TLC-SO-CAS-076 "
       "TLC-SO-CAS-077 TLC-SO-CAS-028 TLC-SO-CAS-027 TLC-SO-CAS-022 TLC-SO-CAS-009 TLC-SO-CAS-010 "
       "TLC-SO-CAS-234 TLC-SO-CAS-280 TLC-SO-CAS-281 TLC-SO-CAS-175",
       "TLC-SR-CAS-062 TLC-SR-CAS-063 TLC-SR-CAS-064 TLC-SR-CAS-065 TLC-SR-CAS-066 TLC-SR-CAS-067",
       "TLC-UR-CAS-",
       "012 098 099 100 101 102 103 104 105",
       "Preserve domain 17 scientific and runtime ownership boundaries and eight shared contracts.",
       "invent_dependency invent_shared_contract",
       "SourceBoundaryExceeded",
       {{}, {4}, {9, 19, 22, 24, 29, 34}, {}, {}, {}, {}}},
      {"21-FAIRNESS-018",
       "maths/21-fairness/fairness.md",
       "",
       "",
       "TLC-UR-FAIRNESS-",
       "001 002 003 004 005 006 007 008 009 010 011 012 013 014",
       "Preserve the Fairness unresolved science and downstream dependency 20 -> 21.",
       "invent_bias_component invent_category invent_score invent_expectation_estimator "
       "invent_correlation_estimator invent_KL_estimator invent_optimizer invent_argmax_search "
       "invent_weight_normalization invent_residual_legitimacy_classifier invent_gradient "
       "invent_derivative invent_integrator clamp_procedural_robustness repair_lagrangian_sign "
       "choose_entropy_sign regularize_zero_denominator silently_calibrate_threshold "
       "reverse_robustness_fairness_dependency publish_robustness",
       "FairnessScientificProviderRequired",
       {{}, {}, {}, {}, {20}, {}, {20, 32, 35}}},
      {"29-GENERATIONAL-PROPAGATION-028",
       "reports/handoff/wave-3-dependency-analysis.md",
       "",
       "",
       "",
       "",
       "G_t and related domain 29 semantics remain provider-owned; 30 and 31 are future consumers.",
       "add_dependency_29_to_28 add_dependency_29_to_30 add_dependency_29_to_31 "
       "redefine_G_t_in_consumer bind_dJdx_to_domain_28",
       "",
       {{4}, {}, {28, 30, 31}, {}, {30, 31}, {}, {}}},
      {"30-EXPANSION-029",
       "maths/30-expansion/expansion.md",
       "",
       "",
       "",
       "",
       "Scientific dependencies exactly 04, 24, 29; no dependency on 31.",
       "invent_science",
       "",
       {{4, 24, 29}, {}, {31}, {}, {}, {}, {}}},
      {"31-INSTITUTIONALIZATION-037",
       "maths/31-institutionalization/institutionalization.md",
       "TLC-SO-INS-005 TLC-SO-INS-029 TLC-SO-INS-041 TLC-SO-INS-045 TLC-SO-INS-062",
       "TLC-SR-INS-018 TLC-SR-INS-023 TLC-SR-INS-025 TLC-SR-INS-037 TLC-SR-INS-054",
       "TLC-UR-INS-",
       "019 027",
       "Preserve confirmed dependencies 04 and 29, unresolved 24 and rejected 30.",
       "promote_31_to_24 add_31_to_30 invent_runtime_edge redefine_external_concept "
       "invent_shared_contract",
       "Domain31DependencyBoundaryViolation",
       {{4, 29}, {24}, {30}, {}, {}, {}, {}}},
      {"32-DRIFT-AND-CORRECTION-018",
       "maths/32-drift-and-correction/stability-drift-and-correction.md",
       "",
       "",
       "TLC-UR-DRIFT-",
       "010 013 014",
       "Domain 04 invariants are not replaced; Fidelity 35 is analysis companion only.",
       "invent_invariant_core replace_invariants_04 promote_32_to_35_dependency "
       "promote_35_to_32_dependency invent_core_projection invent_doctrinal_distance "
       "invent_threshold resurrect_invalid_mnemonic_metric",
       "DriftScopeViolation",
       {{4}, {}, {}, {}, {}, {35}, {}}},
      {"35-FIDELITY-TO-INVARIANT-CORE-018",
       "maths/35-fidelity-to-invariant-core/fidelity-to-the-invariant-core.md",
       "",
       "",
       "TLC-UR-FIDELITY-",
       "010",
       "Fidelity-only scope; domain 35 does not redefine invariants of 04; 32 is an unpublished "
       "companion.",
       "redefine_invariant_core promote_35_to_32_dependency_without_evidence publish_drift_32 "
       "reintroduce_secondary_transmission_lifecycle "
       "invent_initiation_or_empowerment_orchestration",
       "FidelityScopeViolation",
       {{4}, {}, {}, {}, {}, {32}, {32}}},
  };
  return values;
}
inline std::vector<std::string> tokens(std::string_view input, std::string_view prefix = {}) {
  std::istringstream stream{std::string(input)};
  std::vector<std::string> result;
  for (std::string token; stream >> token;)
    result.push_back(std::string(prefix) + token);
  return result;
}
inline shared::ReferenceCollection references(const std::vector<std::string>& ids) {
  shared::ReferenceCollection result;
  result.kind = shared::CollectionKind::ordered_set;
  result.minimum = ids.size();
  result.maximum = ids.size();
  result.membership = "exact";
  result.ordering = "preserved";
  result.duplicates = "forbidden";
  for (const auto& id : ids)
    result.members.emplace_back(id);
  return result;
}
inline shared::ScientificReference source_ref(std::string path,
                                              std::optional<shared::LineRange> lines = {}) {
  return {std::move(path), {}, {}, {}, std::string(generated::specs_commit), lines};
}
inline core::Error refusal(const BoundaryDeclaration& declaration, std::string code = {}) {
  if (code.empty())
    code = declaration.refusal_code.empty() ? "STRUCTURAL_ONLY" : declaration.refusal_code;
  return {core::ErrorCode::unavailable_capability,
          "Request exceeds preserved scientific boundary",
          declaration.envelope.feature_id.str(),
          std::string(generated::specs_commit),
          {},
          std::move(code)};
}
} // namespace detail

// These features are all structural. Nothing in this interface invokes a provider.
[[nodiscard]] inline core::Result<BoundaryDeclaration> inspect(const core::FeatureId& feature) {
  const auto& entries = detail::specs();
  const auto found = std::find_if(entries.begin(), entries.end(), [&](const auto& spec) {
    return feature.str() == "TLC-FC-" + std::string(spec.suffix);
  });
  if (found == entries.end())
    return core::invalid("Not a DEV 4 scientific boundary feature");
  const auto& spec = *found;
  auto source = detail::source_ref(
      std::string(spec.source),
      spec.first ? std::optional{shared::LineRange{spec.first, spec.last}} : std::nullopt);
  shared::Traceability provenance;
  provenance.categories[0].push_back(source);
  if (spec.suffix.starts_with("17-"))
    provenance.categories[0].push_back(detail::source_ref(
        "registry/domain-finalization/cascade-transmission/module-specification.yaml"));
  provenance.categories[1].push_back(
      detail::source_ref("registry/math-contracts/" + feature.str() + "/contract.yaml"));
  provenance.categories[6].push_back(
      detail::source_ref("handoff/features/" + feature.str() + "/acceptance.json"));
  std::map<std::string, shared::ReferenceCollection> refs;
  refs.emplace("objects", detail::references(detail::tokens(spec.objects)));
  refs.emplace("relations", detail::references(detail::tokens(spec.relations)));
  refs.emplace("unresolved_ids",
               detail::references(detail::tokens(spec.unresolved, spec.unresolved_prefix)));
  std::vector<std::string> shared_ids;
  for (const auto id : shared::contract_ids)
    shared_ids.emplace_back(id);
  refs.emplace("shared_contracts", detail::references(shared_ids));
  shared::DescriptorEnvelope envelope{feature,
                                      "scientific_boundary",
                                      std::move(refs),
                                      {},
                                      {},
                                      std::move(provenance),
                                      {},
                                      {},
                                      core::ExecutionStatus::structural_only};
  const auto metadata =
      std::find_if(generated::features.begin(), generated::features.end(),
                   [&](const auto& row) { return row.feature_id == feature.str(); });
  if (metadata == generated::features.end() || metadata->execution_status != "structural_only")
    return core::invalid("Boundary not structural in locked catalogue");
  const auto scientific_status = core::parse_scientific_status(metadata->scientific_status);
  const auto package_status = core::parse_package_status(metadata->package_status);
  if (!scientific_status || !package_status)
    return core::invalid("Invalid locked boundary status");
  envelope.scientific_status = *scientific_status.value_if();
  envelope.package_status = *package_status.value_if();
  if (auto error = envelope.validate())
    return *error;
  std::vector<shared::OpaqueValue> claims;
  claims.push_back(
      {"preserved_boundary_statement",
       std::string(spec.statement),
       detail::source_ref("registry/math-contracts/" + feature.str() + "/contract.yaml"),
       {}});
  if (spec.suffix == "17-CASCADE-TRANSMISSION-039")
    claims.push_back(
        {"source_claim",
         R"CLAIM(- **Conservation de l’essentiel dynamique.** Si le noyau est non vide et de mesure supérieure à $\mu_{\min}$, si la régulation est opérationnelle et complète, si le conseil est représentatif, compétent et légitime, et si les valeurs sont cohérentes et préservées, alors le noyau demeure de mesure supérieure à $\mu_{\min}$ et les valeurs restent au-dessus de $\theta_{\mathcal V}$.)CLAIM",
         source,
         {}});
  if (spec.suffix == "17-CASCADE-TRANSMISSION-040")
    claims.push_back(
        {"source_claim",
         R"CLAIM(- L’esquisse de preuve de conservation invoque une norme entre ensembles dépendant du temps et une dérivée négative sans définir cette norme ni établir les hypothèses nécessaires.)CLAIM",
         source,
         {}});
  if (spec.suffix == "17-CASCADE-TRANSMISSION-041" || spec.suffix == "17-CASCADE-TRANSMISSION-042")
    claims.push_back(
        {"source_claim",
         R"CLAIM(- **Équilibre fidélité–adaptation–création.** Il existe un optimum $(\alpha^*,\delta^*,\gamma^*)$ maximisant
  \[
  \mathcal J=\mathcal F_{\text{fid}}(\alpha)
  +\lambda\mathcal A_{\text{adapt}}(\delta)
  +\mu\mathcal C_{\text{crea}}(\gamma)
  -\nu\mathcal R_{\text{comp}}(\alpha,\delta,\gamma),
  \]
  sous concavité des coûts et compacité de l’ensemble admissible.)CLAIM",
         source,
         {}});
  if (spec.suffix == "17-CASCADE-TRANSMISSION-043" || spec.suffix == "17-CASCADE-TRANSMISSION-044")
    claims.push_back({"source_claim",
                      R"CLAIM(- **Résilience adaptative.** Pour $\|\mathcal P\|<\epsilon$,
  \[
  \tau_{\text{rec}}<\frac1{\lambda_2(\mathcal L)}
  \left(1+\frac{\|\nabla\mathcal V\|}{\|\mathcal V\|}
  +\frac{\|\nabla\mathcal E\|}{\|\mathcal E\|}\right).
  \])CLAIM",
                      source,
                      {}});
  auto feature_unresolved = spec.dependencies.unresolved;
  if (spec.suffix.starts_with("17-") && !spec.suffix.ends_with("039"))
    feature_unresolved.clear();
  return BoundaryDeclaration{std::move(envelope),       spec.dependencies,
                             std::move(claims),         detail::tokens(spec.forbidden),
                             std::string(spec.refusal), std::move(feature_unresolved)};
}

[[nodiscard]] inline core::Result<BoundaryDeclaration>
request_execution(const core::FeatureId& feature) {
  auto result = inspect(feature);
  if (!result)
    return *result.error_if();
  return detail::refusal(*result.value_if());
}

// A proposed boundary can be inspected only by comparison with the locked description.
// A matching description is not authorization to execute or publish a feature.
[[nodiscard]] inline core::Result<BoundaryDeclaration>
check_boundary(const core::FeatureId& feature, const DependencyBoundary& proposed,
               const std::vector<std::string>& actions = {}) {
  auto result = inspect(feature);
  if (!result)
    return *result.error_if();
  const auto& expected = *result.value_if();
  if (expected.dependencies != proposed || !actions.empty()) {
    if (feature.str() == "TLC-FC-21-FAIRNESS-018" &&
        std::any_of(actions.begin(), actions.end(), [](const auto& action) {
          return action == "repair_lagrangian_sign" || action == "choose_entropy_sign" ||
                 action == "regularize_zero_denominator" || action == "clamp_procedural_robustness";
        }))
      return detail::refusal(expected, "FairnessAmbiguityUnresolved");
    return detail::refusal(expected);
  }
  return result;
}

} // namespace tllib::domains::scientific_boundaries
