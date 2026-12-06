#include <tllib/build_info.hpp>
#include <tllib/generated/feature_metadata.hpp>

namespace tllib {

NativeBuildInfo native_build_info() noexcept {
  return {TLLIB_NATIVE_VERSION, generated::specs_commit, generated::catalog_sha256,
          generated::features.size()};
}

} // namespace tllib
