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
  assert(value.envelope.references.at("shared_contracts").members.size() == 8);
  assert(value.dependencies.runtime.empty());
  assert(!value.claims.empty() && !value.claims[0].validate());
  for (const auto& claim : value.claims)
    assert(!claim.validate());
  assert(!request_execution(*id.value_if()));
  assert(check_boundary(*id.value_if(), value.dependencies));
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
    assert(value.dependencies.unresolved == std::vector<int>{4});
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
  } else if (input.starts_with("21-")) {
    assert(count == 14 && value.dependencies.confirmed.empty());
    assert(value.dependencies.downstream == std::vector<int>{20});
    assert((value.dependencies.unpublished == std::vector<int>{20, 32, 35}));
    assert(check_boundary(*id.value_if(), value.dependencies, {"invent_optimizer"})
               .error_if()
               ->stable_code == "FairnessScientificProviderRequired");
    assert(check_boundary(*id.value_if(), value.dependencies, {"choose_entropy_sign"})
               .error_if()
               ->stable_code == "FairnessAmbiguityUnresolved");
  } else if (input.starts_with("29-")) {
    assert(value.dependencies.confirmed == std::vector<int>{4});
    assert((value.dependencies.downstream == std::vector<int>{30, 31}));
  } else if (input.starts_with("30-")) {
    assert((value.dependencies.confirmed == std::vector<int>{4, 24, 29}));
  } else if (input.starts_with("31-")) {
    assert(count == 2);
    assert((value.dependencies.confirmed == std::vector<int>{4, 29}));
    assert(value.dependencies.unresolved == std::vector<int>{24});
    assert(value.dependencies.nonproven == std::vector<int>{30});
    assert(check_boundary(*id.value_if(), wrong).error_if()->stable_code ==
           "Domain31DependencyBoundaryViolation");
  } else if (input.starts_with("32-")) {
    assert(count == 3 && value.dependencies.confirmed == std::vector<int>{4});
    assert(value.dependencies.companions == std::vector<int>{35});
    assert(check_boundary(*id.value_if(), value.dependencies, {"resurrect_invalid_mnemonic_metric"})
               .error_if()
               ->stable_code == "DriftScopeViolation");
  } else if (input.starts_with("35-")) {
    assert(count == 1 && value.dependencies.confirmed == std::vector<int>{4});
    assert(value.dependencies.companions == std::vector<int>{32});
    assert(check_boundary(*id.value_if(), value.dependencies,
                          {"reintroduce_secondary_transmission_lifecycle"})
               .error_if()
               ->stable_code == "FidelityScopeViolation");
  } else
    assert(false);
}
