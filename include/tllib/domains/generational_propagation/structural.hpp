#pragma once
#include <tllib/shared/preserved_evidence.hpp>
namespace tllib::domains::generational_propagation {
inline constexpr std::string_view science_path =
    "maths/29-generational-propagation/generational-propagation.md";
inline constexpr std::string_view dynamics_expression =
    "dx_v/dt = eta sum_{u in N(v)} w_uv(x_u-x_v) + xi(v)(x_M(v)-x_v) + sigma dW_v(t) + tau V dot "
    "grad(E) dot x_v";
inline constexpr std::string_view variation_expression = "sigma dW_v(t)";
inline constexpr std::string_view replication_expression =
    R"(Q_{\text{rép}}(t)=\frac1{|\mathcal N_{\text{inv}}|}
\sum_{x\in\mathcal N_{\text{inv}}}\omega_x
\left(1-\frac{\delta_x(t)}{\delta_x^{\max}}\right)e^{-\lambda t}.)";
inline constexpr std::string_view erosion_expression = "||M_n-M_0|| approx ||M_0||(1-exp(-n d))";
// Verbatim finalized source forms; the legacy display strings remain available.
inline constexpr std::string_view dynamics_source_form =
    R"TL(\frac{dx_v}{dt}=\eta\sum_{u\in N(v)}w_{uv}(x_u-x_v)
+\xi(v)(x_{\mathcal M(v)}-x_v)+\sigma dW_v(t)
+\tau\mathcal V\cdot\nabla\mathcal E\cdot x_v.)TL";
inline constexpr std::string_view replication_source_form =
    R"TL(Q_{\text{rép}}(t)=\frac1{|\mathcal N_{\text{inv}}|}
\sum_{x\in\mathcal N_{\text{inv}}}\omega_x
\left(1-\frac{\delta_x(t)}{\delta_x^{\max}}\right)e^{-\lambda t}.)TL";
inline constexpr std::string_view erosion_source_form =
    R"TL(\|\mathbf M_n-\mathbf M_0\|
