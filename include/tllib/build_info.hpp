#pragma once
#include <cstddef>
#include <string_view>
namespace tllib {
// Native structural foundation present; scientific runtime and domains are not implemented.
inline constexpr std::string_view foundation_status = "native-core-v1";

struct NativeBuildInfo {
  std::string_view version;
  std::string_view specs_commit;
  std::string_view catalog_sha256;
  std::size_t catalog_feature_count;
};

// Metadata of the linked compiled library, not a statement of scientific support.
// All returned views refer to immutable storage in the library.
[[nodiscard]] NativeBuildInfo native_build_info() noexcept;
} // namespace tllib
