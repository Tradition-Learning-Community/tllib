// BENCH04 diagnostic: initialization granularity, identical final records.
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <tllib/state/situation.hpp>

namespace {
using namespace tllib::state;
using Clock = std::chrono::steady_clock;
void require(bool ok) {
  if (!ok)
    std::exit(2);
}
template <class T> T take(tllib::core::Result<T> result) {
  if (!result) {
    std::cerr << result.error_if()->stable_code.value_or("unknown") << '\n';
    std::exit(2);
  }
  return std::move(result).take_value();
}
long rss(const std::string& key) {
  std::ifstream f("/proc/self/status");
  std::string line;
  while (std::getline(f, line))
    if (line.starts_with(key + ":"))
      return std::stol(line.substr(key.size() + 1));
  return -1;
}
InstanceRef ref(InstanceKind kind, std::size_t i) {
  return {{"population"}, {kind, std::to_string(i)}};
}
} // namespace
int main(int argc, char** argv) {
  require(argc == 3);
  const auto n = static_cast<std::size_t>(std::stoull(argv[1]));
  const auto chunk = static_cast<std::size_t>(std::stoull(argv[2]));
  require(n > 0 && chunk > 0 && chunk <= n);
  Situation state({"population"}, "bench04-setup");
  const auto start = Clock::now();
  for (auto kind : {InstanceKind::individual, InstanceKind::association}) {
    for (std::size_t begin = 0; begin < n; begin += chunk) {
      ChangeSet set;
      set.changes.reserve(std::min(chunk, n - begin));
      for (std::size_t i = begin; i < std::min(n, begin + chunk); ++i) {
        RecordData data{InstanceData{}, "initial"};
        if (kind == InstanceKind::association)
          data.value = AssociationData{"synthetic-link",
                                       {{ref(InstanceKind::individual, i), "source"},
                                        {ref(InstanceKind::individual, (i + 1) % n), "target"}},
                                       {}};
        set.changes.push_back({{ref(kind, i), {}}, std::move(data)});
      }
      take(state.apply(set, {}));
    }
  }
  const double elapsed = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
  const long steady = rss("VmRSS"), peak = rss("VmHWM");
  auto view = state.inspect();
  for (std::size_t i = 0; i < n; ++i) {
    const auto p = take(view.current(ref(InstanceKind::individual, i)));
    const auto e = take(view.current(ref(InstanceKind::association, i)));
    require(p->ref.number == 1 && e->ref.number == 1 && p->data->provenance == "initial" &&
            e->data->provenance == "initial" &&
            std::get<InstanceData>(p->data->value).references.empty());
    const auto& participants = std::get<AssociationData>(e->data->value).participants;
    require(participants.size() == 2 &&
            participants[0].participant == ref(InstanceKind::individual, i) &&
            participants[1].participant == ref(InstanceKind::individual, (i + 1) % n));
  }
  require(view.publication() == 2 * ((n + chunk - 1) / chunk));
  std::cout << "{\"n\":" << n << ",\"chunk\":" << chunk << ",\"setup_ms\":" << elapsed
            << ",\"rss_kib\":" << steady << ",\"peak_rss_kib\":" << peak
            << ",\"publications\":" << view.publication() << ",\"checks\":\"passed\"}\n";
}
