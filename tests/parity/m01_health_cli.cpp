#include <iostream>
#include <string_view>
#include <tllib/domains/evaluation/health.hpp>
int main(int argc, char** argv) {
  if (argc != 2)
    return 2;
  using namespace tllib::domains::evaluation;
  HealthInputs x{1., 2., 3., 4., 5., 2., 3., 4., 5., 6.};
  const std::string_view mode = argv[1];
  if (mode == "missing")
    x.synergy_weight = std::nullopt;
  else if (mode != "nominal")
    return 2;
  auto result = system_health(x);
  if (result)
    std::cout << "OK\t" << *result.value_if() << '\n';
  else
    std::cout << "ERROR\t" << result.error_if()->stable_code.value_or("") << '\t'
              << result.error_if()->feature_id.value_or("") << '\t'
              << result.error_if()->provenance.value_or("") << '\n';
}
