// Native model operations exposed as immutable Python records.
inline PyObject* construct_model(std::string_view feature, PyObject* request,
                                 ErrorMapper mapper) {
  namespace dis = domains::disciple;
  namespace com = domains::community;
  using Deferred = dis::DeferredScientificOperation;
  using Community = com::CommunitySpecificationResult;
  using DisFn = core::Result<Deferred> (*)(dis::DeferredEvidence, bool);
  static const std::map<std::string_view, DisFn> disciple{
      {"TLC-FC-01-DISCIPLE-003", Deferred::prepare_deferred_dynamics},
      {"TLC-FC-01-DISCIPLE-004", Deferred::describe_blocked_dynamics},
      {"TLC-FC-01-DISCIPLE-005", Deferred::prepare_deferred_equation},
      {"TLC-FC-01-DISCIPLE-008", Deferred::describe_structural_operator}};
  const auto found = disciple.find(feature);
  if (found != disciple.end()) {
    auto result = found->second(get<dis::DeferredEvidence>(request, "evidence"),
                                get<bool>(request, "execute"));
    if (!result)
      return mapper(*result.error_if());
    const auto& value = *result.value_if();
    auto out = write(value.evidence());
    put(out.get(), "representation", text(value.representation()));
    put(out.get(), "executable", write(value.executable()));
    put(out.get(), "operation_id", write(value.operation_id()));
    put(out.get(), "operation_status", text(value.operation_status()));
    put(out.get(), "behavior", text(value.behavior()));
    put(out.get(), "source_relations", write(value.source_relations()));
    put(out.get(), "dependencies", write(value.dependencies()));
    put(out.get(), "master_dependency_scope", text(value.master_dependency_scope()));
    put(out.get(), "canonical", bytes(value.canonical()));
    return out.release();
  }
  if (feature == "TLC-FC-02-COMMUNITY-003" || feature == "TLC-FC-02-COMMUNITY-004") {
    auto input = get<com::SpecificationRequest>(request, "specification");
    auto trace = get<shared::Traceability>(request, "trace");
    auto unresolved = get<std::vector<shared::UnresolvedItem>>(request, "unresolved");
    auto result = feature.ends_with("003")
                      ? Community::process_003(std::move(input), std::move(trace), std::move(unresolved))
                      : Community::process_004(std::move(input), std::move(trace), std::move(unresolved));
    if (!result)
      return mapper(*result.error_if());
    const auto& value = *result.value_if();
    auto out = own(PyDict_New());
    put(out.get(), "feature_id", write(value.feature_id()));
    put(out.get(), "state", text(value.state()));
    put(out.get(), "status", text(value.status()));
    put(out.get(), "dependencies", write(value.dependencies()));
    put(out.get(), "source_objects", write(value.source_objects()));
    put(out.get(), "opaque_values", write(value.opaque_values()));
    put(out.get(), "unresolved", write(value.unresolved()));
    put(out.get(), "provenance", write(value.provenance()));
    put(out.get(), "traceability", write(value.traceability()));
    put(out.get(), "canonical", bytes(value.canonical()));
    return out.release();
  }
  return mapper(core::Error{core::ErrorCode::unavailable_capability,
                            "Unsupported structural model consumer", std::string(feature),
                            std::string(generated::specs_commit), {},
                            "STRUCTURAL_CONSUMER_UNAVAILABLE"});
}
