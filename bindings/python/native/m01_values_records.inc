// Included inside tllib::python_records after the common record codec.
// Structural transport only: the domain factories own all scientific guards.
inline PyObject* construct_values(std::string_view feature, PyObject* request,
                                  ErrorMapper mapper) {
  if (feature == "TLC-FC-09-VALUES-018") {
    if (get<bool>(request, "execute"))
      return mapper(domains::values::detail::unsupported(18));
    const auto order = get<std::size_t>(request, "declared_order");
    const auto matrix = get<std::vector<std::vector<double>>>(request, "matrix");
    std::vector<std::span<const double>> rows;
    for (const auto& row : matrix)
      rows.emplace_back(row);
    const auto result =
        domains::values::validate_systemic_coherence_matrix_structure(order, rows);
    if (!result)
      return mapper(*result.error_if());
    const auto& value = *result.value_if();
    auto out = write(value.descriptor);
    put(out.get(), "accepted", write(value.accepted));
    put(out.get(), "assumption_id", write(value.assumption_id));
    put(out.get(), "canonical", bytes(value.canonical()));
    return out.release();
  }
  using Record = domains::values::ValueSymbolicRecord;
  using Entries = std::vector<shared::SourceEntry>;
  const auto build = [&]() -> core::Result<Record> {
    if (feature == "TLC-FC-09-VALUES-001") {
      return Record::compile_axiomatic_foundation_constraint_ast(
          get<Entries>(request, "statements"),
          get<shared::Traceability>(request, "trace"), get<bool>(request, "execute"));
    }
    if (feature == "TLC-FC-09-VALUES-003") {
      return Record::assemble_admissible_value_dynamics_ast(
          get<Entries>(request, "equations"),
          get<shared::SymbolTable>(request, "symbols"),
          get<shared::Traceability>(request, "trace"), get<bool>(request, "execute"));
    }
    if (feature == "TLC-FC-09-VALUES-004") {
      return Record::assemble_deferred_value_dynamics_ast(
          get<Entries>(request, "equations"),
          get<shared::Traceability>(request, "trace"), get<bool>(request, "execute"));
    }
    if (feature == "TLC-FC-09-VALUES-005") {
      return Record::compile_axiomatic_dynamics_expression(
          get<shared::SourceEntry>(request, "expression"),
          get<shared::Traceability>(request, "trace"), get<bool>(request, "execute"));
    }
    if (feature == "TLC-FC-09-VALUES-006") {
      return Record::assemble_value_transformation_ast(
          get<Entries>(request, "equations"),
          get<shared::SymbolTable>(request, "symbols"),
          get<shared::Traceability>(request, "trace"), get<bool>(request, "execute"));
    }
    if (feature == "TLC-FC-09-VALUES-007") {
      return Record::compile_validity_domain_membership_ast(
          get<shared::SourceEntry>(request, "expression"),
          get<std::vector<std::string>>(request, "tuple_symbols"),
          get<Entries>(request, "predicates"),
          get<shared::Traceability>(request, "trace"), get<bool>(request, "execute"));
    }
    if (feature == "TLC-FC-09-VALUES-008") {
      return Record::compile_fundamental_principle_invariant(
          get<std::optional<shared::OpaqueValue>>(request, "before"),
          get<std::optional<shared::OpaqueValue>>(request, "after"),
          get<shared::SourceEntry>(request, "claim"),
          get<shared::Traceability>(request, "trace"), get<bool>(request, "execute"));
    }
    if (feature == "TLC-FC-09-VALUES-009") {
      return Record::compile_partial_invariance_predicate(
          get<shared::OpaqueValue>(request, "perturbation"),
          get<std::optional<shared::OpaqueValue>>(request, "radius"),
          get<std::optional<shared::SourceEntry>>(request, "claim"),
          get<shared::Traceability>(request, "trace"), get<bool>(request, "execute"));
    }
    if (feature == "TLC-FC-09-VALUES-010") {
      return Record::assemble_essential_property_predicates(
          get<Entries>(request, "claims"),
          get<shared::Traceability>(request, "trace"), get<bool>(request, "execute"));
    }
    if (feature == "TLC-FC-09-VALUES-011") {
      return Record::declare_quantitative_measure_catalog(
          get<Entries>(request, "declarations"),
          get<shared::Traceability>(request, "trace"), get<bool>(request, "execute"));
    }
    if (feature == "TLC-FC-09-VALUES-012") {
      return Record::declare_value_space_structure(
          get<Entries>(request, "spaces"),
          get<Entries>(request, "edges"),
          get<shared::Traceability>(request, "trace"), get<bool>(request, "execute"));
    }
    if (feature == "TLC-FC-09-VALUES-013") {
      return Record::bind_value_function_operator_descriptors(
          get<Entries>(request, "descriptors"),
          get<shared::Traceability>(request, "trace"), get<bool>(request, "execute"));
    }
    return core::Error{core::ErrorCode::unavailable_capability,
                       "Unsupported structural Values consumer",
                       std::string(feature),
                       std::string(generated::specs_commit),
                       {},
                       "STRUCTURAL_CONSUMER_UNAVAILABLE"};
  };
  auto result = build();
  if (!result)
    return mapper(*result.error_if());
  const auto& record = *result.value_if();
  auto out = write(record.metadata());
  const auto entries = record.entries();
  auto items = own(PyTuple_New(static_cast<Py_ssize_t>(entries.size())));
  for (std::size_t i = 0; i < entries.size(); ++i)
    if (PyTuple_SetItem(items.get(), static_cast<Py_ssize_t>(i),
                        write(entries[i]).release()) < 0)
      throw PythonFailure{};
  put(out.get(), "entries", std::move(items));
  put(out.get(), "symbols", write(record.symbols()));
  put(out.get(), "canonical", bytes(record.canonical()));
  return out.release();
}
