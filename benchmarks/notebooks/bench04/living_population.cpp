// BENCH04: a technical event stream using the installed public state API.
// No scientific actor, qualification, or TL transition is inferred.
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <tllib/state/selection.hpp>
#include <tllib/state/situation.hpp>
#include <vector>

namespace {
using namespace tllib::state;
using Clock = std::chrono::steady_clock;

void require(bool ok, const char* label) {
  if (!ok) {
    std::cerr << label << '\n';
    std::exit(2);
  }
}

template <class T> T take(tllib::core::Result<T> result) {
  if (!result) {
    std::cerr << result.error_if()->stable_code.value_or("unknown") << '\n';
    std::exit(2);
  }
  return std::move(result).take_value();
}

template <class T> void error_is(const tllib::core::Result<T>& result, std::string_view code) {
  require(!result && result.error_if()->stable_code == code, "unexpected error code");
}

double elapsed(Clock::time_point start) {
  return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
}

long rss(const std::string& key) {
  std::ifstream f("/proc/self/status");
  std::string line;
  while (std::getline(f, line)) {
    if (line.starts_with(key + ":"))
      return std::stol(line.substr(key.size() + 1));
  }
  return -1;
}

InstanceRef individual(std::size_t i) {
  return {{"population"}, {InstanceKind::individual, std::to_string(i)}};
}
InstanceRef link(std::size_t i) {
  return {{"population"}, {InstanceKind::association, std::to_string(i)}};
}
RevisionRef revision(const InstanceRef& ref, std::uint64_t number) {
  return {ref, "bench04", number};
}
RecordData person(const std::string& provenance, std::vector<InstanceRef> refs = {}) {
  return {InstanceData{std::move(refs)}, provenance};
}
RecordData edge(std::size_t i, std::size_t j, const std::string& provenance) {
  return {
      AssociationData{"synthetic-link", {{individual(i), "source"}, {individual(j), "target"}}, {}},
      provenance};
}
void verify_person(const RevisionView& r, std::string_view provenance,
                   std::optional<std::size_t> target) {
  require(r->data && r->data->provenance == provenance, "person provenance");
  const auto& refs = std::get<InstanceData>(r->data->value).references;
  require(target ? refs.size() == 1 && refs[0] == individual(*target) : refs.empty(),
          "person reference content");
}
void verify_edge(const RevisionView& r, std::size_t source, std::size_t target,
                 std::string_view provenance) {
  require(r->data && r->data->provenance == provenance, "edge provenance");
  const auto& d = std::get<AssociationData>(r->data->value);
  require(d.relation == "synthetic-link" && d.participants.size() == 2 &&
              d.participants[0].participant == individual(source) &&
              d.participants[1].participant == individual(target) &&
              d.participants[0].role == "source" && d.participants[1].role == "target",
          "association content");
}

template <class T> void json_array(const std::vector<T>& values) {
  std::cout << '[';
  for (std::size_t i = 0; i < values.size(); ++i) {
    if (i)
      std::cout << ',';
    std::cout << values[i];
  }
  std::cout << ']';
}
} // namespace

