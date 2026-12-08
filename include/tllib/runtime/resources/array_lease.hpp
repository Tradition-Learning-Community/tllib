#pragma once
#include <stdexcept>
#include <tllib/core/array_view.hpp>
#include <tllib/runtime/resources/binding.hpp>
#include <vector>

namespace tllib::runtime::resources {
// A checked native view and its existing resource lease, not a new owner or
// allocation. Callers attest that the span belongs to the resource and is
// stable while the access lease is held. Do not keep a copied ArrayView or
// its pointers after this object's lifetime.
class ArrayLease final {
public:
  ArrayLease(const ArrayLease&) = delete;
  ArrayLease& operator=(const ArrayLease&) = delete;
  ArrayLease(ArrayLease&& other) noexcept
      : lease_(std::move(other.lease_)), view_(std::move(other.view_)), id_(std::move(other.id_)) {
    other.view_.reset();
  }
  ArrayLease& operator=(ArrayLease&&) = delete;
  [[nodiscard]] static core::Result<ArrayLease>
  borrow_read(const ResourceBinding& binding, std::span<const std::byte> allocation,
              std::size_t origin, core::DType dtype, std::span<const std::size_t> shape,
              std::span<const std::ptrdiff_t> strides, const ExecutionContext& context) {
    if (!valid_resource_id(binding.resource_id) || binding.mode != AccessMode::read)
      return access_error();
    auto lease = binding.access.acquire(AccessMode::read, binding.rights, context);
    if (!lease)
      return *lease.error_if();
    auto view = core::ArrayView::create(allocation, origin, dtype, shape, strides);
    if (!view)
      return *view.error_if();
    return ArrayLease(std::move(lease).take_value(), std::move(view).take_value(),
                      binding.resource_id);
  }
  [[nodiscard]] static core::Result<ArrayLease>
  borrow_write(const ResourceBinding& binding, std::span<std::byte> allocation, std::size_t origin,
               core::DType dtype, std::span<const std::size_t> shape,
               std::span<const std::ptrdiff_t> strides, const ExecutionContext& context) {
    if (!valid_resource_id(binding.resource_id) || binding.mode != AccessMode::write)
      return access_error();
    auto lease = binding.access.acquire(AccessMode::write, binding.rights, context);
    if (!lease)
      return *lease.error_if();
    auto view = core::ArrayView::create_mutable(allocation, origin, dtype, shape, strides);
    if (!view)
      return *view.error_if();
    return ArrayLease(std::move(lease).take_value(), std::move(view).take_value(),
                      binding.resource_id);
  }
  [[nodiscard]] const core::ArrayView& view() const& {
    if (!view_)
      throw std::logic_error("Moved-from ArrayLease has no borrowed view");
    return *view_;
  }
  const core::ArrayView& view() const&& = delete;
  [[nodiscard]] const std::string& resource_id() const& noexcept {
    return id_;
  }
  const std::string& resource_id() const&& = delete;

private:
  friend class AlignedRows;
  static core::Error access_error() {
    return {core::ErrorCode::unavailable_capability,
            "Binding access mode incompatible with requested view",
            {},
            {},
            {},
            "RESOURCE_ACCESS_DENIED"};
  }
  ArrayLease(ResourceLease lease, core::ArrayView view, std::string id)
      : lease_(std::move(lease)), view_(std::move(view)), id_(std::move(id)) {}
  ResourceLease lease_;
  std::optional<core::ArrayView> view_;
  std::string id_;
};

// Explicit aligned selection of supplied rows; data and target identity are
// retained. This is an index plan over materialized data, not a stream reader.
// The caller supplies the same observation/partition domain for both views.
class AlignedRows final {
public:
  [[nodiscard]] static core::Result<AlignedRows> create(ArrayLease data, ArrayLease targets,
                                                        std::string data_scope,
                                                        std::string target_scope,
                                                        std::span<const std::size_t> indices) {
    if (!data.view_ || !targets.view_ || data_scope.empty() || data_scope != target_scope ||
        data.view().shape()[0] != targets.view().shape()[0] || data.view().writable() ||
        targets.view().writable())
      return core::Error{core::ErrorCode::invalid_argument,
                         "Data/target views are unavailable or scopes, extents or read modes differ",
                         {},
                         {},
                         {},
                         "RESOURCE_ALIGNMENT_MISMATCH"};
    for (auto index : indices)
      if (index >= data.view().shape()[0])
        return core::Error{core::ErrorCode::out_of_range,
                           "Selection exceeds aligned observation extent",
                           {},
                           {},
                           {},
                           "RESOURCE_SELECTION_OUT_OF_RANGE"};
    return AlignedRows(std::move(data), std::move(targets), std::move(data_scope),
                       std::vector<std::size_t>(indices.begin(), indices.end()));
  }
  [[nodiscard]] std::span<const std::size_t> indices() const& noexcept {
    return indices_;
  }
  [[nodiscard]] const ArrayLease& data() const& noexcept {
    return data_;
  }
  [[nodiscard]] const ArrayLease& targets() const& noexcept {
    return targets_;
  }
  [[nodiscard]] const std::string& scope() const& noexcept {
    return scope_;
  }
  std::span<const std::size_t> indices() const&& = delete;
  const ArrayLease& data() const&& = delete;
  const ArrayLease& targets() const&& = delete;
  const std::string& scope() const&& = delete;

private:
  AlignedRows(ArrayLease data, ArrayLease targets, std::string scope,
              std::vector<std::size_t> indices)
      : data_(std::move(data)), targets_(std::move(targets)), scope_(std::move(scope)),
        indices_(std::move(indices)) {}
  ArrayLease data_, targets_;
  std::string scope_;
  std::vector<std::size_t> indices_;
};
} // namespace tllib::runtime::resources
