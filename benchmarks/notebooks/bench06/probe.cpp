// Diagnostic consumer of the installed public M01 SDK, not a product operator.
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <latch>
#include <new>
#include <stdexcept>
#include <thread>
#include <tllib/generated/feature_metadata.hpp>
#include <tllib/providers/provider.hpp>
#include <vector>

namespace allocation {
thread_local bool enabled = false;
thread_local std::size_t count = 0, bytes = 0;
} // namespace allocation
void* operator new(std::size_t size) {
  if (void* p = std::malloc(size ? size : 1)) {
    if (allocation::enabled) {
      ++allocation::count;
      allocation::bytes += size;
    }
    return p;
  }
  throw std::bad_alloc();
}
void operator delete(void* p) noexcept {
  std::free(p);
}
void operator delete(void* p, std::size_t) noexcept {
  std::free(p);
}
void* operator new[](std::size_t n) {
  return ::operator new(n);
}
void operator delete[](void* p) noexcept {
  ::operator delete(p);
}
void operator delete[](void* p, std::size_t) noexcept {
  ::operator delete(p);
}

namespace {
using namespace tllib;
using namespace providers;
using namespace runtime;
using namespace runtime::resources;
using Clock = std::chrono::steady_clock;
constexpr core::Version version{1, 0, 0};
void require(bool ok) {
  if (!ok)
    throw std::runtime_error("benchmark correctness failed");
}
class Echo final : public Provider {
public:
  core::Result<ProviderResponse> invoke(const ProviderRequest& r,
                                        const ExecutionContext&) const override {
    return ProviderResponse{"out", r.payload};
  }
};
struct Fixture {
  core::FeatureId feature = std::move(core::FeatureId::parse("TLC-FC-00-MASTER-003")).take_value();
  CapabilityId capability = std::move(CapabilityId::parse("bench")).take_value();
  std::shared_ptr<Echo> echo = std::make_shared<Echo>();
  std::vector<std::shared_ptr<int>> owners;
  ProviderRegistry make_registry(int slots, bool bound) {
    ProviderRegistry::Builder b;
    for (int i = 0; i < slots; ++i) {
      auto id = std::to_string(i);
      std::optional<ResourceBinding> binding;
      if (bound) {
        owners.push_back(std::make_shared<int>(i));
        auto access = std::move(ResourceAccess::create(owners.back(), true)).take_value();
        binding.emplace(ResourceBinding{id, access, {true, false}});
      }
      require(bool(b.add({{capability, version, "provider." + id, "in", "out", "fixture", true},
                          echo,
                          [](auto v) { return !v.empty(); },
                          [](auto v) { return !v.empty(); },
                          binding})));
    }
    return std::move(b.freeze()).take_value();
  }
  ProviderRequest request(std::size_t size, std::string resource) {
    return {feature,
            capability,
            "op",
            "in",
            std::string(size, 'x'),
            std::string(generated::specs_commit),
            "corr",
            std::move(resource),
            "out"};
  }
};
} // namespace
int main() {
  Fixture f;
  auto bound = f.make_registry(1, true);
  auto unbound = f.make_registry(1, false);
  for (auto size : {32, 4096, 65536}) {
    auto bq = f.request(size, "0"), uq = f.request(size, "");
    int n = size == 32 ? 100000 : size == 4096 ? 50000 : 5000;
    for (int route = 0; route < 3; ++route) {
      auto invoke = [&]() {
        if (route == 0)
          return f.echo->invoke(uq, {});
        if (route == 1)
          return invoke_registered(unbound, uq, version, {});
        return invoke_registered(bound, bq, version, {});
      };
      for (int warm = 0; warm < 100; ++warm)
        require(bool(invoke()));
      allocation::count = allocation::bytes = 0;
      allocation::enabled = true;
      auto result = invoke();
      allocation::enabled = false;
      require(result && result.value_if()->payload == bq.payload);
      std::cout << "allocation," << size << "," << route << "," << allocation::count << ","
                << allocation::bytes << "\n";
      for (int rep = 0; rep < 5; ++rep) {
        auto start = Clock::now();
        for (int i = 0; i < n; ++i) {
          auto response = invoke();
          require(response && response.value_if()->payload == bq.payload);
        }
        double ms = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
        std::cout << "route," << size << "," << route << "," << rep << "," << n << "," << ms
                  << "\n";
      }
    }
  }
  // No shared success counter or provider counter in the timed loop.
  for (int threads : {1, 2, 4})
    for (bool independent : {false, true})
      for (int rep = 0; rep < 5; ++rep) {
        Fixture ff;
        auto registry = ff.make_registry(independent ? threads : 1, true);
        std::vector<ProviderRequest> requests;
        for (int i = 0; i < threads; ++i)
          requests.push_back(ff.request(32, independent ? std::to_string(i) : "0"));
        std::vector<int> counts(threads, 0);
        std::latch start(1), ready(threads);
        std::vector<std::thread> workers;
        for (int i = 0; i < threads; ++i)
          workers.emplace_back([&, i] {
            ready.count_down();
            start.wait();
            int local = 0;
            for (int j = 0; j < 200000 / threads; ++j) {
              auto r = invoke_registered(registry, requests[i], version, {});
              if (r && r.value_if()->payload == requests[i].payload)
                ++local;
            }
            counts[i] = local;
          });
        ready.wait();
        auto begin = Clock::now();
        start.count_down();
        for (auto& w : workers)
          w.join();
        auto ms = std::chrono::duration<double, std::milli>(Clock::now() - begin).count();
        int total = 0;
        for (auto count : counts)
          total += count;
        require(total == 200000);
        std::cout << "concurrency," << threads << "," << independent << "," << rep << "," << total
                  << "," << ms << "\n";
      }
}