int main(int argc, char** argv) {
  require(argc == 5, "usage: population N batch|event retain|release EPOCHS");
  const auto n = static_cast<std::size_t>(std::stoull(argv[1]));
  const std::string mode = argv[2], retention = argv[3];
  const bool retain = retention == "retain";
  const auto epochs = static_cast<std::size_t>(std::stoull(argv[4]));
  require(n >= 1000 && epochs >= 1 && epochs <= 120 && (mode == "batch" || mode == "event") &&
              (retain || retention == "release"),
          "invalid arguments");
  const auto k = n / 100, arrivals = n / 1000;
  Situation state({"population"}, "bench04");
  std::vector<SituationView> snapshots;
  std::vector<std::vector<std::size_t>> history(4 * k);
  std::vector<double> epoch_ms, read_ms;
  std::vector<long> epoch_rss;
  std::vector<std::size_t> live_people, live_links, retired_links, observed_revisions;

  auto started = Clock::now();
  auto view = [&] {
    ChangeSet set;
    set.changes.reserve(n);
    for (std::size_t i = 0; i < n; ++i)
      set.changes.push_back({{individual(i), {}}, person("initial")});
    return take(state.apply(set, {}));
  }();
  const double create_ms = elapsed(started);
  started = Clock::now();
  view = [&] {
    ChangeSet set;
    set.changes.reserve(n);
    for (std::size_t i = 0; i < n; ++i)
      set.changes.push_back({{link(i), {}}, edge(i, (i + 1) % n, "initial")});
    return take(state.apply(set, {}));
  }();
  const double link_ms = elapsed(started);
  const long initial_rss = rss("VmRSS");
  if (retain)
    snapshots.push_back(view);

  std::size_t total_changes = 0;
  for (std::size_t e = 0; e < epochs; ++e) {
    const auto tag = "epoch-" + std::to_string(e);
    std::vector<ChangeSet> events;
    events.reserve(k + arrivals);
    for (std::size_t j = 0; j < k; ++j) {
      const auto i = (e % 4) * k + j;
      const auto peer = n / 2 + (i + e * 7) % (n / 4);
      const auto old = history[i].size() + 1;
      ChangeSet event;
      event.reads.push_back({individual(peer), revision(individual(peer), 1)});
      event.changes.push_back(
          {{individual(i), revision(individual(i), old)}, person(tag, {individual(peer)})});
      event.changes.push_back({{link(i), revision(link(i), old)}, edge(i, peer, tag)});
      events.push_back(std::move(event));
      history[i].push_back(e);
    }
    for (std::size_t j = 0; j < arrivals; ++j) {
      const auto offset = e * arrivals + j, i = n + offset, retired = n - 1 - offset;
      const auto peer = n / 2 + offset % (n / 4);
      ChangeSet event;
      event.reads.push_back({individual(peer), revision(individual(peer), 1)});
      event.changes.push_back({{individual(i), {}}, person(tag, {individual(peer)})});
      event.changes.push_back({{link(i), {}}, edge(i, peer, tag)});
      event.changes.push_back({{link(retired), revision(link(retired), 1)}, {}});
      events.push_back(std::move(event));
    }
    // Prepare both workloads outside the publication timer. Events contain
    // disjoint write sets; the common read peers never change in this fixture.
    ChangeSet grouped;
    if (mode == "batch") {
      for (const auto& event : events) {
        grouped.reads.insert(grouped.reads.end(), event.reads.begin(), event.reads.end());
        grouped.changes.insert(grouped.changes.end(), event.changes.begin(), event.changes.end());
      }
    }
    started = Clock::now();
    if (mode == "batch")
      view = take(state.apply(grouped, {}));
    else
      for (const auto& event : events)
        view = take(state.apply(event, {}));
    epoch_ms.push_back(elapsed(started));
    total_changes += 2 * k + 3 * arrivals;
    if (retain)
      snapshots.push_back(view);
    // Verify a representative update, new arrival and retirement at every epoch.
    started = Clock::now();
    const auto i = (e % 4) * k;
    const auto peer = n / 2 + (i + e * 7) % (n / 4);
    const auto current = take(view.current(individual(i)));
    require(current->ref.number == history[i].size() + 1, "epoch revision");
    verify_person(current, tag, peer);
    verify_edge(take(view.current(link(i))), i, peer, tag);
    const auto newcomer = n + e * arrivals;
    const auto newcomer_peer = n / 2 + (e * arrivals) % (n / 4);
    verify_person(take(view.current(individual(newcomer))), tag, newcomer_peer);
    verify_edge(take(view.current(link(newcomer))), newcomer, newcomer_peer, tag);
    error_is(view.current(link(n - 1 - e * arrivals)), "STATE_ASSOCIATION_RETIRED");
    read_ms.push_back(elapsed(started));
    observed_revisions.push_back(current->ref.number);
    live_people.push_back(n + (e + 1) * arrivals);
    live_links.push_back(n);
    retired_links.push_back((e + 1) * arrivals);
    epoch_rss.push_back(rss("VmRSS"));
  }

  const auto pub = view.publication();
  require(pub == 2 + (mode == "batch" ? epochs : epochs * (k + arrivals)), "publication count");
  // Two-change rejection: a valid first replacement must not publish when a
  // later dependency is stale. Also check cancellation and forbidden retirement.
  ChangeSet conflict{{},
                     {{{individual(n / 2), revision(individual(n / 2), 1)}, person("bad")},
                      {{individual(0), revision(individual(0), 1)}, person("stale")}}};
  error_is(state.apply(conflict, {}), "STATE_REVISION_CONFLICT");
  require(state.inspect().publication() == pub, "conflict changed publication");
  verify_person(take(state.inspect().current(individual(n / 2))), "initial", {});
  tllib::runtime::CancellationSource cancellation;
  cancellation.request_stop();
  tllib::runtime::ExecutionContext context;
  context.cancellation = cancellation.token();
  error_is(state.apply(conflict, context), "CANCELLED");
  error_is(state.apply({{}, {{{individual(n / 2), revision(individual(n / 2), 1)}, {}}}}, {}),
           "STATE_INVALID_RETIREMENT");
  require(state.inspect().publication() == pub, "rejection changed publication");

  // Independent schedule oracle: verify every current and historical record.
  started = Clock::now();
  for (std::size_t i = 0; i < n; ++i) {
    verify_person(take(view.historical(revision(individual(i), 1))), "initial", {});
    verify_edge(take(view.historical(revision(link(i), 1))), i, (i + 1) % n, "initial");
    if (i < history.size()) {
      for (std::size_t j = 0; j < history[i].size(); ++j) {
        const auto e = history[i][j], peer = n / 2 + (i + e * 7) % (n / 4);
        const auto tag = "epoch-" + std::to_string(e);
        verify_person(take(view.historical(revision(individual(i), j + 2))), tag, peer);
        verify_edge(take(view.historical(revision(link(i), j + 2))), i, peer, tag);
      }
    }
    const auto count = i < history.size() ? history[i].size() : 0;
    require(take(view.current(individual(i)))->ref.number == count + 1, "latest person");
    if (i >= n - epochs * arrivals) {
      error_is(view.current(link(i)), "STATE_ASSOCIATION_RETIRED");
      require(!take(view.historical(revision(link(i), 2)))->data, "retirement record");
    } else {
      require(take(view.current(link(i)))->ref.number == count + 1, "latest link");
    }
    if (retain) {
      require(take(snapshots.front().current(individual(i)))->ref.number == 1,
              "old snapshot person");
      require(take(snapshots.front().current(link(i)))->ref.number == 1, "old snapshot link");
    }
  }
  for (std::size_t j = 0; j < epochs * arrivals; ++j) {
    const auto i = n + j, peer = n / 2 + j % (n / 4);
    const auto tag = "epoch-" + std::to_string(j / arrivals);
    verify_person(take(view.current(individual(i))), tag, peer);
    verify_edge(take(view.current(link(i))), i, peer, tag);
  }
  const auto old_link = take(view.historical(revision(link(n - 1), 1)));
  const std::size_t selected[]{0, 1};
  auto participants = take(select_participants(old_link, selected));
  require(participants[0]->participant == individual(n - 1) &&
              participants[1]->participant == individual(0),
          "historical selection");
  if (retain) {
    for (std::size_t e = 0; e < epochs; ++e) {
      const auto i = (e % 4) * k;
      const auto old = take(snapshots[e + 1].current(individual(i)));
      require(old->ref.number == e / 4 + 2, "intermediate snapshot revision");
      verify_person(old, "epoch-" + std::to_string(e), n / 2 + (i + e * 7) % (n / 4));
    }
  }
  const double verify_ms = elapsed(started);
  std::cout << "{\"n\":" << n << ",\"mode\":\"" << mode
            << "\",\"retain\":" << (retain ? "true" : "false") << ",\"epochs\":" << epochs
            << ",\"writes\":" << total_changes << ",\"create_ms\":" << create_ms
            << ",\"link_ms\":" << link_ms << ",\"verify_ms\":" << verify_ms
            << ",\"peak_rss_kib\":" << rss("VmHWM") << ",\"initial_rss_kib\":" << initial_rss
            << ",\"publication\":" << pub << ",\"epoch_ms\":";
  json_array(epoch_ms);
  std::cout << ",\"epoch_read_ms\":";
  json_array(read_ms);
  std::cout << ",\"epoch_rss_kib\":";
  json_array(epoch_rss);
  std::cout << ",\"observed_revisions\":";
  json_array(observed_revisions);
  std::cout << ",\"live_people\":";
  json_array(live_people);
  std::cout << ",\"live_links\":";
  json_array(live_links);
  std::cout << ",\"retired_links\":";
  json_array(retired_links);
  std::cout << ",\"checks\":\"passed\"}\n";
}
