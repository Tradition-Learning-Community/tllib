#pragma once
#include <tllib/state/situation.hpp>

// Compatibility of existing M00 private callers; a single set of types.
namespace tllib::detail::state {
using ::tllib::state::InstanceKind;
using ::tllib::state::SystemId;
using ::tllib::state::InstanceId;
using ::tllib::state::InstanceRef;
using ::tllib::state::RevisionRef;
using ::tllib::state::InstanceData;
using ::tllib::state::Participation;
using ::tllib::state::AssociationData;
using ::tllib::state::RecordData;
using ::tllib::state::Revision;
using ::tllib::state::RevisionView;
using ::tllib::state::ReadDependency;
using ::tllib::state::Change;
using ::tllib::state::ChangeSet;
using ::tllib::state::SituationView;
using ::tllib::state::Situation;
} // namespace tllib::detail::state
