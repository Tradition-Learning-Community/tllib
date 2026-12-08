#include "acceptance_evidence.hpp"
#include <cassert>
#include <string>
#include <tllib/domains/scientific_boundaries/boundaries.hpp>
using namespace tllib::domains::scientific_boundaries;
int main(int argc, char** argv) {
  assert(argc == 2);
  const std::string input = argv[1];
  const auto id = tllib::core::FeatureId::parse("TLC-FC-" + input);
  assert(id);
  const auto result = inspect(*id.value_if());
  assert(result);
  const auto& value = *result.value_if();
  assert(!value.envelope.validate());
  assert(value.envelope.feature_id == *id.value_if());
  assert(value.envelope.execution_status == tllib::core::ExecutionStatus::structural_only);
  const std::vector<std::string> shared_ids{
      "TLC-HC-FEATURE-ID",      "TLC-HC-SCIENTIFIC-REFERENCE", "TLC-HC-REFERENCE-COLLECTION",
      "TLC-HC-UNRESOLVED-ITEM", "TLC-HC-OPAQUE-VALUE",         "TLC-HC-STRUCTURED-ERROR",
      "TLC-HC-TRACEABILITY",    "TLC-HC-DESCRIPTOR-ENVELOPE"};
  const auto& contracts = value.envelope.references.at("shared_contracts").members;
  assert(contracts.size() == shared_ids.size());
  for (const auto& member : shared_ids)
    assert(std::find(contracts.begin(), contracts.end(),
                     std::variant<std::string, tllib::shared::ScientificReference>{member}) !=
           contracts.end());
  const auto repeated = inspect(*id.value_if());
  assert(repeated && repeated.value_if()->envelope.canonical() == value.envelope.canonical());
  assert(repeated.value_if()->dependencies == value.dependencies);
  assert(repeated.value_if()->feature_scientific_unresolved == value.feature_scientific_unresolved);
  assert(repeated.value_if()->forbidden == value.forbidden);
  assert(repeated.value_if()->claims.size() == value.claims.size());
  for (std::size_t i = 0; i < value.claims.size(); ++i)
    assert(repeated.value_if()->claims[i].canonical() == value.claims[i].canonical());
  assert(value.dependencies.runtime.empty());
  assert(!value.claims.empty() && !value.claims[0].validate());
  for (const auto& claim : value.claims)
    assert(!claim.validate());
  const auto refused = request_execution(*id.value_if());
  assert(!refused && !refused.value_if() && refused.error_if()->feature_id == id.value_if()->str());
  assert(refused.error_if()->provenance == tllib::generated::specs_commit);
  assert(check_boundary(*id.value_if(), value.dependencies));
  for (const auto& action : value.forbidden) {
    const auto rejected = check_boundary(*id.value_if(), value.dependencies, {action});
    assert(!rejected && !rejected.value_if());
    assert(rejected.error_if()->feature_id == id.value_if()->str());
    assert(rejected.error_if()->provenance == tllib::generated::specs_commit);
  }
  auto wrong = value.dependencies;
  wrong.runtime.push_back(99);
  assert(!check_boundary(*id.value_if(), wrong));
  assert(!check_boundary(*id.value_if(), value.dependencies, {"invent_science"}));
  const auto count = value.envelope.references.at("unresolved_ids").members.size();
  if (input.starts_with("17-")) {
    assert(value.dependencies.confirmed.empty());
    assert(!value.envelope.references.at("objects").members.empty());
    assert(!value.envelope.references.at("relations").members.empty());
    if (!input.ends_with("064"))
      assert(value.claims.size() == 2);
    if (!input.ends_with("064")) {
      const auto& claim = value.claims.at(1);
      assert(claim.semantic_type_id == "source_claim");
      assert(claim.source_reference.source_path ==
             "maths/17-cascade-transmission/cascade-transmission-system.md");
      assert(claim.source_reference.source_commit == tllib::generated::specs_commit);
      if (input.ends_with("039")) {
        assert((claim.source_reference.line_range == tllib::shared::LineRange{219, 219}));
        assert(
            claim.payload ==
            R"ORACLE(- **Conservation de l’essentiel dynamique.** Si le noyau est non vide et de mesure supérieure à $\mu_{\min}$, si la régulation est opérationnelle et complète, si le conseil est représentatif, compétent et légitime, et si les valeurs sont cohérentes et préservées, alors le noyau demeure de mesure supérieure à $\mu_{\min}$ et les valeurs restent au-dessus de $\theta_{\mathcal V}$.)ORACLE");
      }
      if (input.ends_with("040")) {
        assert((claim.source_reference.line_range == tllib::shared::LineRange{297, 297}));
        assert(
            claim.payload ==
            R"ORACLE(- L’esquisse de preuve de conservation invoque une norme entre ensembles dépendant du temps et une dérivée négative sans définir cette norme ni établir les hypothèses nécessaires.)ORACLE");
      }
      if (input.ends_with("041") || input.ends_with("042")) {
        assert((claim.source_reference.line_range == tllib::shared::LineRange{220, 227}));
        assert(
            claim.payload ==
            R"ORACLE(- **Équilibre fidélité–adaptation–création.** Il existe un optimum $(\alpha^*,\delta^*,\gamma^*)$ maximisant
  \[
  \mathcal J=\mathcal F_{\text{fid}}(\alpha)
  +\lambda\mathcal A_{\text{adapt}}(\delta)
  +\mu\mathcal C_{\text{crea}}(\gamma)
  -\nu\mathcal R_{\text{comp}}(\alpha,\delta,\gamma),
  \]
  sous concavité des coûts et compacité de l’ensemble admissible.)ORACLE");
      }
      if (input.ends_with("043") || input.ends_with("044")) {
        assert((claim.source_reference.line_range == tllib::shared::LineRange{228, 233}));
        assert(claim.payload ==
               R"ORACLE(- **Résilience adaptative.** Pour $\|\mathcal P\|<\epsilon$,
  \[
  \tau_{\text{rec}}<\frac1{\lambda_2(\mathcal L)}
  \left(1+\frac{\|\nabla\mathcal V\|}{\|\mathcal V\|}
  +\frac{\|\nabla\mathcal E\|}{\|\mathcal E\|}\right).
  \])ORACLE");
      }
    }
    assert(value.dependencies.unresolved == std::vector<int>{4});
    if (input.ends_with("039"))
      assert(value.feature_scientific_unresolved == std::vector<int>{4});
    else
      assert(value.feature_scientific_unresolved.empty());
    assert((value.dependencies.nonproven == std::vector<int>{9, 19, 22, 24, 29, 34}));
    if (input.ends_with("039") || input.ends_with("040") || input.ends_with("064"))
      assert(count == 9);
    if (input.ends_with("041"))
      assert(count == 10);
    if (input.ends_with("042"))
      assert(count == 18);
    if (input.ends_with("043"))
      assert(count == 11);
    if (input.ends_with("044"))
      assert(count == 14);
    assert(request_execution(*id.value_if()).error_if()->stable_code == value.refusal_code);
    for (int domain : {9, 19, 22, 24, 29, 34}) {
      auto promoted = value.dependencies;
      promoted.confirmed.push_back(domain);
      const auto rejected = check_boundary(*id.value_if(), promoted);
      assert(!rejected && !rejected.value_if());
      assert(rejected.error_if()->stable_code == value.refusal_code);
    }
    auto resolved = value.dependencies;
    resolved.unresolved.clear();
    resolved.confirmed.push_back(4);
    assert(!check_boundary(*id.value_if(), resolved));
  } else if (input.starts_with("21-")) {
    assert(count == 14 && value.dependencies.confirmed.empty());
    assert(value.dependencies.unresolved.empty());
    const auto& unresolved = value.envelope.references.at("unresolved_ids").members;
    for (int i = 1; i <= 14; ++i) {
      const auto suffix = (i < 10 ? "00" : "0") + std::to_string(i);
      assert(std::get<std::string>(unresolved.at(i - 1)) == "TLC-UR-FAIRNESS-" + suffix);
    }
    assert(value.dependencies.downstream == std::vector<int>{20});
    assert((value.dependencies.unpublished == std::vector<int>{20, 32, 35}));
    auto reverse = value.dependencies;
    reverse.confirmed.push_back(20);
    assert(!check_boundary(*id.value_if(), reverse));
    auto publish = value.dependencies;
    publish.unpublished.pop_back();
    assert(!check_boundary(*id.value_if(), publish));
    assert(check_boundary(*id.value_if(), value.dependencies, {"invent_optimizer"})
               .error_if()
               ->stable_code == "FairnessScientificProviderRequired");
    assert(check_boundary(*id.value_if(), value.dependencies, {"choose_entropy_sign"})
               .error_if()
               ->stable_code == "FairnessAmbiguityUnresolved");
  } else if (input.starts_with("29-")) {
    assert(value.dependencies.confirmed == std::vector<int>{4});
    assert((value.dependencies.downstream == std::vector<int>{30, 31}));
    const auto expansion = tllib::core::FeatureId::parse("TLC-FC-30-EXPANSION-029");
    const auto institution = tllib::core::FeatureId::parse("TLC-FC-31-INSTITUTIONALIZATION-037");
    assert(expansion && institution);
    const auto exp = inspect(*expansion.value_if());
    const auto ins = inspect(*institution.value_if());
    assert(exp && ins);
    assert((exp.value_if()->dependencies.confirmed == std::vector<int>{4, 24, 29}));
    assert((ins.value_if()->dependencies.confirmed == std::vector<int>{4, 29}));
    assert(ins.value_if()->dependencies.unresolved == std::vector<int>{24});
    for (int domain : {28, 30, 31}) {
      auto invalid = value.dependencies;
      invalid.confirmed.push_back(domain);
      assert(!check_boundary(*id.value_if(), invalid));
    }
  } else if (input.starts_with("30-")) {
    assert((value.dependencies.confirmed == std::vector<int>{4, 24, 29}));
    auto invented = value.dependencies;
    invented.confirmed.push_back(31);
    assert(!check_boundary(*id.value_if(), invented));
    assert(!check_boundary(*id.value_if(), value.dependencies, {"invent_science"}));
  } else if (input.starts_with("31-")) {
    assert(count == 2);
    assert((value.dependencies.confirmed == std::vector<int>{4, 29}));
    assert(value.dependencies.unresolved == std::vector<int>{24});
    assert(value.dependencies.nonproven == std::vector<int>{30});
    for (int domain : {24, 30}) {
      auto promoted = value.dependencies;
      promoted.confirmed.push_back(domain);
      const auto failure = check_boundary(*id.value_if(), promoted);
      assert(!failure && failure.error_if()->stable_code == "Domain31DependencyBoundaryViolation");
    }
    assert(check_boundary(*id.value_if(), wrong).error_if()->stable_code ==
           "Domain31DependencyBoundaryViolation");
  } else if (input.starts_with("32-")) {
    assert(count == 3 && value.dependencies.confirmed == std::vector<int>{4});
    assert(value.dependencies.companions == std::vector<int>{35});
    auto promoted = value.dependencies;
    promoted.confirmed.push_back(35);
    const auto failure = check_boundary(*id.value_if(), promoted);
    assert(!failure && failure.error_if()->stable_code == "DriftScopeViolation");
    assert(check_boundary(*id.value_if(), value.dependencies, {"resurrect_invalid_mnemonic_metric"})
               .error_if()
               ->stable_code == "DriftScopeViolation");
  } else if (input.starts_with("35-")) {
    assert(count == 1 && value.dependencies.confirmed == std::vector<int>{4});
    assert(value.dependencies.companions == std::vector<int>{32});
    assert(value.dependencies.unresolved.empty());
    auto promoted = value.dependencies;
    promoted.confirmed.push_back(32);
    const auto failure = check_boundary(*id.value_if(), promoted);
    assert(!failure && failure.error_if()->stable_code == "FidelityScopeViolation");
    assert(check_boundary(*id.value_if(), value.dependencies,
                          {"reintroduce_secondary_transmission_lifecycle"})
               .error_if()
               ->stable_code == "FidelityScopeViolation");
  } else
    assert(false);

  // Locked acceptance expectations are independent of the implementation's
  // advertised list of forbidden actions.
  const auto reject_action = [&](std::string action, std::string_view code = {}) {
    const auto rejected = check_boundary(*id.value_if(), value.dependencies, {action});
    assert(!rejected && !rejected.value_if());
    if (!code.empty())
      assert(rejected.error_if()->stable_code == code);
  };
  const auto test = "DEV4-boundary-" + input;
  const auto mark = [&](std::string_view acceptance) {
    tllib::test::emit_acceptance(acceptance, test);
  };
  if (input == "17-CASCADE-TRANSMISSION-039") {
    reject_action("execute_proof");
    mark("CAS017039-A01");
    mark("CAS017039-A02");
  } else if (input == "17-CASCADE-TRANSMISSION-040") {
    reject_action("select_norm");
    reject_action("complete_proof");
    mark("CAS017040-A01");
    mark("CAS017040-A02");
  } else if (input == "17-CASCADE-TRANSMISSION-041") {
    reject_action("execute_optimizer");
    reject_action("infer_uniqueness");
    reject_action("infer_kkt");
    reject_action("infer_hessian");
    reject_action("invent_search_space");
    mark("CAS017041-A01");
    mark("CAS017041-A02");
  } else if (input == "17-CASCADE-TRANSMISSION-042") {
    assert(value.claims[0].payload ==
           "No optimization procedure or admissible set construction is defined.");
    reject_action("invent_optimizer");
    reject_action("invent_tie_breaking");
    reject_action("invent_tolerance");
    reject_action("invent_gradient");
    reject_action("invent_kkt");
    reject_action("invent_convergence");
    mark("CAS017042-A01");
    mark("CAS017042-A02");
  } else if (input == "17-CASCADE-TRANSMISSION-043") {
    reject_action("identify_spectral_and_legitimacy_L");
    reject_action("identify_preservation_and_perturbation_P");
    mark("CAS017043-A01");
    mark("CAS017043-A02");
  } else if (input == "17-CASCADE-TRANSMISSION-044") {
    assert(value.claims[0].payload ==
           "L, norms, gradients and zero denominators remain undefined.");
    reject_action("select_laplacian");
    reject_action("select_norm");
    reject_action("insert_epsilon");
    reject_action("invent_infinity_convention");
    reject_action("invent_denominator_fallback");
    mark("CAS017044-A01");
    mark("CAS017044-A02");
  } else if (input == "17-CASCADE-TRANSMISSION-064") {
    reject_action("invent_dependency");
    reject_action("invent_shared_contract");
    mark("CAS017064-A01");
    mark("CAS017064-A02");
  } else if (input == "21-FAIRNESS-018") {
    for (const auto action :
         {"invent_optimizer", "invent_expectation_estimator", "invent_correlation_estimator",
          "invent_KL_estimator", "invent_argmax_search", "invent_weight_normalization",
          "invent_gradient", "invent_derivative", "invent_integrator",
          "silently_calibrate_threshold"})
      reject_action(action, "FairnessScientificProviderRequired");
    mark("FAIR-018-A01");
    mark("FAIR-018-A02");
  } else if (input == "29-GENERATIONAL-PROPAGATION-028") {
    reject_action("bind_dJdx_to_domain_28");
    reject_action("redefine_G_t_in_consumer");
    mark("GP028-A01");
  } else if (input == "30-EXPANSION-029") {
    reject_action("invent_runtime_edge");
    reject_action("redefine_external_concept");
    reject_action("invent_shared_contract");
    mark("EXP030029-A01");
    mark("EXP030029-A02");
  } else if (input == "31-INSTITUTIONALIZATION-037") {
    for (const auto action : {"promote_31_to_24", "add_31_to_30", "invent_runtime_edge",
                              "redefine_external_concept", "invent_shared_contract"})
      reject_action(action, "Domain31DependencyBoundaryViolation");
    mark("INS031037-A01");
    mark("INS031037-A02");
  } else if (input == "32-DRIFT-AND-CORRECTION-018") {
    reject_action("replace_invariants_04", "DriftScopeViolation");
    reject_action("promote_32_to_35_dependency", "DriftScopeViolation");
    reject_action("resurrect_invalid_mnemonic_metric", "DriftScopeViolation");
    mark("DRI018-A01");
    mark("DRI018-A02");
    mark("DRI018-A03");
  } else if (input == "35-FIDELITY-TO-INVARIANT-CORE-018") {
    assert(value.dependencies.unresolved.empty());
    assert(value.dependencies.nonproven.empty());
    assert(value.dependencies.unpublished == std::vector<int>{32});
    reject_action("redefine_invariant_core", "FidelityScopeViolation");
    reject_action("publish_drift_32", "FidelityScopeViolation");
    reject_action("reintroduce_secondary_transmission_lifecycle", "FidelityScopeViolation");
    mark("FID018-A01");
    mark("FID018-A02");
    mark("FID018-A03");
  }
}
