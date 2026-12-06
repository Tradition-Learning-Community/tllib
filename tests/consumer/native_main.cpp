#include <tllib/build_info.hpp>
#include <tllib/generated/feature_metadata.hpp>

int main() {
  const auto info = tllib::native_build_info();
  if (info.version != EXPECTED_TLLIB_VERSION ||
      info.specs_commit != tllib::generated::specs_commit ||
      info.catalog_sha256 != tllib::generated::catalog_sha256)
    return 1;
  return info.catalog_feature_count == tllib::generated::features.size() ? 0 : 2;
}
