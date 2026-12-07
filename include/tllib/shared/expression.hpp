#pragma once
#include <tllib/shared/decoding.hpp>

namespace tllib::shared {
// Occurrence identity is qualified by the contract and expression. A symbol
// spelling is not an identifier of a scientific object. Domain may be unknown.
struct SymbolOccurrence {
  core::FeatureId feature;
  std::string expression_id, occurrence_id, spelling, role;
  std::optional<std::string> domain;
  ScientificReference source;
  [[nodiscard]] std::string canonical() const {
    wire::Writer w("TLLIB-SYMBOL-OCCURRENCE");
    w.add(feature.str());
    w.add(expression_id);
    w.add(occurrence_id);
    w.add(spelling);
    w.add(role);
    w.optional(domain);
    w.add(source.canonical());
    return std::move(w.data);
  }
};
struct ExpressionArgument {
  std::string role;
  OpaqueValue value;
};
// This is a descriptive record, not a universal AST, parser, predicate or callable.
// Contract-specific consumers validate their own syntax, roles, source IDs and modes.
struct ExpressionEvidence {
  core::FeatureId feature;
  std::string identity, representation;
  OpaqueValue expression;
  std::optional<std::string> domain, codomain;
  std::vector<SymbolOccurrence> occurrences;
  std::vector<ExpressionArgument> arguments;
  Traceability provenance;
  std::vector<UnresolvedItem> unresolved;
};
class ExpressionDescriptor final {
public:
  [[nodiscard]] static Result<ExpressionDescriptor> create(ExpressionEvidence evidence) {
    if (evidence.identity.empty() || evidence.representation.empty() ||
        evidence.expression.validate() || evidence.provenance.validate() ||
        (evidence.domain && evidence.domain->empty()) ||
        (evidence.codomain && evidence.codomain->empty()))
      return invalid("Invalid expression evidence");
    std::set<std::string_view> occurrences;
    for (const auto& symbol : evidence.occurrences) {
      if (symbol.feature != evidence.feature || symbol.expression_id != evidence.identity ||
          symbol.occurrence_id.empty() || symbol.spelling.empty() || symbol.role.empty() ||
          (symbol.domain && symbol.domain->empty()) || symbol.source.validate() ||
          !occurrences.insert(symbol.occurrence_id).second)
        return invalid("Invalid symbol occurrence");
    }
    for (const auto& argument : evidence.arguments)
      if (argument.role.empty() || argument.value.validate())
        return invalid("Invalid expression argument");
    std::set<std::string_view> reservations;
    for (const auto& item : evidence.unresolved)
      if (item.validate() || !reservations.insert(item.unresolved_id).second)
        return invalid("Invalid expression reservation");
    return ExpressionDescriptor(std::move(evidence));
  }
  [[nodiscard]] const ExpressionEvidence& evidence() const& noexcept {
    return evidence_;
  }
  const ExpressionEvidence& evidence() const&& = delete;
  [[nodiscard]] std::string canonical() const {
    wire::Writer w("TLLIB-EXPRESSION-DESCRIPTOR");
    w.add(evidence_.feature.str());
    w.add(evidence_.identity);
    w.add(evidence_.representation);
    w.add(evidence_.expression.canonical());
    w.optional(evidence_.domain);
    w.optional(evidence_.codomain);
    w.sequence(evidence_.occurrences);
    w.add(evidence_.arguments.size());
    for (const auto& a : evidence_.arguments) {
      w.add(a.role);
      w.add(a.value.canonical());
    }
    w.add(evidence_.provenance.canonical());
    w.sequence(evidence_.unresolved);
    return std::move(w.data);
  }
  [[nodiscard]] static Result<ExpressionDescriptor> from_wire(std::string_view bytes);

private:
  explicit ExpressionDescriptor(ExpressionEvidence evidence) : evidence_(std::move(evidence)) {}
  ExpressionEvidence evidence_;
};
inline Result<ExpressionDescriptor> ExpressionDescriptor::from_wire(std::string_view bytes) {
  const auto decoded = wire::decode(bytes, "TLLIB-EXPRESSION-DESCRIPTOR");
  if (!decoded)
    return *decoded.error_if();
  const auto& f = *decoded.value_if();
  if (f.size() < 13)
    return invalid("Truncated expression descriptor");
  auto id = core::FeatureId::parse(f[3]);
  auto expression = wire::read_opaque(f[6]);
  if (!id || !expression)
    return invalid("Invalid expression identity or payload");
  ExpressionEvidence e{std::move(id).take_value(),
                       f[4],
                       f[5],
                       std::move(expression).take_value(),
                       {},
                       {},
                       {},
                       {},
                       {},
                       {}};
  std::size_t pos = 7, count = 0;
  if (!wire::read_optional(f, pos, e.domain) || !wire::read_optional(f, pos, e.codomain) ||
      pos >= f.size() || !wire::parse_count(f[pos++], count) || count > f.size() - pos)
    return invalid("Invalid expression occurrences");
  for (std::size_t i = 0; i < count; ++i) {
    auto fields = wire::decode(f[pos++], "TLLIB-SYMBOL-OCCURRENCE");
    if (!fields)
      return *fields.error_if();
    const auto& sf = *fields.value_if();
    if (sf.size() < 10)
      return invalid("Truncated symbol occurrence");
    auto feature = core::FeatureId::parse(sf[3]);
    if (!feature)
      return *feature.error_if();
    std::size_t p = 8;
    std::optional<std::string> domain;
    if (!wire::read_optional(sf, p, domain) || p + 1 != sf.size())
      return invalid("Invalid symbol domain");
    auto source = wire::read_reference(sf[p]);
    if (!source)
      return *source.error_if();
    e.occurrences.push_back({std::move(feature).take_value(), sf[4], sf[5], sf[6], sf[7],
                             std::move(domain), std::move(source).take_value()});
  }
  if (pos >= f.size() || !wire::parse_count(f[pos++], count) || count > (f.size() - pos) / 2)
    return invalid("Invalid expression arguments");
  for (std::size_t i = 0; i < count; ++i) {
    auto role = f[pos++];
    auto value = wire::read_opaque(f[pos++]);
    if (!value)
      return *value.error_if();
    e.arguments.push_back({std::move(role), std::move(value).take_value()});
  }
  if (pos >= f.size())
    return invalid("Missing expression provenance");
  auto trace = wire::read_traceability(f[pos++]);
  if (!trace)
    return *trace.error_if();
  e.provenance = std::move(trace).take_value();
  if (pos >= f.size() || !wire::parse_count(f[pos++], count) || count != f.size() - pos)
    return invalid("Invalid expression reservations");
  for (std::size_t i = 0; i < count; ++i) {
    auto u = wire::read_unresolved(f[pos++]);
    if (!u)
      return *u.error_if();
    e.unresolved.push_back(std::move(u).take_value());
  }
  auto result = create(std::move(e));
  if (!result || result.value_if()->canonical() != bytes)
    return invalid("Invalid expression descriptor");
  return result;
}
} // namespace tllib::shared
