#pragma once
#include <tllib/shared/source_record.hpp>

namespace tllib::shared::detail {
// Engineering transport only. Domain constructors decide admissible evidence.
inline bool trace_paths(const Traceability& trace,
                        const std::array<std::vector<std::string>, 8>& paths) {
  if (trace.validate())
    return false;
  for (std::size_t i = 0; i < paths.size(); ++i) {
    if (trace.categories[i].size() != paths[i].size())
      return false;
    for (std::size_t j = 0; j < paths[i].size(); ++j)
      if (trace.categories[i][j].source_path != paths[i][j])
        return false;
  }
  return true;
}
inline bool unresolved_ids(const std::vector<UnresolvedItem>& items,
                           const std::vector<std::string>& ids) {
  if (items.size() != ids.size())
    return false;
  for (std::size_t i = 0; i < ids.size(); ++i)
    if (items[i].validate() || items[i].unresolved_id != ids[i] ||
        items[i].status != UnresolvedStatus::preserved_unresolved)
      return false;
  return true;
}
inline bool opaque_valid(const std::vector<OpaqueValue>& values) {
  return std::none_of(values.begin(), values.end(),
                      [](const auto& v) { return v.validate().has_value(); });
}
inline void write_strings(wire::Writer& w, const std::vector<std::string>& v) {
  w.add(v.size());
  for (const auto& s : v)
    w.add(s);
}
struct EvidenceReader {
  const std::vector<std::string>& fields;
  std::size_t pos{3};
  bool string(std::string& result) {
    if (pos >= fields.size())
      return false;
    result = fields[pos++];
    return true;
  }
  bool count(std::size_t& n) {
    return pos < fields.size() && wire::parse_count(fields[pos++], n) && n <= fields.size() - pos;
  }
  bool strings(std::vector<std::string>& v) {
    std::size_t n = 0;
    if (!count(n))
      return false;
    for (std::size_t i = 0; i < n; ++i)
      v.push_back(fields[pos++]);
    return true;
  }
  template <class T, class Decoder> bool sequence(std::vector<T>& v, Decoder decode) {
    std::size_t n = 0;
    if (!count(n))
      return false;
    for (std::size_t i = 0; i < n; ++i) {
      auto r = decode(fields[pos++]);
      if (!r)
        return false;
      v.push_back(std::move(r).take_value());
    }
    return true;
  }
  bool trace(Traceability& t) {
    if (pos >= fields.size())
      return false;
    auto r = wire::read_traceability(fields[pos++]);
    if (!r)
      return false;
    t = std::move(r).take_value();
    return true;
  }
  [[nodiscard]] bool done() const noexcept {
    return pos == fields.size();
  }
};
inline std::string padded_id(std::string_view prefix, unsigned n) {
  return std::string(prefix) + (n < 10 ? "00" : n < 100 ? "0" : "") + std::to_string(n);
}
inline std::array<std::vector<std::string>, 8>
standard_paths(std::string_view domain, std::string_view id, std::string_view science,
               std::string_view ir_path, std::string_view test_path) {
  std::string d(domain), f(id);
  return {{{std::string(science)},
           {"registry/math-contracts/" + f + "/contract.yaml"},
           {std::string(ir_path)},
           {"registry/optimized-ir/" + d + "/" + f + "/ir.yaml"},
           {"registry/algorithms/" + d + "/" + f + "/algorithm.yaml"},
           {std::string(test_path)},
           {"registry/oracles/" + d + "/" + f + "/oracle.yaml"},
           {"registry/domain-finalization/" + d + "/feature-status.yaml"}}};
}
} // namespace tllib::shared::detail
