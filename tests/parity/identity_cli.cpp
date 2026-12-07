#include <iostream>
#include <string>
#include <string_view>
#include <tllib/build_info.hpp>
#include <tllib/core/identity.hpp>

namespace {
int report_error(const tllib::core::Error& error) {
  using tllib::core::ErrorCode;
  // Serialize the actual native error, not an expected code chosen by case kind.
  std::string_view generic;
  switch (error.code) {
  case ErrorCode::invalid_argument:
    generic = "INVALID_ARGUMENT";
    break;
  case ErrorCode::invalid_identifier:
    generic = "INVALID_IDENTIFIER";
    break;
  case ErrorCode::unsupported_version:
    generic = "UNSUPPORTED_VERSION";
    break;
  case ErrorCode::invalid_shape:
    generic = "INVALID_SHAPE";
    break;
  case ErrorCode::out_of_range:
    generic = "OUT_OF_RANGE";
    break;
  case ErrorCode::invalid_domain:
    generic = "INVALID_DOMAIN";
    break;
  case ErrorCode::unavailable_capability:
    generic = "UNAVAILABLE_CAPABILITY";
    break;
  case ErrorCode::internal_error:
    generic = "INTERNAL_ERROR";
    break;
  default:
    return 3;
  }
  const std::string_view code = error.stable_code ? std::string_view(*error.stable_code) : generic;
  std::cout << "ERROR\t" << code << '\n';
  return 0;
}
} // namespace

int main(int argc, char** argv) {
  if (argc == 2 && std::string_view(argv[1]) == "--provenance") {
    const auto info = tllib::native_build_info();
    std::cout << info.version << '\t' << info.specs_commit << '\t';
    std::cout << info.catalog_sha256 << '\t' << info.catalog_feature_count << '\n';
    return 0;
  }
  if (argc != 3)
    return 2;
  const std::string_view kind(argv[1]), input(argv[2]);
  if (kind == "feature") {
    const auto result = tllib::core::FeatureId::parse(input);
    if (!result)
      return report_error(*result.error_if());
    std::cout << "OK\t" << result.value_if()->str() << '\n';
    return 0;
  }
  if (kind == "domain") {
    const auto result = tllib::core::DomainId::parse(input);
    if (!result)
      return report_error(*result.error_if());
    std::cout << "OK\t" << result.value_if()->str() << '\n';
    return 0;
  }
  if (kind == "execution_status") {
    const auto result = tllib::core::parse_execution_status(input);
    if (!result)
      return report_error(*result.error_if());
    // Format the parsed enum, rather than echoing the input.
    using tllib::core::ExecutionStatus;
    switch (*result.value_if()) {
    case ExecutionStatus::structural_only:
      std::cout << "OK\tstructural_only\n";
      break;
    case ExecutionStatus::executable:
      std::cout << "OK\texecutable\n";
      break;
    case ExecutionStatus::conditionally_executable:
      std::cout << "OK\tconditionally_executable\n";
      break;
    case ExecutionStatus::unsupported:
      std::cout << "OK\tunsupported\n";
      break;
    default:
      return 3;
    }
    return 0;
  }
  return 2;
}
