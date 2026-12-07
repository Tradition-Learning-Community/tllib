// Structural transport for native Dynamics records; no evaluation here.
inline Object write_entries(std::span<const shared::SourceEntry> entries) {
  auto items = own(PyTuple_New(static_cast<Py_ssize_t>(entries.size())));
  for (std::size_t i = 0; i < entries.size(); ++i)
    if (PyTuple_SetItem(items.get(), static_cast<Py_ssize_t>(i),
                        write(entries[i]).release()) < 0)
      throw PythonFailure{};
  return items;
}
template <class R, class Extract>
PyObject* dynamics_outcome(core::Result<R> result, ErrorMapper mapper, Extract extract) {
  if (!result)
    return mapper(*result.error_if());
  const auto& record = *result.value_if();
  auto out = write(record.metadata());
  extract(out.get(), record);
  put(out.get(), "canonical", bytes(record.canonical()));
  return out.release();
}
inline PyObject* construct_dynamics(std::string_view feature, PyObject* request,
                                    ErrorMapper mapper) {
  namespace d = domains::dynamics;
  using Entry = shared::SourceEntry;
  using Entries = std::vector<Entry>;
  using Symbols = shared::SymbolTable;
  using Trace = shared::Traceability;
  if (feature == "TLC-FC-05-DYNAMICS-001")
    return dynamics_outcome(
        d::UnevaluatedPredicateSet::create(
            get<Entry>(request, "community_state"),
            get<Entries>(request, "bounds"),
            get<Trace>(request, "trace"),
            get<bool>(request, "execute")),
        mapper, [](PyObject* out, const auto& r) {
          put(out, "community_state", write(r.community_state()));
          put(out, "bounds", write_entries(r.bounds()));
        });
  if (feature == "TLC-FC-05-DYNAMICS-002")
    return dynamics_outcome(
        d::DynamicsBundle::create(
            get<Entries>(request, "equations"),
            get<Symbols>(request, "symbols"),
            get<Trace>(request, "trace"),
            get<bool>(request, "execute")),
        mapper, [](PyObject* out, const auto& r) {
          put(out, "equations", write_entries(r.equations()));
          put(out, "symbols", write(r.symbols()));
        });
  if (feature == "TLC-FC-05-DYNAMICS-003")
    return dynamics_outcome(
        d::UnevaluatedStochasticEquation::create(
            get<Entry>(request, "expression"),
            get<Symbols>(request, "symbols"),
            get<Trace>(request, "trace"),
            get<bool>(request, "execute")),
        mapper, [](PyObject* out, const auto& r) {
          put(out, "expression", write(r.expression()));
          put(out, "symbols", write(r.symbols()));
        });
  if (feature == "TLC-FC-05-DYNAMICS-004")
    return dynamics_outcome(
        d::UnevaluatedIntegralExpression::create(
            get<Entry>(request, "external_input"),
            get<Entry>(request, "kernel"),
            get<Entries>(request, "parameters"),
            get<Trace>(request, "trace"),
            get<bool>(request, "execute")),
        mapper, [](PyObject* out, const auto& r) {
          put(out, "external_input", write(r.external_input()));
          put(out, "kernel", write(r.kernel()));
          put(out, "parameters", write_entries(r.parameters()));
          put(out, "integration_history", text(r.integration_history()));
        });
  if (feature == "TLC-FC-05-DYNAMICS-005")
    return dynamics_outcome(
        d::UnevaluatedOperatorApplication::create(
            get<Entry>(request, "operation"),
            get<Entries>(request, "arguments"),
            get<Trace>(request, "trace"),
            get<bool>(request, "execute")),
        mapper, [](PyObject* out, const auto& r) {
          put(out, "operation", write(r.operation()));
          put(out, "arguments", write_entries(r.arguments()));
        });
  if (feature == "TLC-FC-05-DYNAMICS-006")
    return dynamics_outcome(
        d::StateCandidateRecord::create(
            get<Entries>(request, "components"),
            get<Trace>(request, "trace"),
            get<bool>(request, "execute")),
        mapper, [](PyObject* out, const auto& r) {
          put(out, "components", write_entries(r.components()));
        });
  if (feature == "TLC-FC-05-DYNAMICS-007")
    return dynamics_outcome(
        d::UnclassifiedStateEvolutionNode::create(
            get<Entry>(request, "expression"),
            get<std::optional<shared::OpaqueValue>>(request, "hint"),
            get<Trace>(request, "trace"),
            get<bool>(request, "execute")),
        mapper, [](PyObject* out, const auto& r) {
          put(out, "expression", write(r.expression()));
          put(out, "hint", write(r.hint()));
          put(out, "classification", text(r.classification()));
        });
  return mapper(core::Error{core::ErrorCode::unavailable_capability,
                            "Unsupported structural Dynamics consumer",
                            std::string(feature), std::string(generated::specs_commit), {},
                            "STRUCTURAL_CONSUMER_UNAVAILABLE"});
}
