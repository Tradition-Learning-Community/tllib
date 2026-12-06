#include <tllib/build_info.hpp>
#include <tllib/generated/feature_metadata.hpp>

#ifdef NDEBUG
#error "Native test assertions must remain active in Release"
#endif

int main() {
  const auto info = tllib::native_build_info();
  if (tllib::foundation_status != "native-core-v1" || info.version != EXPECTED_TLLIB_VERSION)
    return 1;
  if (info.specs_commit != tllib::generated::specs_commit ||
      info.catalog_sha256 != tllib::generated::catalog_sha256)
    return 2;
  return info.catalog_feature_count == tllib::generated::features.size() ? 0 : 3;
}
