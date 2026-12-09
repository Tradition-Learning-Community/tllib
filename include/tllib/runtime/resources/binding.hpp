#pragma once
#include <map>
#include <string>
#include <string_view>
#include <tllib/runtime/resources/access.hpp>

namespace tllib::runtime::resources {
// A host-attested identity, not a scientific entity ID. The same access
// handle must be reused for every alias of the same underlying resource.
// Configuration is technical and must not contain secrets in diagnostics.
enum class Replayability { unspecified, replayable, non_replayable };
struct ResourceBinding {
  std::string resource_id;
  ResourceAccess access;
  AccessRights rights;
  AccessMode mode{AccessMode::read};
  std::map<std::string, std::string> configuration{};
  Replayability replayability{Replayability::unspecified};
};
inline bool valid_resource_id(std::string_view id) noexcept {
  if (id.empty())
    return false;
  for (unsigned char c : id)
    if (c < 0x21 || c == 0x7f)
      return false;
  return true;
}
inline bool authorized(const ResourceBinding& binding) noexcept {
  return binding.mode == AccessMode::read
             ? binding.rights.read
             : binding.mode == AccessMode::write && binding.rights.write;
}
} // namespace tllib::runtime::resources
