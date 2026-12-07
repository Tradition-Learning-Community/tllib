#pragma once
#include <map>
#include <optional>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>
namespace tllib::core {
enum class ErrorCode { invalid_argument, invalid_identifier, unsupported_version, invalid_shape,
                       out_of_range, invalid_domain, unavailable_capability, internal_error };
struct Error {
  ErrorCode code;
  std::string message;
  std::optional<std::string> feature_id;
  std::optional<std::string> provenance;
  std::map<std::string,std::string> context{};
  std::optional<std::string> stable_code{};
};
template <class T> class [[nodiscard]] Result {
  static_assert(!std::is_reference_v<T> && !std::is_void_v<T>);
 public:
  Result(T value) : storage_(std::in_place_index<0>, std::move(value)) {}
  Result(Error error) : storage_(std::in_place_index<1>, std::move(error)) {}
  Result(const Result&) = default;
  Result(Result&&) = default;

  Result& operator=(const Result& other)
    requires(std::is_copy_constructible_v<T> && std::is_copy_assignable_v<T>)
  {
    if (this != &other) {
      if (!has_value() && other.has_value())
        replace_error(*other.value_if());
      else
        storage_ = other.storage_;
    }
    return *this;
  }

  Result& operator=(Result&& other)
    requires(std::is_move_constructible_v<T> && std::is_move_assignable_v<T>)
  {
    if (this != &other) {
      if (!has_value() && other.has_value())
        replace_error(std::get<0>(std::move(other.storage_)));
      else
        storage_ = std::move(other.storage_);
    }
    return *this;
  }

  [[nodiscard]] bool has_value() const noexcept { return storage_.index() == 0; }
  [[nodiscard]] explicit operator bool() const noexcept { return has_value(); }
  [[nodiscard]] const T* value_if() const noexcept { return std::get_if<0>(&storage_); }
  [[nodiscard]] const Error* error_if() const noexcept { return std::get_if<1>(&storage_); }

  // Precondition: has_value(). On success the result contains a moved-from T;
  // inspect or replace it only according to T's moved-from contract.
  // A wrong alternative raises std::bad_variant_access without consuming the error.
  [[nodiscard]] T take_value() && {
    return std::get<0>(std::move(storage_));
  }

private:
  // A throwing construction must not destroy the previous structured error.
  // Error's move construction is non-throwing, so rollback needs no allocation.
  static_assert(std::is_nothrow_move_constructible_v<Error>);
  template <class U> void replace_error(U&& value) {
    Error previous = std::move(std::get<1>(storage_));
    try {
      storage_.template emplace<0>(std::forward<U>(value));
    } catch (...) {
      storage_.template emplace<1>(std::move(previous));
      throw;
    }
  }

  std::variant<T, Error> storage_;
};
inline Error invalid(std::string message) { return {ErrorCode::invalid_argument, std::move(message), {}, {}}; }
} // namespace tllib::core
