#include <array>
#include <tllib/build_info.hpp>
#include <tllib/domains/drift_and_correction/continuity.hpp>
#include <tllib/domains/fidelity_to_invariant_core/local_metrics.hpp>
#include <tllib/generated/feature_metadata.hpp>

int main() {
  const auto info = tllib::native_build_info();
  if (info.version != EXPECTED_TLLIB_VERSION ||
      info.specs_commit != tllib::generated::specs_commit ||
      info.catalog_sha256 != tllib::generated::catalog_sha256)
    return 1;
  namespace fid = tllib::domains::fidelity_to_invariant_core;
  const std::array<fid::ArtifactDistance, 3> artifacts{{{true, 3.}, {true, 1.}, {true, 2.}}};
  const std::array<std::optional<double>, 2> elders{2., 4.};
  const auto minimum = fid::artifact_reference(artifacts);
  const auto mean = fid::elder_average(elders);
  if (!minimum || *minimum.value_if() != 1 || !mean || *mean.value_if() != 3)
    return 3;
  if (fid::artifact_count_guard(0) || fid::elder_count_guard(0) ||
      tllib::domains::drift_and_correction::continuity_denominator_guard(0.))
    return 4;
  return info.catalog_feature_count == tllib::generated::features.size() ? 0 : 2;
}
