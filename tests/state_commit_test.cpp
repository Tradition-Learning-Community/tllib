#include "detail/state/situation.hpp"
#include <cassert>
#include <thread>

using namespace tllib::detail::state;

namespace {
InstanceRef ref(const char* key) {
  return {{"S"}, {InstanceKind::individual, key}};
}
Change put(const InstanceRef& target, std::optional<RevisionRef> expected, const char* source) {
  return {{target, std::move(expected)}, RecordData{InstanceData{}, source}};
}
} // namespace

int main() {
  Situation state({"S"}, "local");
  const auto a = ref("a");
  const auto b = ref("b");
  assert(state.apply({{}, {put(a, {}, "initial"), put(b, {}, "initial")}}, {}));
  auto read = state.inspect();
  const auto ar = (*read.current(a).value_if())->ref;
  const auto br = (*read.current(b).value_if())->ref;

  // Two independent changes from the same observed situation both publish.
  bool first = false;
  bool second = false;
  std::thread t1([&] { first = static_cast<bool>(state.apply({{}, {put(a, ar, "A")}}, {})); });
  std::thread t2([&] { second = static_cast<bool>(state.apply({{}, {put(b, br, "B")}}, {})); });
  t1.join();
  t2.join();
  assert(first && second);
  auto current = state.inspect();
  assert(current.publication() == 3);
  const auto a2 = (*current.current(a).value_if())->ref;
  const auto b2 = (*current.current(b).value_if())->ref;

  // A relevant read or write conflict refuses the entire batch.
  auto conflict = state.apply({{{a, ar}}, {put(b, b2, "not-published")}}, {});
  assert(!conflict && conflict.error_if()->stable_code == "STATE_REVISION_CONFLICT");
  auto partial = state.apply({{}, {put(a, a2, "not-published"), put(b, br, "stale")}}, {});
  assert(!partial);
  assert(state.inspect().publication() == 3);
  assert((*state.inspect().current(a).value_if())->ref == a2);
  assert((*state.inspect().current(b).value_if())->ref == b2);

  tllib::runtime::CancellationSource stop;
  stop.request_stop();
  tllib::runtime::ExecutionContext context;
  context.cancellation = stop.token();
  auto cancelled = state.apply({{}, {put(a, a2, "cancelled")}}, context);
  assert(!cancelled && cancelled.error_if()->stable_code == "CANCELLED");
  assert(state.inspect().publication() == 3);

  auto committed = state.apply({{}, {put(a, a2, "A3"), put(b, b2, "B3")}}, {});
  assert(committed && committed.value_if()->publication() == 4);
  assert((*current.current(a).value_if())->ref == a2);
  assert((*current.current(b).value_if())->ref == b2);
  assert((*committed.value_if()->current(a).value_if())->data->provenance == "A3");
  assert((*committed.value_if()->current(b).value_if())->data->provenance == "B3");
}
