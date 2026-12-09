#pragma once
#include <compare>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <tllib/core/result.hpp>
#include <utility>
#include <vector>

namespace tllib::core {
// A convention identifies the clock/epoch/unit/model, not just a display unit.
// Generation is deliberately not a clock kind.
enum class TimeKind { monotonic, civil, simulation, scientific };
struct TimeConvention {
  TimeKind kind;
  std::string identity;
  friend bool operator==(const TimeConvention&, const TimeConvention&) = default;
};
inline bool valid_time_convention(const TimeConvention& convention) {
  switch (convention.kind) {
  case TimeKind::monotonic:
  case TimeKind::civil:
  case TimeKind::simulation:
  case TimeKind::scientific:
    return !convention.identity.empty();
  }
  return false;
}
// Integer coordinate in an explicitly ordered, supplied convention. Does not
// model every possible scientific time or assert causal precedence.
struct TimePoint {
  TimeConvention convention;
  std::int64_t ticks;
};
inline Result<std::strong_ordering> compare_time(const TimePoint& left, const TimePoint& right) {
  if (!valid_time_convention(left.convention) || !valid_time_convention(right.convention) ||
      left.convention != right.convention)
    return Error{ErrorCode::invalid_domain, "Time conventions incompatible", {}, {}};
  return left.ticks <=> right.ticks;
}
struct TimeInterval {
  TimePoint begin, end;
};
inline Result<TimeInterval> validate_interval(TimeInterval interval) {
  auto order = compare_time(interval.begin, interval.end);
  if (!order)
    return *order.error_if();
  if (*order.value_if() == std::strong_ordering::greater)
    return Error{ErrorCode::invalid_argument, "Reversed time interval", {}, {}};
  return interval;
}

// Finite strict partial order supplied by event-index edges, independent of
// clock coordinates. Reachability establishes precedence, never wall time.
enum class Precedence { same, before, after, incomparable };
class PrecedenceOrder {
public:
  using Edge = std::pair<std::size_t, std::size_t>;
  static Result<PrecedenceOrder> create(std::size_t count, std::span<const Edge> edges) {
    std::vector<std::vector<std::size_t>> outgoing(count);
    std::vector<std::size_t> indegree(count, 0);
    for (auto [from, to] : edges) {
      if (from >= count || to >= count)
        return Error{ErrorCode::out_of_range, "Precedence endpoint outside extent", {}, {}};
      outgoing[from].push_back(to);
      ++indegree[to];
    }
    std::vector<std::size_t> queue;
    for (std::size_t i = 0; i < count; ++i)
      if (indegree[i] == 0)
        queue.push_back(i);
    for (std::size_t i = 0; i < queue.size(); ++i)
      for (auto next : outgoing[queue[i]])
        if (--indegree[next] == 0)
          queue.push_back(next);
    if (queue.size() != count)
      return Error{ErrorCode::invalid_argument, "Cyclic strict precedence", {}, {}};
    return PrecedenceOrder(std::move(outgoing));
  }
  [[nodiscard]] Result<Precedence> compare(std::size_t left, std::size_t right) const {
    if (left >= outgoing_.size() || right >= outgoing_.size())
      return Error{ErrorCode::out_of_range, "Precedence endpoint outside extent", {}, {}};
    if (left == right)
      return Precedence::same;
    if (reaches(left, right))
      return Precedence::before;
    if (reaches(right, left))
      return Precedence::after;
    return Precedence::incomparable;
  }

private:
  explicit PrecedenceOrder(std::vector<std::vector<std::size_t>> outgoing)
      : outgoing_(std::move(outgoing)) {}
  [[nodiscard]] bool reaches(std::size_t from, std::size_t to) const {
    std::vector<bool> seen(outgoing_.size(), false);
    std::vector<std::size_t> queue{from};
    seen[from] = true;
    for (std::size_t i = 0; i < queue.size(); ++i) {
      for (auto next : outgoing_[queue[i]]) {
        if (next == to)
          return true;
        if (!seen[next]) {
          seen[next] = true;
          queue.push_back(next);
        }
      }
    }
    return false;
  }
  std::vector<std::vector<std::size_t>> outgoing_;
};
} // namespace tllib::core
