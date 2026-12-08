#include "acceptance_evidence.hpp"
#include "detail/numeric/composition.hpp"
#include "detail/numeric/information.hpp"
#include "detail/numeric/reduction.hpp"
#include "detail/numeric/vector.hpp"
#include "domains/m01_local_numeric.hpp"
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string_view>
#include <tllib/domains/contextual_examination.hpp>
#include <tllib/domains/drift_and_correction/continuity.hpp>
#include <type_traits>
namespace m = tllib::detail::m01;
namespace n = tllib::detail::numeric;
using tllib::core::Error;
using tllib::core::ErrorCode;
using tllib::core::Result;
namespace {
void check(bool ok, std::string_view label) {
  if (!ok) {
    std::cerr << label << '\n';
    std::exit(1);
  }
}
template <class T> void fail(const Result<T>& r, std::string_view code) {
  check(!r && !r.value_if() && r.error_if() && r.error_if()->stable_code &&
            *r.error_if()->stable_code == code,
        code);
}
void scalar(const Result<double>& r, double expected) {
  check(r && *r.value_if() == expected, "scalar");
}
void guard(const Result<bool>& r) {
  check(r && *r.value_if(), "guard");
}
const Error fixture{ErrorCode::invalid_argument, "fixture", {}, {}, {}, "FIXTURE"};
} // namespace
int main(int argc, char** argv) {
  const std::string_view group = argc == 2 ? argv[1] : "all";
  const auto nan = std::numeric_limits<double>::quiet_NaN();
  if (group == "composition" || group == "all") {
    auto f = [](double x) -> Result<double> { return x + 2; };
    auto g = [](double x) -> Result<double> { return x * 3; };
    scalar(n::compose_validated<double>(1., f, g), 9);
    scalar(n::compose_validated<double>(1., g, f), 5);
    int calls = 0;
    auto rejected = [](double) -> Result<double> { return fixture; };
    auto counted = [&](double x) -> Result<double> {
      ++calls;
      return x;
    };
    fail(n::compose_validated<double>(1., rejected, counted), "FIXTURE");
    check(calls == 0, "second callable not invoked");
    auto incompatible = []() -> Result<bool> { return false; };
    auto compatible = []() -> Result<bool> { return true; };
    auto unavailable = []() -> Result<bool> { return fixture; };
    fail(n::compose_checked<double>(1., incompatible, counted, counted, fixture), "FIXTURE");
    fail(n::compose_checked<double>(1., unavailable, counted, counted, fixture), "FIXTURE");
    check(calls == 0, "compatibility and effects rejected before either call");
    scalar(n::compose_checked<double>(1., compatible, f, g, fixture), 9);

    const tllib::core::RepresentationSignature signature{
        {"S", "basis", "domain", "unit", "convention"}, {}, "float64"};
    const tllib::core::OperationContract f_contract{"f",
                                                    {{"input", signature}},
                                                    {},
                                                    {{"output", signature}},
                                                    tllib::core::OperationEffect::pure};
    auto g_contract = f_contract;
    g_contract.identity = "g";
    const auto compose = [&](const auto& left, const auto& right, auto&& f_fn, auto&& g_fn) {
      return n::compose_qualified<double, double>(1.0, left, left, right, right, {}, f_fn, g_fn);
    };
    scalar(compose(f_contract, g_contract, f, g), 9);
    scalar(compose(g_contract, f_contract, g, f), 5);
    auto wrong = g_contract;
    wrong.inputs[0].representation.space.basis = "different";
    check(!compose(f_contract, wrong, counted, counted) && calls == 0, "basis mismatch");
    wrong = g_contract;
    wrong.inputs[0].representation.shape = {1};
    check(!compose(f_contract, wrong, counted, counted) && calls == 0, "shape mismatch");
    wrong = g_contract;
    wrong.effect = tllib::core::OperationEffect::writes;
    check(!compose(f_contract, wrong, counted, counted) && calls == 0, "effect mismatch");
    wrong = g_contract;
    wrong.inputs[0].representation.space.domain = "other";
    check(!compose(f_contract, wrong, counted, counted) && calls == 0, "domain mismatch");
    wrong = g_contract;
    wrong.identity = "different";
    check(!n::compose_qualified<double, double>(1.0, f_contract, f_contract, g_contract, wrong, {},
                                                counted, counted) &&
              calls == 0,
          "actual operation mismatch");
    if (group == "composition") {
      tllib::test::emit_acceptance("AF12-T11", "m01_composition");
      tllib::test::emit_acceptance("AF12-T12", "m01_composition");
      tllib::test::emit_acceptance("AF14-T09", "m01_composition");
    }
  }
  if (group == "cohort" || group == "all") {
    std::array<double, 12> a{}, b{}, z{};
    a[0] = 3;
    a[1] = 4;
    b[0] = 4;
    b[1] = 3;
    auto r = tllib::domains::cohort::cohort_metrics(a, b);
    check(r && std::abs(r.value_if()->euclidean_distance - std::sqrt(2.)) < 1e-15,
          "COHORT-002 distance");
    check(std::abs(r.value_if()->cosine_similarity - 24. / 25.) < 1e-15, "COHORT-002 cosine");
    auto reverse = m::cohort_metrics(b, a);
    check(reverse && reverse.value_if()->euclidean_distance == r.value_if()->euclidean_distance,
          "symmetry");
    auto same = m::cohort_metrics(a, a);
    check(same && same.value_if()->euclidean_distance == 0 &&
              std::abs(same.value_if()->cosine_similarity - 1) < 1e-15,
          "identical");
    fail(m::cohort_metrics(a, z), "ZeroCosineNorm");
    fail(m::cohort_metrics(std::span(a).first(11), b), "InvalidTraitCoordinateCount");
    a[0] = 1e-300;
    a[1] = 0;
    auto tiny = m::cohort_metrics(a, a);
    check(tiny && tiny.value_if()->cosine_similarity == 1, "tiny nonzero norm");
    a[0] = 1e300;
    auto large = m::cohort_metrics(a, a);
    check(large && large.value_if()->cosine_similarity == 1, "large norm");
    a[0] = nan;
    check(!m::cohort_metrics(a, b), "nonfinite");
    const std::array x{3., 4.};
    scalar(n::norm(x, fixture, fixture), 5);
    scalar(n::dot(x, x, fixture, fixture, fixture), 25);
    fail(n::euclidean(x, std::span(x).first(1), fixture, fixture, fixture), "FIXTURE");
    scalar(n::minimum_nonempty(x, fixture, fixture), 3);

    // COHORT-002 remains usable independently of the unresolved geometry of 004.
    namespace ex = tllib::examination;
    namespace core = tllib::core;
    const auto fid = core::FeatureId::parse("TLC-FC-16-COHORT-004");
    const auto snapshot = core::Fingerprint::parse(tllib::generated::specs_commit);
    check(fid && snapshot, "locked feature identity");
    const tllib::shared::ScientificReference ref{"fixture/profile", "geometry", {}, {}, {}, {}};
    const ex::Scope scope{*fid.value_if(),
                          *snapshot.value_if(),
                          {1, 0, 0},
                          ref,
                          ref,
                          ref,
                          ref,
                          "profile-comparison",
                          {}};
    ex::Request request{scope,
                        core::ExecutionStatus::structural_only,
                        ex::Mode::inspect,
                        {"opaque", "unresolved geometry", ref, {}}};
    const auto inspection = ex::inspect(request);
    check(inspection && inspection.value_if()->conclusion == ex::Conclusion::not_examined &&
              !inspection.value_if()->evidence,
          "typological distance inspection only");
    request.mode = ex::Mode::evaluate;
    int calls = 0;
    const auto rejected = ex::examine_local_predicate(request, scope, ref, [&]() -> Result<bool> {
      ++calls;
      return true;
    });
    fail(rejected, "EXAMINATION_EXECUTION_FORBIDDEN");
    request.execution_status = core::ExecutionStatus::executable;
    fail(ex::examine_local_predicate(request, scope, ref,
                                     [&]() -> Result<bool> {
                                       ++calls;
                                       return true;
                                     }),
         "EXAMINATION_INCOMPATIBLE_SCOPE");
    check(calls == 0, "no inferred geometry evaluation");
    if (group == "cohort") {
      tllib::test::emit_acceptance("AF12-T22", "m01_cohort");
      tllib::test::emit_acceptance("AF13-T19", "m01_cohort");
    }
  }
  if (group == "information" || group == "all") {
    const std::array p{0.25, 0.75}, q{0.5, 0.5}, z{0., 1.};
    const auto a = n::kl_natural_positive(p, q, fixture, fixture, fixture, fixture);
    const auto b = n::kl_natural_positive(q, p, fixture, fixture, fixture, fixture);
    const double expected = 0.25 * std::log(0.5) + 0.75 * std::log(1.5);
    check(a && std::abs(*a.value_if() - expected) < 1e-15, "positive KL terms");
    check(b && *b.value_if() != *a.value_if(), "direction preserved");
    fail(n::kl_natural_positive(p, z, fixture, fixture, fixture, fixture), "FIXTURE");
    fail(n::kl_natural_positive(p, std::span(q).first(1), fixture, fixture, fixture, fixture),
         "FIXTURE");
    fail(n::kl_natural_positive({}, {}, fixture, fixture, fixture, fixture), "FIXTURE");
    const Error domain{ErrorCode::invalid_domain, "fixture positive support", {}, {}, {},
                       "FIXTURE_KL_DOMAIN"};
    fail(n::kl_natural_positive(p, z, fixture, fixture, domain, fixture), "FIXTURE_KL_DOMAIN");
    fail(n::kl_natural_positive(z, p, fixture, fixture, domain, fixture), "FIXTURE_KL_DOMAIN");
    fail(n::kl_natural_positive(z, z, fixture, fixture, domain, fixture), "FIXTURE_KL_DOMAIN");
    if (group == "information")
      tllib::test::emit_acceptance("AF12-T16", "m01_information");
  }
  if (group == "health" || group == "all") {
    m::HealthInputs x{1., 2., 3., 4., 5., 2., 3., 4., 5., 6.};
    scalar(tllib::domains::evaluation::system_health(x), 70);
    for (auto member : {&m::HealthInputs::cohesion, &m::HealthInputs::diversity,
                        &m::HealthInputs::resilience, &m::HealthInputs::adaptability,
                        &m::HealthInputs::synergy, &m::HealthInputs::cohesion_weight,
                        &m::HealthInputs::diversity_weight, &m::HealthInputs::resilience_weight,
                        &m::HealthInputs::adaptability_weight, &m::HealthInputs::synergy_weight}) {
      auto missing = x;
      missing.*member = std::nullopt;
      fail(tllib::domains::evaluation::system_health(missing), "HealthMetricOperandRequired");
    }
    scalar(tllib::domains::evaluation::system_health({1., 2., 3., 4., 5., 0., 0., 0., 0., 0.}), 0);
    scalar(tllib::domains::evaluation::system_health({1., 2., 3., 4., 5., -2., 3., 0., 0., 0.}), 4);
    scalar(tllib::domains::evaluation::system_health({1., 2., 3., 4., 5., 1., 0., 0., 0., 0.}), 1);
    scalar(tllib::domains::evaluation::system_health({1., 2., 3., 4., 5., 0., 2., 0., 0., 0.}), 4);
    scalar(tllib::domains::evaluation::system_health({1., 2., 3., 4., 5., 0., 0., 3., 0., 0.}), 9);
    scalar(tllib::domains::evaluation::system_health({1., 2., 3., 4., 5., 0., 0., 0., 4., 0.}), 16);
    scalar(tllib::domains::evaluation::system_health({1., 2., 3., 4., 5., 0., 0., 0., 0., 5.}), 25);
    // The unnormalized sum permits zero weights; no division by their sum.
    const std::array values{1., 2.}, weights{1., -1.};
    scalar(n::weighted_sum_nonempty(values, weights, fixture, fixture, fixture), -1);
    const Error empty{
        ErrorCode::invalid_argument, "fixture empty population", {}, {}, {}, "FIXTURE_EMPTY"};
    fail(n::weighted_sum_nonempty({}, {}, fixture, empty, fixture), "FIXTURE_EMPTY");
    if (group == "health") {
      tllib::test::emit_acceptance("AF12-T15", "m01_health");
      tllib::test::emit_acceptance("EVALUATION-016-AT-001", "m01_health");
      tllib::test::emit_acceptance("EVALUATION-016-AT-002", "m01_health");
      tllib::test::emit_acceptance("EVALUATION-016-AT-003", "m01_health");
    }
  }
  if (group == "resistance" || group == "all") {
    scalar(tllib::domains::expansion::resistance_total({1., 2., 3., 4.}), 10);
    fail(tllib::domains::expansion::resistance_total({1., 2., 3., std::nullopt}),
         "ResistanceOperandUnavailable");
    scalar(m::resistance({-1., 2., 3., 4.}), 8);
    scalar(m::resistance({7., 0., 0., 0.}), 7);
    scalar(m::resistance({0., 7., 0., 0.}), 7);
    scalar(m::resistance({0., 0., 7., 0.}), 7);
    scalar(m::resistance({0., 0., 0., 7.}), 7);
    fail(m::resistance({std::nullopt, 2., 3., 4.}), "ResistanceOperandUnavailable");
    fail(m::resistance({1., std::nullopt, 3., 4.}), "ResistanceOperandUnavailable");
    fail(m::resistance({1., 2., std::nullopt, 4.}), "ResistanceOperandUnavailable");
    fail(m::resistance({}), "ResistanceOperandUnavailable");
    check(!m::resistance({1., 2., nan, 4.}), "nonfinite resistance");
    const tllib::core::RepresentationSignature sig{
        {"resistance-space", "basis", "domain", "unit", "convention"}, {}, "float64"};
    const std::array compatible{sig, sig, sig, sig};
    const m::ResistanceInputs input{1., 2., 3., 4.};
    using tllib::domains::expansion::resistance_total_checked;
    scalar(resistance_total_checked(input, compatible), 10);
    for (std::size_t i = 0; i < compatible.size(); ++i) {
      auto incompatible = compatible;
      incompatible[i].space.unit = "different";
      fail(resistance_total_checked(input, incompatible), "ResistanceOperandUnavailable");
      incompatible = compatible;
      incompatible[i].space.space = "different";
      fail(resistance_total_checked(input, incompatible), "ResistanceOperandUnavailable");
      incompatible = compatible;
      incompatible[i].shape = {1};
      fail(resistance_total_checked(input, incompatible), "ResistanceOperandUnavailable");
      incompatible = compatible;
      incompatible[i].scalar_type = "int64";
      fail(resistance_total_checked(input, incompatible), "ResistanceOperandUnavailable");
    }
    auto unavailable = compatible;
    unavailable[3].space.convention.clear();
    fail(resistance_total_checked(input, unavailable), "ResistanceOperandUnavailable");
    fail(resistance_total_checked({}, compatible), "ResistanceOperandUnavailable");
    if (group == "resistance") {
      tllib::test::emit_acceptance("AF12-T14", "m01_resistance");
      tllib::test::emit_acceptance("EXP030014-A01", "m01_resistance");
      tllib::test::emit_acceptance("EXP030014-A02", "m01_resistance");
      tllib::test::emit_acceptance("EXP030014-A03", "m01_resistance");
      tllib::test::emit_acceptance("EXP030014-A04", "m01_resistance");
    }
  }
  if (group == "values" || group == "all") {
    const std::array a{0., -1.}, b{1., 0.5}, c{-1., 1.}, d{1., -1.};
    const std::array out{1.01}, bad{nan};
    const std::array<m::Values, 2> nominal{a, b}, bounds{c, d}, ragged{a, std::span(b).first(1)};
    const std::array<m::Values, 1> outside{out}, nonfinite{bad};
    guard(m::matrix_structure(2, nominal));
    guard(m::matrix_structure(2, bounds));
    guard(m::matrix_structure(2, nominal));
    fail(m::matrix_structure(3, nominal), "VALUES_DECLARED_ORDER_MISMATCH");
    fail(m::matrix_structure(2, ragged), "VALUES_NON_SQUARE_MATRIX");
    fail(m::matrix_structure(1, outside), "VALUES_ENTRY_OUTSIDE_CLOSED_INTERVAL");
    fail(m::matrix_structure(1, nonfinite), "VALUES_ENTRY_OUTSIDE_CLOSED_INTERVAL");
    fail(m::matrix_structure(0, {}), "VALUES_DECLARED_ORDER_MISMATCH");
    check(a[0] == 0 && a[1] == -1 && b[0] == 1 && b[1] == 0.5, "preservation");
  }
  if (group == "fidelity" || group == "all") {
    const std::array<m::ArtifactDistance, 3> a{{{true, 3.}, {true, 1.}, {true, 2.}}};
    scalar(tllib::domains::fidelity_to_invariant_core::artifact_reference(a), 1);
    fail(tllib::domains::fidelity_to_invariant_core::artifact_reference({}),
         "EmptyValidatedArtifactSet");
    const std::array<m::ArtifactDistance, 1> p{{{false, 1.}}}, norm{{{true, std::nullopt}}},
        bad{{{true, nan}}};
    fail(tllib::domains::fidelity_to_invariant_core::artifact_reference(p),
         "ProjectionProviderUnavailable");
    fail(tllib::domains::fidelity_to_invariant_core::artifact_reference(norm),
         "NormProviderUnavailable");
    const std::array<m::ArtifactDistance, 2> late_projection{{{true, 1.}, {false, 0.}}};
    const std::array<m::ArtifactDistance, 2> late_norm{{{true, 1.}, {true, std::nullopt}}};
    fail(tllib::domains::fidelity_to_invariant_core::artifact_reference(late_projection),
         "ProjectionProviderUnavailable");
    fail(tllib::domains::fidelity_to_invariant_core::artifact_reference(late_norm),
         "NormProviderUnavailable");
    check(!tllib::domains::fidelity_to_invariant_core::artifact_reference(bad), "nonfinite norm");
    fail(tllib::domains::fidelity_to_invariant_core::artifact_count_guard(0),
         "EmptyValidatedArtifactSet");
    guard(tllib::domains::fidelity_to_invariant_core::artifact_count_guard(1));
    const std::array<m::Scalar, 2> elders{2., 4.}, missing{2., std::nullopt};
    scalar(tllib::domains::fidelity_to_invariant_core::elder_average(elders), 3);
    fail(tllib::domains::fidelity_to_invariant_core::elder_average({}), "EmptyElderCouncil");
    fail(tllib::domains::fidelity_to_invariant_core::elder_average(missing),
         "ElderDistanceProviderUnavailable");
    fail(tllib::domains::fidelity_to_invariant_core::elder_count_guard(0), "EmptyElderCouncil");
    guard(tllib::domains::fidelity_to_invariant_core::elder_count_guard(2));
    namespace fid = tllib::domains::fidelity_to_invariant_core;
    // Unsupported fallback and selection policies have no callable interface.
    static_assert(!std::is_invocable_v<decltype(fid::artifact_reference),
                                       std::span<const fid::ArtifactDistance>, double>);
    static_assert(!std::is_invocable_v<decltype(fid::artifact_count_guard), std::size_t, double>);
    static_assert(!std::is_invocable_v<decltype(fid::elder_average),
                                       std::span<const std::optional<double>>, std::size_t>);
    static_assert(!std::is_invocable_v<decltype(fid::elder_count_guard), std::size_t, double>);
    // No finite, infinite or NaN sentinel may escape in a failed Result.
    const auto no_artifacts = fid::artifact_reference({});
    const auto no_elders = fid::elder_average({});
    check(!no_artifacts.value_if() && !no_elders.value_if(), "no empty-set fallback");
    fail(fid::elder_average(std::array<m::Scalar, 1>{std::nullopt}),
         "ElderDistanceProviderUnavailable");
    if (group == "fidelity") {
      tllib::test::emit_acceptance("FID006-A01", "m01_fidelity");
      tllib::test::emit_acceptance("FID006-A02", "m01_fidelity");
      tllib::test::emit_acceptance("FID006-A03", "m01_fidelity");
      tllib::test::emit_acceptance("AF13-T20", "m01_fidelity");
      tllib::test::emit_acceptance("FID007-A01", "m01_fidelity");
      tllib::test::emit_acceptance("FID007-A02", "m01_fidelity");
      tllib::test::emit_acceptance("FID007-A03", "m01_fidelity");
      tllib::test::emit_acceptance("FID008-A01", "m01_fidelity");
      tllib::test::emit_acceptance("FID008-A02", "m01_fidelity");
      tllib::test::emit_acceptance("FID008-A03", "m01_fidelity");
      tllib::test::emit_acceptance("FID009-A01", "m01_fidelity");
      tllib::test::emit_acceptance("FID009-A02", "m01_fidelity");
      tllib::test::emit_acceptance("FID009-A03", "m01_fidelity");
    }
  }
  if (group == "drift" || group == "all") {
    auto a = m::continuity({1., 4., 0.5, true});
    check(a && a.value_if()->continuity == 0.75 && a.value_if()->minimum == 0.5 &&
              a.value_if()->vitality_increase,
          "DRI015 arithmetic");
    auto b = m::continuity({2., 4., 0.5, true});
    check(b && b.value_if()->continuity == 0.5, "boundary operand for DEV4");
    auto c = m::continuity({1., 4., 0.5, false});
    check(c && !c.value_if()->vitality_increase, "false provider predicate preserved");
    fail(m::continuity({1., 0., 0.5, true}), "ResetContinuityDenominatorZero");
    fail(m::continuity({1., 4., 0.5, std::nullopt}), "ResetContinuityProviderUnavailable");
    fail(tllib::domains::drift_and_correction::continuity_denominator_guard(0.),
         "ResetContinuityDenominatorZero");
    fail(tllib::domains::drift_and_correction::continuity_denominator_guard(-0.),
         "ResetContinuityDenominatorZero");
    guard(tllib::domains::drift_and_correction::continuity_denominator_guard(2));
    auto neg = m::continuity({8., 4., 0.5, true});
    check(neg && neg.value_if()->continuity == -1, "no clamp");
    static_assert(!std::is_invocable_v<
                  decltype(tllib::domains::drift_and_correction::continuity_denominator_guard),
                  double, double>);
    fail(tllib::domains::drift_and_correction::continuity_denominator_guard(0.),
         "ResetContinuityDenominatorZero");
    if (group == "drift") {
      tllib::test::emit_acceptance("DRI016-A01", "m01_drift");
      tllib::test::emit_acceptance("DRI016-A02", "m01_drift");
      tllib::test::emit_acceptance("DRI016-A03", "m01_drift");
    }
  }
  if (group == "replication" || group == "all") {
    const std::array<m::ReplicationRow, 2> rows{{{2., 1., 2.}, {4., 1., 4.}}};
    scalar(m::replication_quality(std::span<const m::ReplicationRow>(rows), 0), 2);
    auto decay = m::replication_quality(std::span<const m::ReplicationRow>(rows), std::log(2.));
    check(decay && std::abs(*decay.value_if() - 1) < 1e-15, "time factor");
    fail(m::replication_quality(std::nullopt, 0), "CoreCardinalityRepresentationUnavailable");
    fail(m::replication_quality(std::span<const m::ReplicationRow>{}, 0), "EmptyInvariantCore");
    const std::array<m::ReplicationRow, 1> bad{{{1., 0., 0.}}};
    fail(m::replication_quality(std::span<const m::ReplicationRow>(bad), 0),
         "ZeroMaximumDeviation");
    fail(m::finite_core_guard(0), "EmptyInvariantCore");
    guard(m::finite_core_guard(2));
    const std::array<m::ReplicationRow, 2> late_zero{{{2., 1., 2.}, {4., 1., -0.}}};
    fail(m::replication_quality(std::span<const m::ReplicationRow>(late_zero), 0),
         "ZeroMaximumDeviation");
    fail(m::maximum_deviation_guard(0), "ZeroMaximumDeviation");
    guard(m::maximum_deviation_guard(2));
    if (group == "replication") {
      tllib::test::emit_acceptance("GP009-A01", "m01_replication");
      tllib::test::emit_acceptance("GP010-A01", "m01_replication");
      tllib::test::emit_acceptance("GP011-A01", "m01_replication");
    }
  }
  check(group == "all" || group == "composition" || group == "cohort" || group == "information" ||
            group == "health" || group == "resistance" || group == "values" ||
            group == "fidelity" || group == "drift" || group == "replication",
        "unknown group");
}
