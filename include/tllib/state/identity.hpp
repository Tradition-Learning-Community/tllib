#pragma once
#include <compare>
#include <cstdint>
#include <string>

namespace tllib::state {

// Storage categories, not additional TL entities or qualifications.
enum class InstanceKind {
  individual,
  collective,
  object,
  association,
  resource,
  work,
  activity,
  observation
};

struct SystemId {
  std::string key;
  auto operator<=>(const SystemId&) const = default;
};
struct InstanceId {
  InstanceKind kind;
  std::string key;
  auto operator<=>(const InstanceId&) const = default;
};
struct InstanceRef {
  SystemId system;
  InstanceId id;
  auto operator<=>(const InstanceRef&) const = default;
};
struct RevisionRef {
  InstanceRef target;
  // Explicit namespace of the revision authority. Independent continuations
  // must supply distinct namespaces; this is not an identity of a TL actor.
  std::string authority;
  std::uint64_t number;
  auto operator<=>(const RevisionRef&) const = default;
};

} // namespace tllib::state
