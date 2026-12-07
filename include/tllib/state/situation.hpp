#pragma once
#include <atomic>
#include <compare>
#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <tllib/core/result.hpp>
#include <tllib/core/temporal.hpp>
#include <tllib/state/identity.hpp>
#include <tllib/runtime/execution_context.hpp>
#include <variant>
#include <vector>

namespace tllib::state {

struct InstanceData {
  std::vector<InstanceRef> references;
};
struct Participation {
  InstanceRef participant;
  std::string role;
};
struct AssociationData {
  std::string relation;
  std::vector<Participation> participants;
  std::optional<InstanceRef> context;
};
struct RecordData {
  std::variant<InstanceData, AssociationData> value;
  std::optional<std::string> provenance;
  std::vector<RevisionRef> revision_references{};
  std::optional<core::TimePoint> observed_at{};
};
struct Revision {
  RevisionRef ref;
  // A retired association has no current record, but retains historical revisions.
  std::optional<RecordData> data;
};
using RevisionView = std::shared_ptr<const Revision>;
struct ReadDependency {
  InstanceRef target;
  // nullopt means the key has never been allocated in this storage scope.
  std::optional<RevisionRef> expected;
};
struct Change {
  ReadDependency dependency;
  // nullopt means retirement of an existing association, not cascade deletion.
  std::optional<RecordData> replacement;
};
struct ChangeSet {
  std::vector<ReadDependency> reads;
  std::vector<Change> changes;
};

class SituationView {
public:
  [[nodiscard]] core::Result<RevisionView> current(const InstanceRef&) const;
  [[nodiscard]] core::Result<RevisionView> historical(const RevisionRef&) const;
  [[nodiscard]] std::uint64_t publication() const noexcept;

private:
  struct Index;
  explicit SituationView(std::shared_ptr<const Index> index);
  std::shared_ptr<const Index> index_;
  friend class Situation;
};

// Only the technical publication boundary. Callers must separately qualify
// scientific conditions and supply all relevant read dependencies.
class Situation {
public:
  Situation(SystemId system, std::string revision_authority);
  [[nodiscard]] SituationView inspect() const;
  [[nodiscard]] core::Result<SituationView> apply(const ChangeSet& changes,
                                                  const runtime::ExecutionContext& context);

private:
  mutable std::mutex mutex_;
  std::atomic<std::shared_ptr<const SituationView::Index>> index_;
};

} // namespace tllib::state
