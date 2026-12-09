#pragma once
#include <span>
#include <tllib/shared/expression.hpp>

namespace tllib::shared {
// A named source entry is a preservation carrier, not a scientific instance.
// Its identity/role are supplied or prescribed by a specific contract.
struct SourceEntry {
  std::string identity, role, source_object, source_relation;
  OpaqueValue value;
  std::vector<std::string> symbol_references;
  std::optional<std::string> classification;
  [[nodiscard]] std::string canonical() const {
    wire::Writer w("TLLIB-SOURCE-ENTRY");
    w.add(identity);
    w.add(role);
    w.add(source_object);
    w.add(source_relation);
    w.add(value.canonical());
    w.add(symbol_references.size());
    for (const auto& s : symbol_references)
      w.add(s);
    w.optional(classification);
    return std::move(w.data);
  }
};
using SymbolTable = std::map<std::string, OpaqueValue>;
inline bool valid_source_entry(const SourceEntry& e, std::string_view path) {
  return !e.identity.empty() && !e.role.empty() && !e.source_object.empty() &&
         !e.source_relation.empty() && !e.value.validate() &&
         e.value.source_reference.source_path == path &&
         e.value.source_reference.object_id == std::optional<std::string>(e.source_object);
}
inline bool symbols_bound(const SourceEntry& entry, const SymbolTable& symbols) {
  return std::all_of(entry.symbol_references.begin(), entry.symbol_references.end(),
                     [&](const auto& id) {
                       auto i = symbols.find(id);
                       return !id.empty() && i != symbols.end() && !i->second.validate();
                     });
}
// Metadata is provided by the domain contract, never by an execution engine.
struct SourceRecordMetadata {
  std::string feature_id, representation;
  std::vector<std::string> unresolved;
  std::string assumption_id;
  Traceability provenance;
  [[nodiscard]] std::string canonical() const {
    wire::Writer w("TLLIB-SOURCE-RECORD-METADATA");
    w.add(feature_id);
    w.add(representation);
    w.add(unresolved.size());
    for (const auto& u : unresolved)
      w.add(u);
    w.add(assumption_id);
    w.add(provenance.canonical());
    return std::move(w.data);
  }
};
inline core::Error
source_record_error(std::string_view id, std::string code, std::string message,
                    core::ErrorCode category = core::ErrorCode::invalid_argument) {
  return {category,
          std::move(message),
          std::string(id),
          {},
          {{"public_result", "no_partial_result"},
           {"failure_atomicity", "no_observable_partial_result"}},
          std::move(code)};
}
// Common internal transport for validated domain records. No public universal
// builder or evaluator. Each domain's named constructor enforces its contract.
namespace detail {
inline std::string canonical_source_record(const SourceRecordMetadata& metadata,
                                           std::span<const SourceEntry> entries,
                                           const SymbolTable& symbols = {}) {
  wire::Writer w(metadata.feature_id);
  w.add(metadata.canonical());
  w.add(entries.size());
  for (const auto& e : entries)
    w.add(e.canonical());
  w.add(symbols.size());
  for (const auto& [key, value] : symbols) {
    w.add(key);
    w.add(value.canonical());
  }
  return std::move(w.data);
}
inline Result<SourceEntry> read_source_entry(std::string_view bytes) {
  auto decoded = wire::decode(bytes, "TLLIB-SOURCE-ENTRY");
  if (!decoded)
    return *decoded.error_if();
  const auto& f = *decoded.value_if();
  std::size_t pos = 9, count = 0;
  if (f.size() < 10 || !wire::parse_count(f[8], count) || count > f.size() - pos)
    return invalid("Invalid source entry");
  auto value = wire::read_opaque(f[7]);
  if (!value)
    return *value.error_if();
  SourceEntry e{f[3], f[4], f[5], f[6], std::move(value).take_value(), {}, {}};
  for (std::size_t i = 0; i < count; ++i)
    e.symbol_references.push_back(f[pos++]);
  if (!wire::read_optional(f, pos, e.classification) || pos != f.size() || e.canonical() != bytes)
    return invalid("Invalid source entry");
  return e;
}
struct DecodedSourceRecord {
  std::vector<SourceEntry> entries;
  SymbolTable symbols;
  Traceability provenance;
};
inline Result<Traceability> read_source_metadata(std::string_view bytes,
                                                 std::string_view feature_id) {
  auto decoded = wire::decode(bytes, "TLLIB-SOURCE-RECORD-METADATA");
  if (!decoded)
    return *decoded.error_if();
  const auto& f = *decoded.value_if();
  std::size_t count = 0;
  if (f.size() < 8 || f[3] != feature_id || !wire::parse_count(f[5], count) ||
      count != f.size() - 8)
    return invalid("Invalid source record metadata");
  // The caller regenerates metadata from the contract and checks exact bytes.
  return wire::read_traceability(f.back());
}
inline Result<DecodedSourceRecord> read_source_record(std::string_view bytes,
                                                      std::string_view feature_id) {
  auto decoded = wire::decode(bytes, feature_id);
  if (!decoded)
    return *decoded.error_if();
  const auto& f = *decoded.value_if();
  std::size_t pos = 5, count = 0;
  if (f.size() < 6 || !wire::parse_count(f[4], count) || count > f.size() - pos)
    return invalid("Invalid source record size");
  auto trace = read_source_metadata(f[3], feature_id);
  if (!trace)
    return *trace.error_if();
  DecodedSourceRecord record{{}, {}, std::move(trace).take_value()};
  for (std::size_t i = 0; i < count; ++i) {
    auto e = read_source_entry(f[pos++]);
    if (!e)
      return *e.error_if();
    record.entries.push_back(std::move(e).take_value());
  }
  if (pos >= f.size() || !wire::parse_count(f[pos++], count) || count > (f.size() - pos) / 2 ||
      2 * count != f.size() - pos)
    return invalid("Invalid symbol table size");
  for (std::size_t i = 0; i < count; ++i) {
    auto key = f[pos++];
    auto value = wire::read_opaque(f[pos++]);
    if (!value)
      return *value.error_if();
    if (!record.symbols.emplace(std::move(key), std::move(value).take_value()).second)
      return invalid("Repeated symbol key");
  }
  return record;
}
template <class Record>
Result<Record> verify_roundtrip(Result<Record> result, std::string_view bytes) {
  if (!result)
    return *result.error_if();
  if (result.value_if()->canonical() != bytes)
    return invalid("Source record changed in transport");
  return result;
}

} // namespace detail
} // namespace tllib::shared