\approx\|\mathbf M_0\|(1-e^{-nd}),)TL";
namespace detail {
inline std::string feature(unsigned n) {
  return shared::detail::padded_id("TLC-FC-29-GENERATIONAL-PROPAGATION-", n);
}
inline auto paths(unsigned n) {
  auto id = feature(n);
  auto p = shared::detail::standard_paths("generational-propagation", id, science_path,
                                          "ir/" + id + "/ir.candidate.json",
                                          "registry/test-plans/" + id + "/test-plan.yaml");
  p[7] = {"registry/domain-progress/generational-propagation/feature-dependencies.yaml"};
  return p;
}
inline std::vector<std::string> unresolved(unsigned n) {
  switch (n) {
  case 3:
    return {"TLC-UR-GENPROP-003", "TLC-UR-GENPROP-004", "TLC-UR-GENPROP-005"};
  case 4:
    return {"TLC-UR-GENPROP-004"};
  case 8:
    return {"TLC-UR-GENPROP-006"};
  case 12:
    return {"TLC-UR-GENPROP-011"};
  case 13:
    return {"TLC-UR-GENPROP-012"};
  default:
    return {};
  }
}
inline shared::Error error(unsigned n, std::string code, std::string message,
                           core::ErrorCode kind = core::ErrorCode::invalid_argument) {
  return shared::source_record_error(feature(n), std::move(code), std::move(message), kind);
}
} // namespace detail
// Provider values are supplied as opaque data. This class never differentiates,
// samples, integrates or approximates a TL state.
class GenerationalDescriptor final {
public:
  [[nodiscard]] static core::Result<GenerationalDescriptor>
  expose_generational_dynamics_descriptor(shared::OpaqueValue expression, shared::Traceability t,
                                          bool execute = false) {
    if (execute)
      return detail::error(3, "ScientificBoundaryViolation", "DynamicsExecutionUnavailable",
                           core::ErrorCode::unavailable_capability);
    if (expression.validate() || expression.source_reference.source_path != science_path ||
        (expression.payload != dynamics_expression && expression.payload != dynamics_source_form))
      return detail::error(3, "ScientificBoundaryViolation",
                           "Exact mixed derivative and Brownian source expression required");
    return create(3, {{"source_expression", std::move(expression)}}, std::move(t));
  }
  [[nodiscard]] static core::Result<GenerationalDescriptor> expose_stochastic_provider_boundary(
      shared::OpaqueValue sigma, std::optional<shared::OpaqueValue> increment,
      shared::Traceability t, bool require_increment = false, bool generate = false) {
    if (generate)
      return detail::error(4, "ScientificBoundaryViolation",
                           "Internal randomness or solver forbidden",
                           core::ErrorCode::unavailable_capability);
    if (require_increment && !increment)
      return detail::error(4, "BrownianIncrementUnavailable", "No supplied Brownian increment",
                           core::ErrorCode::unavailable_capability);
    std::map<std::string, shared::OpaqueValue> values{{"sigma", std::move(sigma)}};
    if (increment)
      values.emplace("dW_v_t", std::move(*increment));
    return create(4, std::move(values), std::move(t));
  }
  [[nodiscard]] static core::Result<GenerationalDescriptor>
  guard_dJdx_identity(std::optional<shared::OpaqueValue> derivative, shared::Traceability t,
                      bool numeric_requested = false) {
    if (numeric_requested && !derivative)
      return detail::error(8, "DJdxProviderUnavailable",
                           "dJdxProviderUnavailable: external derivative value required",
                           core::ErrorCode::unavailable_capability);
    if (derivative && derivative->source_reference.source_path.starts_with("maths/28-"))
      return detail::error(8, "DJdxProviderUnavailable", "No identity with domain 28",
                           core::ErrorCode::unavailable_capability);
    std::map<std::string, shared::OpaqueValue> values;
    if (derivative)
      values.emplace("dJdx", std::move(*derivative));
    return create(8, std::move(values), std::move(t));
  }
  [[nodiscard]] static core::Result<GenerationalDescriptor>
  preserve_replication_time_decay(shared::OpaqueValue expression, shared::Traceability t) {
    if (expression.validate() || expression.source_reference.source_path != science_path ||
        (expression.payload != replication_expression &&
         expression.payload != replication_source_form))
      return detail::error(12, "ScientificBoundaryViolation",
                           "Source expression and exp(-lambda t) must remain exact");
    return create(12, {{"replication_expression", std::move(expression)}}, std::move(t));
  }
  [[nodiscard]] static core::Result<GenerationalDescriptor>
  expose_message_erosion_approximation(std::map<std::string, shared::OpaqueValue> operands,
                                       shared::Traceability t, bool promote_to_equality = false) {
    if (promote_to_equality)
      return detail::error(13, "ScientificBoundaryViolation",
                           "Approximation cannot be promoted to equality",
                           core::ErrorCode::unavailable_capability);
    for (const auto& [k, v] : operands)
      if (k != "M_0_norm" && k != "n" && k != "d")
        return detail::error(13, "ScientificBoundaryViolation", "Unexpected erosion operand");
    return create(13, std::move(operands), std::move(t));
  }
  [[nodiscard]] std::string_view expression() const noexcept {
    switch (n_) {
    case 3:
      return dynamics_expression;
    case 4:
      return variation_expression;
    case 8:
      return "dJ/dx is source-local, undefined, external-provider-required, and not identified "
             "with domain-28 J";
    case 12:
      return replication_expression;
    default:
      return erosion_expression;
    }
  }
  // Source notation is not a solver input or a normalized algebraic expression.
  [[nodiscard]] std::string_view source_form() const noexcept {
    switch (n_) {
    case 3:
      return dynamics_source_form;
    case 4:
      return R"(\sigma dW_v(t))";
    case 12:
      return replication_source_form;
    case 13:
      return erosion_source_form;
    default:
      return {};
    }
  }
  [[nodiscard]] std::vector<std::string> unresolved() const {
    return detail::unresolved(n_);
  }
  [[nodiscard]] std::vector<unsigned> scientific_dependencies() const {
    return n_ == 12 ? std::vector<unsigned>{4} : std::vector<unsigned>{};
  }
  [[nodiscard]] static constexpr bool executable() noexcept {
    return false;
  }
  [[nodiscard]] const std::map<std::string, shared::OpaqueValue>& supplied() const& noexcept {
    return values_;
  }
  const std::map<std::string, shared::OpaqueValue>& supplied() const&& = delete;
  [[nodiscard]] const shared::Traceability& provenance() const& noexcept {
    return trace_;
  }
  const shared::Traceability& provenance() const&& = delete;
  [[nodiscard]] std::string canonical() const {
    shared::wire::Writer w(detail::feature(n_));
    w.add(expression());
    shared::detail::write_strings(w, unresolved());
    w.add(values_.size());
    for (const auto& [k, v] : values_) {
      w.add(k);
      w.add(v.canonical());
    }
    w.add(trace_.canonical());
    return std::move(w.data);
  }
  [[nodiscard]] static core::Result<GenerationalDescriptor> from_wire(std::string_view bytes,
                                                                      unsigned n) {
    auto id = detail::feature(n);
    auto d = shared::wire::decode(bytes, id);
    if (!d)
      return *d.error_if();
    shared::detail::EvidenceReader r{*d.value_if()};
    std::string expression;
    std::vector<std::string> unresolved;
    std::size_t count = 0;
    std::map<std::string, shared::OpaqueValue> values;
    shared::Traceability t;
    if (!r.string(expression) || !r.strings(unresolved) || !r.count(count) ||
        count > (r.fields.size() - r.pos) / 2)
      return core::invalid("Malformed generation descriptor");
    for (std::size_t i = 0; i < count; ++i) {
      std::string k, v;
      if (!r.string(k) || !r.string(v))
        return core::invalid("Truncated provider value");
      auto value = shared::wire::read_opaque(v);
      if (!value || !values.emplace(std::move(k), std::move(value).take_value()).second)
        return core::invalid("Malformed provider value");
    }
    if (!r.trace(t) || !r.done())
      return core::invalid("Malformed traceability");
    auto validate = [&]() -> core::Result<GenerationalDescriptor> {
      if (n == 3 && values.size() == 1 && values.contains("source_expression"))
        return expose_generational_dynamics_descriptor(values.at("source_expression"), t);
      if (n == 4 && values.contains("sigma") &&
          values.size() == (values.contains("dW_v_t") ? 2u : 1u))
        return expose_stochastic_provider_boundary(
            values.at("sigma"),
            values.contains("dW_v_t") ? std::optional<shared::OpaqueValue>(values.at("dW_v_t"))
                                      : std::nullopt,
            t);
      if (n == 8 && (values.empty() || (values.size() == 1 && values.contains("dJdx"))))
        return guard_dJdx_identity(
            values.empty() ? std::nullopt : std::optional<shared::OpaqueValue>(values.at("dJdx")),
            t);
      if (n == 12 && values.size() == 1 && values.contains("replication_expression"))
        return preserve_replication_time_decay(values.at("replication_expression"), t);
      if (n == 13)
        return expose_message_erosion_approximation(values, t);
      return core::invalid("Invalid generation descriptor roles");
    };
    return shared::detail::verify_roundtrip(validate(), bytes);
  }

private:
  GenerationalDescriptor(unsigned n, std::map<std::string, shared::OpaqueValue> v,
                         shared::Traceability t)
      : n_(n), values_(std::move(v)), trace_(std::move(t)) {}
  static core::Result<GenerationalDescriptor>
  create(unsigned n, std::map<std::string, shared::OpaqueValue> v, shared::Traceability t) {
    if (!shared::detail::trace_paths(t, detail::paths(n)))
      return detail::error(n, "ScientificBoundaryViolation", "Incomplete source trace");
    for (const auto& [key, value] : v)
      if (key.empty() || value.validate())
        return detail::error(n, "ScientificBoundaryViolation", "Invalid opaque provider value");
    return GenerationalDescriptor(n, std::move(v), std::move(t));
  }
  unsigned n_;
  std::map<std::string, shared::OpaqueValue> values_;
  shared::Traceability trace_;
};
} // namespace tllib::domains::generational_propagation
