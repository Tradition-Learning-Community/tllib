#pragma once
#include <tllib/shared/preserved_evidence.hpp>
namespace tllib::shared {
// A transport record for the cited source object, not an additional TL object.
struct OpaqueObjectEvidence {
  std::string object_id;
  OpaqueValue payload;
  std::vector<OpaqueValue> symbols;
  [[nodiscard]] std::string canonical() const {
    wire::Writer w("TLLIB-OPAQUE-OBJECT-EVIDENCE");
    w.add(object_id);
    w.add(payload.canonical());
    w.sequence(symbols);
    return std::move(w.data);
  }
};
namespace detail {
inline Result<OpaqueObjectEvidence> read_object_evidence(std::string_view bytes) {
  auto d = wire::decode(bytes, "TLLIB-OPAQUE-OBJECT-EVIDENCE");
  if (!d)
    return *d.error_if();
  EvidenceReader r{*d.value_if()};
  OpaqueObjectEvidence e;
  std::string value;
  if (!r.string(e.object_id) || !r.string(value))
    return invalid("Truncated object evidence");
  auto v = wire::read_opaque(value);
  if (!v)
    return *v.error_if();
  e.payload = std::move(v).take_value();
  if (!r.sequence(e.symbols, wire::read_opaque) || !r.done() || e.canonical() != bytes)
    return invalid("Malformed object evidence");
  return e;
}
// The caller selects exact authoritative references and an order policy. No
// scientific evaluation, equation parser or generic domain dispatch is provided.
inline Result<std::vector<OpaqueObjectEvidence>>
order_objects(std::string_view feature, std::vector<OpaqueObjectEvidence> entries,
              const std::vector<ScientificReference>& expected, bool ordered) {
  auto err = [&](std::string code, std::string message) {
    return source_record_error(feature, std::move(code), std::move(message));
  };
  std::map<std::string, std::size_t> index;
  for (std::size_t i = 0; i < entries.size(); ++i) {
    const auto& e = entries[i];
    if (!index.emplace(e.object_id, i).second)
      return err(ordered ? "UnexpectedCoveredObject" : "DuplicateCoveredObject",
                 "Duplicate source object");
    if (std::none_of(expected.begin(), expected.end(),
                     [&](const auto& v) { return v.object_id == e.object_id; }))
      return err(ordered ? "UnexpectedCoveredObject" : "MissingCoveredObject",
                 "Unexpected source object");
  }
  if (entries.size() != expected.size())
    return err("MissingCoveredObject", "Incomplete exact object population");
  std::vector<OpaqueObjectEvidence> output;
  output.reserve(expected.size());
  for (std::size_t i = 0; i < expected.size(); ++i) {
    auto found = index.find(*expected[i].object_id);
    if (found == index.end())
      return err("MissingCoveredObject", "Missing source object");
    if (ordered && found->second != i)
      return err("ObjectOrderMismatch", "Contract order differs");
    auto& e = entries[found->second];
    if (e.payload.validate() || e.payload.source_reference != expected[i] ||
        !opaque_valid(e.symbols))
      return err("MissingSourceReference", "Incomplete source evidence");
    output.push_back(std::move(e));
  }
  return output;
}
} // namespace detail
} // namespace tllib::shared
