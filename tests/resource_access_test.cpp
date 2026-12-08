// Isolated technical tests for #289. No scientific acceptance is claimed.
#include <array>
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <latch>
#include <memory>
#include <string_view>
#include <thread>
#include <tllib/runtime/resources/access.hpp>
#include <tllib/runtime/resources/array_lease.hpp>
#include <type_traits>
#include <utility>

namespace r = tllib::runtime;
namespace res = tllib::runtime::resources;
using res::AccessMode;
constexpr res::AccessRights rw{true, true};
constexpr res::AccessRights ro{true, false};
static_assert(!std::is_copy_constructible_v<res::ResourceLease>);
static_assert(std::is_nothrow_move_constructible_v<res::ResourceLease>);

void check(bool condition) {
  if (!condition)
    std::abort();
}
template <class T> void error_is(const tllib::core::Result<T>& result, std::string_view code) {
  check(!result && result.error_if()->stable_code && *result.error_if()->stable_code == code);
}
res::ResourceAccess access(const std::shared_ptr<const void>& owner, bool concurrent = false) {
  auto result = res::ResourceAccess::create(owner, concurrent);
  check(bool(result));
  return std::move(result).take_value();
}
void rights_and_owner() {
  auto owner = std::make_shared<int>(7);
  auto a = access(owner);
  check(a.available());
  error_is(a.acquire(AccessMode::write, ro, {}), "RESOURCE_ACCESS_DENIED");
  error_is(a.acquire(AccessMode::read, {}, {}), "RESOURCE_ACCESS_DENIED");
  owner.reset();
  check(!a.available());
  error_is(a.acquire(AccessMode::read, ro, {}), "RESOURCE_OWNER_EXPIRED");
  error_is(res::ResourceAccess::create({}), "RESOURCE_OWNER_REQUIRED");
  int unowned = 3;
  std::shared_ptr<const void> no_owner(std::shared_ptr<const void>{}, &unowned);
  error_is(res::ResourceAccess::create(no_owner), "RESOURCE_OWNER_REQUIRED");
}
void lease_lifetime_and_move() {
  auto owner = std::make_shared<int>(7);
  auto a = access(owner);
  std::weak_ptr<int> weak = owner;
  {
    auto result = a.acquire(AccessMode::read, ro, {});
    check(bool(result));
    auto lease = std::move(result).take_value();
    owner.reset();
    check(!weak.expired());
    auto moved = std::move(lease);
    error_is(a.acquire(AccessMode::read, ro, {}), "RESOURCE_BUSY");
  }
  check(weak.expired());
  error_is(a.acquire(AccessMode::read, ro, {}), "RESOURCE_OWNER_EXPIRED");

  auto data = std::make_shared<std::array<std::int32_t, 2>>(std::array<std::int32_t, 2>{4, 8});
  auto targets = std::make_shared<std::array<std::int32_t, 2>>(std::array<std::int32_t, 2>{1, 0});
  res::ResourceBinding data_binding{"data", access(data), ro};
  res::ResourceBinding target_binding{"target", access(targets), ro};
  const std::array<std::size_t, 1> shape{2};
  const std::array<std::ptrdiff_t, 1> strides{sizeof(std::int32_t)};
  const std::array<std::size_t, 2> indices{1, 0};
  auto borrow = [&](const res::ResourceBinding& binding, const auto& values) {
    auto result = res::ArrayLease::borrow_read(binding, std::as_bytes(std::span(*values)), 0,
                                               tllib::core::DType::int32, shape, strides, {});
    check(bool(result));
    return std::move(result).take_value();
  };
  {
    auto moved_data = borrow(data_binding, data);
    auto held_data = std::move(moved_data);
    auto failed = res::AlignedRows::create(std::move(moved_data), borrow(target_binding, targets),
                                            "partition", "partition", indices);
    error_is(failed, "RESOURCE_ALIGNMENT_MISMATCH");
    check(!held_data.view().writable());
    error_is(data_binding.access.acquire(AccessMode::read, ro, {}), "RESOURCE_BUSY");
    check(bool(target_binding.access.acquire(AccessMode::read, ro, {})));
  }
  {
    auto moved_targets = borrow(target_binding, targets);
    auto held_targets = std::move(moved_targets);
    auto failed = res::AlignedRows::create(borrow(data_binding, data), std::move(moved_targets),
                                            "partition", "partition", indices);
    error_is(failed, "RESOURCE_ALIGNMENT_MISMATCH");
    check(!held_targets.view().writable());
    error_is(target_binding.access.acquire(AccessMode::read, ro, {}), "RESOURCE_BUSY");
    check(bool(data_binding.access.acquire(AccessMode::read, ro, {})));
  }
  auto aligned = res::AlignedRows::create(borrow(data_binding, data), borrow(target_binding, targets),
                                           "partition", "partition", indices);
  check(bool(aligned) && aligned.value_if()->indices()[0] == 1);
  const auto selected = aligned.value_if()->data().view().element_data(
      aligned.value_if()->indices().first(1));
  check(bool(selected) && *selected.value_if() == reinterpret_cast<const std::byte*>(&(*data)[1]));
}
void aliases_and_independent() {
  auto owner = std::make_shared<int>(7);
  auto other = std::make_shared<int>(8);
  auto a = access(owner);
  auto alias = a;
  auto independent = access(other);
  check(a.same_resource(alias) && !a.same_resource(independent));
  {
    auto writer = a.acquire(AccessMode::write, rw, {});
    check(bool(writer));
    error_is(alias.acquire(AccessMode::read, rw, {}), "RESOURCE_BUSY");
    error_is(alias.acquire(AccessMode::write, rw, {}), "RESOURCE_BUSY");
    check(bool(independent.acquire(AccessMode::write, rw, {})));
  }
  check(bool(alias.acquire(AccessMode::read, ro, {})));
}
void concurrent_read_policy() {
  auto owner = std::make_shared<int>(7);
  auto a = access(owner, true);
  auto alias = a;
  {
    auto first = a.acquire(AccessMode::read, ro, {});
    auto second = alias.acquire(AccessMode::read, ro, {});
    check(bool(first) && bool(second));
    error_is(a.acquire(AccessMode::write, rw, {}), "RESOURCE_BUSY");
  }
  auto writer = alias.acquire(AccessMode::write, rw, {});
  check(bool(writer));
  error_is(a.acquire(AccessMode::read, ro, {}), "RESOURCE_BUSY");
}
void native_threads() {
  auto owner = std::make_shared<int>(0);
  auto a = access(owner);
  std::latch held(1), release(1);
  std::jthread worker([&] {
    auto lease = a.acquire(AccessMode::write, rw, {});
    check(bool(lease));
    *owner = 42;
    held.count_down();
    release.wait();
  });
  held.wait();
  error_is(a.acquire(AccessMode::read, ro, {}), "RESOURCE_BUSY");
  release.count_down();
  worker.join();
  auto reader = a.acquire(AccessMode::read, ro, {});
  check(bool(reader) && *owner == 42);

  // Distinct consumers of one host resource must share its access gate and data.
  // The revision is host-owned test data, not a TL scientific revision.
  struct HostModel {
    int revision;
    int output;
  };
  auto model = std::make_shared<HostModel>(HostModel{1, 7});
  auto other = std::make_shared<HostModel>(HostModel{1, 9});
  auto inspect = access(model, true);
  auto predict = inspect;
  auto update = inspect;
  auto independent = access(other);
  std::latch readers_held(2), release_readers(1);
  auto consume = [&](const res::ResourceAccess& port) {
    auto held_read = port.acquire(AccessMode::read, ro, {});
    check(bool(held_read) && model->revision == 1 && model->output == 7);
    readers_held.count_down();
    release_readers.wait();
    check(model->revision == 1 && model->output == 7);
  };
  std::jthread first([&] { consume(inspect); });
  std::jthread second([&] { consume(predict); });
  readers_held.wait();
  error_is(update.acquire(AccessMode::write, rw, {}), "RESOURCE_BUSY");
  error_is(inspect.acquire(AccessMode::write, ro, {}), "RESOURCE_ACCESS_DENIED");
  {
    auto independent_write = independent.acquire(AccessMode::write, rw, {});
    check(bool(independent_write));
    other->output = 10;
  }
  release_readers.count_down();
  first.join();
  second.join();
  {
    auto held_write = update.acquire(AccessMode::write, rw, {});
    check(bool(held_write));
    model->revision = 2;
    model->output = 11;
    error_is(predict.acquire(AccessMode::read, ro, {}), "RESOURCE_BUSY");
  }
  {
    auto observed = predict.acquire(AccessMode::read, ro, {});
    check(bool(observed) && model->revision == 2 && model->output == 11);
    auto independent_read = independent.acquire(AccessMode::read, ro, {});
    check(bool(independent_read) && other->revision == 1 && other->output == 10);
  }
}
void cancellation_and_deadline() {
  auto owner = std::make_shared<int>(7);
  auto a = access(owner);
  r::CancellationSource source;
  r::ExecutionContext context;
  context.cancellation = source.token();
  check(source.request_stop());
  error_is(a.acquire(AccessMode::read, ro, context), "CANCELLED");
  context = {};
  context.deadline = std::chrono::steady_clock::now();
  error_is(a.acquire(AccessMode::write, rw, context), "TIMEOUT");
  check(bool(a.acquire(AccessMode::write, rw, {})));
}
void owner_destruction() {
  // The owner survives until the lease is destroyed.
  struct Host {
    explicit Host(bool& destroyed_) : destroyed(destroyed_) {}
    ~Host() {
      destroyed = true;
    }
    bool& destroyed;
  };
  bool destroyed = false;
  auto owner = std::make_shared<Host>(destroyed);
  auto a = access(owner);
  {
    auto lease = a.acquire(AccessMode::read, ro, {});
    check(bool(lease));
    owner.reset();
    check(!destroyed);
  }
  check(destroyed && !a.available());
}
int main(int argc, char** argv) {
  struct Test {
    const char* name;
    void (*run)();
  };
  const Test tests[] = {{"rights_and_owner", rights_and_owner},
                        {"lease_lifetime_and_move", lease_lifetime_and_move},
                        {"aliases_and_independent", aliases_and_independent},
                        {"concurrent_read_policy", concurrent_read_policy},
                        {"native_threads", native_threads},
                        {"cancellation_and_deadline", cancellation_and_deadline},
                        {"owner_destruction", owner_destruction}};
  for (const auto& test : tests) {
    if (argc == 1 || (argc == 2 && std::string_view(argv[1]) == test.name)) {
      test.run();
      std::cout << test.name << " passed\n";
      if (argc == 2)
        return 0;
    }
  }
  return argc == 1 ? 0 : 1;
}
