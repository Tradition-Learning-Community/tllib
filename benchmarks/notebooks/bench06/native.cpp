#include <atomic>
#include <chrono>
#include <iostream>
#include <latch>
#include <stdexcept>
#include <thread>
#include <tllib/generated/feature_metadata.hpp>
#include <tllib/providers/provider.hpp>
#include <vector>
using namespace tllib;
using namespace providers;
using namespace runtime;
using namespace runtime::resources;
using Clock = std::chrono::steady_clock;
void require(bool b) {
  if (!b)
    throw std::runtime_error("check failed");
}
struct Echo : Provider {
  mutable std::atomic<int> calls{0};
  core::Result<ProviderResponse> invoke(const ProviderRequest& r,
                                        const ExecutionContext&) const override {
    ++calls;
    return ProviderResponse{"out", r.payload};
  }
};
struct Gate : Provider {
  mutable std::latch entered{1}, release{1};
  core::Result<ProviderResponse> invoke(const ProviderRequest& r,
                                        const ExecutionContext&) const override {
    entered.count_down();
    release.wait();
    return ProviderResponse{"out", r.payload};
  }
};
int main() {
  auto f = *core::FeatureId::parse("TLC-FC-00-MASTER-003").value_if();
  auto cap = *CapabilityId::parse("bench").value_if();
  auto owner = std::make_shared<int>(1);
  auto make = [&](auto impl, bool shared, bool concurrent) {
    auto access = *ResourceAccess::create(owner, shared).value_if();
    ProviderRegistry::Builder b;
    require(bool(b.add({{cap, {1, 0, 0}, "p", "in", "out", "fixture", concurrent},
                        impl,
                        [](auto) { return true; },
                        [](auto) { return true; },
                        ResourceBinding{"r", access, {true, false}}})));
    return std::move(b.freeze()).take_value();
  };
  ProviderRequest q{
      f,      cap, "op", "in", std::string(32, 'x'), std::string(generated::specs_commit),
      "corr", "r", "out"};
  for (bool shared : {false, true}) {
    auto g = std::make_shared<Gate>();
    auto reg = make(g, shared, false);
    std::thread worker([&] { require(bool(reg.invoke(q, {1, 0, 0}, {}))); });
    g->entered.wait();
    auto r = reg.invoke(q, {1, 0, 0}, {});
    require(!r && r.error_if()->stable_code == (shared ? "PROVIDER_BUSY" : "RESOURCE_BUSY"));
    g->release.count_down();
    worker.join();
    std::cout << "guard," << (shared ? "PROVIDER_BUSY" : "RESOURCE_BUSY") << "\n";
  }
  for (int threads : {1, 2, 4})
    for (int rep = 0; rep < 5; ++rep) {
      auto e = std::make_shared<Echo>();
      auto reg = make(e, true, true);
      std::latch start(1);
      std::vector<std::thread> workers;
      std::atomic<int> ok = 0;
      for (int i = 0; i < threads; ++i)
        workers.emplace_back([&] {
          start.wait();
          for (int j = 0; j < 200000 / threads; ++j) {
            auto r = reg.invoke(q, {1, 0, 0}, {});
            if (r && r.value_if()->payload == q.payload)
              ++ok;
          }
        });
      auto t = Clock::now();
      start.count_down();
      for (auto& w : workers)
        w.join();
      auto ms = std::chrono::duration<double, std::milli>(Clock::now() - t).count();
      require(ok == 200000 && e->calls == 200000);
      std::cout << "parallel," << threads << "," << rep << "," << ms << "," << ok << "\n";
    }
  // Registry creation with unique resources: alias verification must remain active.
  for (int n : {100, 1000, 4000})
    for (int rep = 0; rep < 5; ++rep) {
      std::vector<std::shared_ptr<int>> owners;
      std::vector<ProviderRegistration> regs;
      auto e = std::make_shared<Echo>();
      for (int i = 0; i < n; ++i) {
        owners.push_back(std::make_shared<int>(i));
        auto a = *ResourceAccess::create(owners.back(), true).value_if();
        auto id = std::to_string(i);
        regs.push_back({{cap, {1, 0, 0}, "p" + id, "in", "out", "fixture", true},
                        e,
                        [](auto) { return true; },
                        [](auto) { return true; },
                        ResourceBinding{id, a, {true, false}}});
      }
      ProviderRegistry::Builder b;
      auto t = Clock::now();
      for (auto& r : regs)
        require(bool(b.add(std::move(r))));
      auto reg = std::move(b.freeze()).take_value();
      auto ms = std::chrono::duration<double, std::milli>(Clock::now() - t).count();
      require(reg.find(cap, std::to_string(n - 1)) != nullptr);
      std::cout << "registry," << n << "," << rep << "," << ms << "," << n << "\n";
    }
}
