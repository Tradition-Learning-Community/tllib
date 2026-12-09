#pragma once
#include <tllib/shared/preserved_evidence.hpp>
namespace tllib::domains::expansion {
inline constexpr std::string_view science_path = "maths/30-expansion/expansion.md";
inline constexpr std::string_view
    base_contagion = "∂rho/∂t = D∇²rho + gamma*rho*Phi(r,t) - mu*rho.",
    resistance_contagion =
        "∂rho/∂t = D∇²rho + gamma*rho*Phi*(1-rho/rho_max) - mu*rho - beta*R_resistance*rho.";
// Exact source notation is kept distinct from the existing readable display.
inline constexpr std::string_view base_source_form =
    R"TL(\frac{\partial\rho}{\partial t}=D\nabla^2\rho
+\gamma\rho\Phi(\mathbf r,t)-\mu\rho,)TL";
inline constexpr std::string_view resistance_source_form =
    R"TL(\frac{\partial\rho}{\partial t}=D\nabla^2\rho
+\gamma\rho\Phi\left(1-\frac\rho{\rho_{\max}}\right)
-\mu\rho-\beta R\rho,)TL";
struct SourceExpression {
  std::string expression;
  shared::ScientificReference source;
  std::string source_form{};
};
namespace detail {
inline std::string feature(unsigned n) {
  return shared::detail::padded_id("TLC-FC-30-EXPANSION-", n);
}
inline auto paths(unsigned n) {
  auto id = feature(n);
  auto p = shared::detail::standard_paths("expansion", id, science_path,
                                          "ir/" + id + "/ir.candidate.json",
                                          "registry/test-plans/" + id + "/test-plan.yaml");
  p[7] = {"registry/domain-progress/expansion/feature-dependencies.yaml"};
  return p;
}
inline std::vector<std::string> unresolved(unsigned n) {
  switch (n) {
  case 3:
    return {"TLC-UR-EXP-003"};
  case 13:
    return {"TLC-UR-EXP-003", "TLC-UR-EXP-013"};
  case 15:
    return {"TLC-UR-EXP-014"};
  case 16:
    return {"TLC-UR-EXP-013"};
  default:
    return {};
  }
}
inline std::string code(unsigned n) {
  switch (n) {
  case 3:
    return "SpatialContagionExecutionUnavailable";
  case 13:
    return "ResistanceContagionExecutionUnavailable";
  case 15:
    return "ResistanceRNamespaceAmbiguous";
  default:
    return "ContagionModelRegimeUnavailable";
  }
}
inline SourceExpression source_expression(bool resistance) {
  return {std::string(resistance ? resistance_contagion : base_contagion),
          {std::string(science_path),
           {},
           resistance ? "4. Résistance et greffe culturelle" : "2. Contagion spatiale",
           {},
           {},
           resistance ? shared::LineRange{67, 69} : shared::LineRange{14, 15}},
          std::string(resistance ? resistance_source_form : base_source_form)};
}
} // namespace detail
// The two R occurrences carry distinct source-local meanings; they are not
// interchangeable identifiers or values. This is not a numerical comparator.
struct RNamespace {
  std::string spelling, meaning;
  shared::ScientificReference source;
};
class ExpansionDescriptor final {
public:
  [[nodiscard]] static core::Result<ExpansionDescriptor>
  handle_expansion_003(shared::Traceability t, bool execute = false) {
    return create(3, std::move(t), execute);
  }
  [[nodiscard]] static core::Result<ExpansionDescriptor>
  handle_expansion_013(shared::Traceability t, bool execute = false) {
    return create(13, std::move(t), execute);
  }
  [[nodiscard]] static core::Result<ExpansionDescriptor>
  handle_expansion_015(shared::Traceability t, bool alias_compare_or_substitute = false) {
    return create(15, std::move(t), alias_compare_or_substitute);
  }
  [[nodiscard]] static core::Result<ExpansionDescriptor>
  handle_expansion_016(shared::Traceability t, bool select_regime = false) {
    return create(16, std::move(t), select_regime);
  }
  [[nodiscard]] std::vector<SourceExpression> equations() const {
    if (n_ == 3)
      return {detail::source_expression(false)};
    if (n_ == 13)
      return {detail::source_expression(true)};
    if (n_ == 16)
      return {detail::source_expression(false), detail::source_expression(true)};
    return {};
  }
  [[nodiscard]] std::vector<RNamespace> r_namespaces() const {
    if (n_ != 15)
      return {};
    return {{"R",
             "generational reproduction",
             {"maths/29-generational-propagation/generational-propagation.md",
              {},
              "5. Taux de reproduction",
              {},
              {},
              shared::LineRange{113, 115}}},
            {"R_resistance",
             "source-local resistance sum",
             {std::string(science_path),
              {},
              "4. Résistance et greffe culturelle",
              {},
              {},
              shared::LineRange{73, 73}}}};
  }
  [[nodiscard]] std::vector<unsigned> scientific_dependencies() const {
    return n_ == 15 ? std::vector<unsigned>{29} : std::vector<unsigned>{};
  }
  [[nodiscard]] std::vector<std::string> unresolved() const {
    return detail::unresolved(n_);
  }
  [[nodiscard]] static constexpr bool executable() noexcept {
    return false;
  }
  [[nodiscard]] const shared::Traceability& provenance() const& noexcept {
    return trace_;
  }
  const shared::Traceability& provenance() const&& = delete;
  [[nodiscard]] std::string canonical() const {
    shared::wire::Writer w(detail::feature(n_));
    w.add(trace_.canonical());
    shared::detail::write_strings(w, unresolved());
    auto eq = equations();
    w.add(eq.size());
    for (const auto& e : eq) {
      w.add(e.expression);
      w.add(e.source.canonical());
    }
    auto ns = r_namespaces();
    w.add(ns.size());
    for (const auto& e : ns) {
      w.add(e.spelling);
      w.add(e.meaning);
      w.add(e.source.canonical());
    }
    return std::move(w.data);
  }
  [[nodiscard]] static core::Result<ExpansionDescriptor> from_wire(std::string_view bytes,
                                                                   unsigned n) {
    auto id = detail::feature(n);
    auto d = shared::wire::decode(bytes, id);
    if (!d)
      return *d.error_if();
    shared::detail::EvidenceReader r{*d.value_if()};
    shared::Traceability t;
    if (!r.trace(t))
      return core::invalid("Missing expansion trace");
    return shared::detail::verify_roundtrip(create(n, std::move(t), false), bytes);
  }

private:
  ExpansionDescriptor(unsigned n, shared::Traceability t) : n_(n), trace_(std::move(t)) {}
  static core::Result<ExpansionDescriptor> create(unsigned n, shared::Traceability t,
                                                  bool forbidden) {
    if (n != 3 && n != 13 && n != 15 && n != 16)
      return core::invalid("Unknown structural expansion feature");
    if (forbidden || !shared::detail::trace_paths(t, detail::paths(n)))
      return shared::source_record_error(detail::feature(n), detail::code(n),
                                         "Source boundary unavailable; no scientific completion",
                                         core::ErrorCode::unavailable_capability);
    return ExpansionDescriptor(n, std::move(t));
  }
  unsigned n_;
  shared::Traceability trace_;
};
} // namespace tllib::domains::expansion
