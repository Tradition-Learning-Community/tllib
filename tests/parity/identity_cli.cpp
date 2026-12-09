#include <iomanip>
#include <iostream>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <tllib/build_info.hpp>
#include <tllib/core/identity.hpp>
#include <tllib/domains/fairness/contextual_threshold.hpp>
#include <tllib/domains/generational_propagation/reproduction.hpp>
#include <tllib/domains/robustness/health_threshold.hpp>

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
template <class T> int scalar_outcome(const tllib::core::Result<T>& result) {
  if (!result)
    return report_error(*result.error_if());
  std::cout << "OK\t" << std::boolalpha
            << std::setprecision(std::numeric_limits<double>::max_digits10) << *result.value_if()
            << '\n';
  return 0;
}

int scientific_scalar(int argc, char** argv) {
  using namespace tllib::domains;
  namespace gp = generational_propagation;
  const std::string_view kind(argv[1]);
  if (argc == 3 && kind == "assess_fairness_017")
    return scalar_outcome(fairness::assess_fairness_017(std::stod(argv[2])));
  if (argc == 3 && kind == "evaluate_robustness_034")
    return scalar_outcome(robustness::evaluate_robustness_034(std::stod(argv[2])));
  if (argc == 4 && kind == "reproduction_rate")
    return scalar_outcome(gp::reproduction_rate(std::stoull(argv[2]), std::stoull(argv[3])));
  if (argc == 3 && kind == "reproduction_regime") {
    const auto result = gp::reproduction_regime(std::stod(argv[2]));
    if (!result)
      return report_error(*result.error_if());
    const auto value = *result.value_if();
    std::cout << "OK\t"
              << (value == gp::ReproductionRegime::decline     ? "decline"
                  : value == gp::ReproductionRegime::expansion ? "expansion"
                                                               : "fragile_stability")
              << '\n';
    return 0;
  }
  if (argc == 5 && kind == "critical_reproduction_threshold") {
    auto operand = [](const char* value) -> std::optional<double> {
      if (std::string_view(value) == "none")
        return std::nullopt;
      return std::stod(value);
    };
    return scalar_outcome(
        gp::critical_reproduction_threshold(operand(argv[2]), operand(argv[3]), operand(argv[4])));
  }
  return -1;
}
} // namespace

int main(int argc, char** argv) {
  if (argc == 2 && std::string_view(argv[1]) == "--provenance") {
    const auto info = tllib::native_build_info();
    std::cout << info.version << '\t' << info.specs_commit << '\t';
    std::cout << info.catalog_sha256 << '\t' << info.catalog_feature_count << '\n';
    return 0;
  }
  if (argc >= 3) {
    const int result = scientific_scalar(argc, argv);
    if (result >= 0)
      return result;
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
