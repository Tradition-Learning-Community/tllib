#pragma once
#ifdef TLLIB_M01_SPEC_ROOT
#include <algorithm>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <iterator>
#include <string>
#include <string_view>
#include <tllib/shared/source_record.hpp>
#include <vector>

namespace tllib::test {
struct PinnedArtifactChain {
  std::vector<std::string> paths;
  std::vector<std::string> bytes;
};
inline void require_tokens(const std::string& text,
                           std::initializer_list<std::string_view> tokens) {
  for (auto token : tokens)
    assert(text.find(token) != std::string::npos);
}
inline std::string without_ascii_whitespace(std::string text) {
  text.erase(std::remove_if(text.begin(), text.end(),
                            [](char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }),
             text.end());
  return text;
}
inline PinnedArtifactChain read_pinned_chain(std::string feature, std::string domain,
                                             const shared::Traceability& trace) {
  const bool prototype = domain == "huit-dimensions" || domain == "invariants";
  PinnedArtifactChain result;
  result.paths = {"registry/math-contracts/" + feature + "/contract.yaml",
                  prototype ? "ir/" + feature + "/ir.prototype.json"
                            : "registry/ir/" + feature + "/ir.yaml",
                  "registry/optimized-ir/" + domain + "/" + feature + "/ir.yaml",
                  "registry/algorithms/" + domain + "/" + feature + "/algorithm.yaml",
                  prototype ? "ir/" + feature + "/test-plan.yaml"
                            : "registry/test-plans/" + feature + "/test-plan.yaml",
                  "registry/oracles/" + domain + "/" + feature + "/oracle.yaml"};
  if (domain == "community")
    result.paths.push_back("ir/" + feature + "/ir.candidate.json");
  for (const auto& path : result.paths) {
    bool found = false;
    for (const auto& category : trace.categories)
      for (const auto& ref : category)
        found = found || ref.source_path == path;
    assert(found);
    std::ifstream input(std::filesystem::path(TLLIB_M01_SPEC_ROOT) / path, std::ios::binary);
    assert(input.is_open());
    result.bytes.emplace_back(std::istreambuf_iterator<char>(input),
                              std::istreambuf_iterator<char>());
    assert(!result.bytes.back().empty());
    require_tokens(result.bytes.back(), {feature});
  }
  require_tokens(result.bytes[2],
                 {result.paths[0], result.paths[1], result.paths[3], result.paths[5]});
  require_tokens(result.bytes[3], {result.paths[2]});
  require_tokens(result.bytes[5], {result.paths[2], result.paths[3], result.paths[4]});
  return result;
}
} // namespace tllib::test
#endif
