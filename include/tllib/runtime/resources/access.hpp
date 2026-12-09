#pragma once
#include <atomic>
#include <limits>
#include <memory>
#include <tllib/runtime/execution_context.hpp>
#include <utility>

namespace tllib::providers {
class ProviderRegistry;
} // namespace tllib::providers

namespace tllib::runtime::resources {
// Technical access only. No scientific role, resource registry or scheduler.
enum class AccessMode { read, write };
struct AccessRights {
  bool read{false};
  bool write{false};
};

namespace detail {
struct ResourceAccessState final {
  explicit ResourceAccessState(const std::shared_ptr<const void>& owner_,
                               bool concurrent_reads_) noexcept
      : owner(owner_), concurrent_reads(concurrent_reads_) {}
  const std::weak_ptr<const void> owner;
  const bool concurrent_reads;
  // -1: exclusive lease, 0: idle, positive: number of shared readers.
  std::atomic<int> active{0};
};
} // namespace detail

class ResourceAccess;
class ResourceLease final {
public:
  ResourceLease(const ResourceLease&) = delete;
  ResourceLease& operator=(const ResourceLease&) = delete;
  ResourceLease(ResourceLease&&) noexcept = default;
  ResourceLease& operator=(ResourceLease&&) = delete;
  ~ResourceLease() {
    if (state_) {
      if (shared_)
        state_->active.fetch_sub(1, std::memory_order_acq_rel);
      else
        state_->active.store(0, std::memory_order_release);
    }
    // Owner destruction occurs after releasing the access gate; it can call
    // host code. No mutex or callback is used to acquire/release the gate.
  }

private:
  friend class ResourceAccess;
  ResourceLease(std::shared_ptr<detail::ResourceAccessState> state,
                std::shared_ptr<const void> owner, bool shared) noexcept
      : state_(std::move(state)), owner_(std::move(owner)), shared_(shared) {}
  std::shared_ptr<detail::ResourceAccessState> state_;
  std::shared_ptr<const void> owner_;
  bool shared_;
};

// A single access state is created for an attested real resource, then
// copied into every binding aliasing it. ProviderRegistry verifies declared
// identity/gate consistency; the host attests actual resource identity.
// Neither pointer nor owner equality proves identity; no global table.
class ResourceAccess final {
public:
  [[nodiscard]] static core::Result<ResourceAccess> create(const std::shared_ptr<const void>& owner,
                                                           bool concurrent_reads = false) {
    if (!owner || owner.use_count() == 0)
      return failure("RESOURCE_OWNER_REQUIRED", "A real resource owner is required");
    return ResourceAccess(std::make_shared<detail::ResourceAccessState>(owner, concurrent_reads));
  }

  [[nodiscard]] bool same_resource(const ResourceAccess& other) const noexcept {
    return state_ && state_ == other.state_;
  }
  // Advisory availability only: it grants no right and does not pin the owner.
  [[nodiscard]] bool available() const noexcept {
    return state_ && !state_->owner.expired();
  }

  // Rights are supplied by a validated binding, not by an untrusted caller.
  // A published access handle must not be reassigned concurrently.
  [[nodiscard]] core::Result<ResourceLease> acquire(AccessMode mode, AccessRights rights,
                                                    const ExecutionContext& context) const {
    if (auto error = context.check())
      return *error;
    if (mode != AccessMode::read && mode != AccessMode::write)
      return failure("INVALID_RESOURCE_ACCESS", "Unknown resource access mode");
    if ((mode == AccessMode::read && !rights.read) || (mode == AccessMode::write && !rights.write))
      return failure("RESOURCE_ACCESS_DENIED", "Resource access is not authorized");
    auto state = state_;
    if (!state)
      return failure("RESOURCE_OWNER_EXPIRED", "Resource owner unavailable");
    auto owner = state->owner.lock();
    if (!owner)
      return failure("RESOURCE_OWNER_EXPIRED", "Resource owner expired");

    const bool shared = mode == AccessMode::read && state->concurrent_reads;
    int observed = state->active.load(std::memory_order_relaxed);
    for (;;) {
      if (observed < 0 || (!shared && observed != 0) || observed == std::numeric_limits<int>::max())
        return failure("RESOURCE_BUSY", "Incompatible resource access is active");
      const int desired = shared ? observed + 1 : -1;
      if (state->active.compare_exchange_weak(observed, desired, std::memory_order_acq_rel,
                                              std::memory_order_relaxed))
        break;
    }
    ResourceLease lease(std::move(state), std::move(owner), shared);
    // No external call was made; cancellation at this boundary has no effect
    // to reconcile. The local lease releases automatically on refusal.
    if (auto error = context.check())
      return *error;
    return lease;
  }

private:
  // The registry indexes the very same access state as same_resource().
  friend class tllib::providers::ProviderRegistry;
  explicit ResourceAccess(std::shared_ptr<detail::ResourceAccessState> state) noexcept
      : state_(std::move(state)) {}
  static core::Error failure(const char* code, const char* message) {
    return {core::ErrorCode::unavailable_capability, message, {}, {}, {}, code};
  }
  std::shared_ptr<detail::ResourceAccessState> state_;
};
} // namespace tllib::runtime::resources
