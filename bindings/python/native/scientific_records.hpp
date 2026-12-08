#pragma once
#include <Python.h>
#include <memory>
#include <tllib/domains/cohort/trait_profile.hpp>
#include <tllib/domains/community/specification.hpp>
#include <tllib/domains/disciple/deferred.hpp>
#include <tllib/domains/dynamics/structural.hpp>
#include <tllib/domains/huit_dimensions/structural.hpp>
#include <tllib/domains/invariants/structural.hpp>
#include <tllib/domains/qualified_examination.hpp>
#include <tllib/domains/scientific_boundaries/boundaries.hpp>
#include <tllib/domains/theorems/structural.hpp>
#include <tllib/domains/values/coherence_matrix.hpp>
#include <tllib/domains/values/symbolic.hpp>
#include <tuple>
#include <type_traits>

namespace tllib::python_records {
namespace ex = examination;
namespace bd = domains::scientific_boundaries;
namespace hd = domains::huit_dimensions;
namespace inv = domains::invariants;
namespace th = domains::theorems;
using ErrorMapper = PyObject* (*)(const core::Error&);
struct PythonFailure {};
struct Decref {
  void operator()(PyObject* p) const {
    Py_XDECREF(p);
  }
};
using Object = std::unique_ptr<PyObject, Decref>;
inline Object own(PyObject* p) {
  if (!p)
    throw PythonFailure{};
  return Object(p);
}
[[noreturn]] inline void bad(const char* message) {
  PyErr_SetString(PyExc_TypeError, message);
  throw PythonFailure{};
}
inline PyObject* field(PyObject* p, const char* name) {
  if (!PyDict_Check(p))
    bad("Scientific record must be a dictionary");
  auto* value = PyDict_GetItemString(p, name);
  if (!value) {
    PyErr_Format(PyExc_TypeError, "Missing scientific record field: %s", name);
    throw PythonFailure{};
  }
  return value;
}
inline void put(PyObject* p, const char* name, Object value) {
  if (PyDict_SetItemString(p, name, value.get()) < 0)
    throw PythonFailure{};
}
inline Object text(std::string_view s) {
  return own(PyUnicode_FromStringAndSize(s.data(), static_cast<Py_ssize_t>(s.size())));
}
inline Object bytes(std::string_view s) {
  return own(PyBytes_FromStringAndSize(s.data(), static_cast<Py_ssize_t>(s.size())));
}
inline std::string read_bytes(PyObject* p) {
  char* ptr = nullptr;
  Py_ssize_t size = 0;
  if (PyBytes_AsStringAndSize(p, &ptr, &size) < 0)
    throw PythonFailure{};
  return {ptr, static_cast<std::size_t>(size)};
}
inline Object none() {
  Py_INCREF(Py_None);
  return Object(Py_None);
}
template <class T> T checked(core::Result<T> result) {
  if (!result)
    throw *result.error_if();
  return std::move(result).take_value();
}
template <class T> struct Fields;
template <class T> struct Codec;
template <class T> T read(PyObject* p) {
  return Codec<T>::read(p);
}
template <class T> Object write(const T& v) {
  return Codec<T>::write(v);
}
template <class T, class M> auto member(const char* name, M T::*pointer) {
  return std::pair{name, pointer};
}
template <class T> struct Codec {
  static T read(PyObject* p) {
    return std::apply(
        [&](const auto&... f) {
          return T{
              python_records::read<std::remove_cvref_t<decltype(std::declval<T>().*(f.second))>>(
                  field(p, f.first))...};
        },
        Fields<T>::members());
  }
  static Object write(const T& v) {
    auto out = own(PyDict_New());
    std::apply(
        [&](const auto&... f) {
          (put(out.get(), f.first, python_records::write(v.*(f.second))), ...);
        },
        Fields<T>::members());
    return out;
  }
};
template <> struct Codec<std::string> {
  static std::string read(PyObject* p) {
    Py_ssize_t n = 0;
    const char* s = PyUnicode_AsUTF8AndSize(p, &n);
    if (!s)
      throw PythonFailure{};
    return {s, static_cast<std::size_t>(n)};
  }
  static Object write(const std::string& v) {
    return text(v);
  }
};
template <> struct Codec<double> {
  static double read(PyObject* p) {
    if (!PyFloat_Check(p))
      bad("Expected explicit float64 representation");
    const auto value = PyFloat_AsDouble(p);
    if (PyErr_Occurred())
      throw PythonFailure{};
    return value;
  }
  static Object write(double v) {
    return own(PyFloat_FromDouble(v));
  }
};
template <> struct Codec<bool> {
  static bool read(PyObject* p) {
    if (!PyBool_Check(p))
      bad("Expected bool");
    return p == Py_True;
  }
  static Object write(bool v) {
    return own(PyBool_FromLong(v));
  }
};
template <> struct Codec<std::size_t> {
  static std::size_t read(PyObject* p) {
    if (!PyLong_Check(p) || PyBool_Check(p))
      bad("Expected nonnegative integer");
    auto n = PyLong_AsSize_t(p);
    if (PyErr_Occurred())
      throw PythonFailure{};
    return n;
  }
  static Object write(std::size_t v) {
    return own(PyLong_FromSize_t(v));
  }
};
template <> struct Codec<int> {
  static int read(PyObject* p) {
    if (!PyLong_Check(p) || PyBool_Check(p))
      bad("Expected integer");
    auto n = PyLong_AsLong(p);
    if (PyErr_Occurred())
      throw PythonFailure{};
    if (n < std::numeric_limits<int>::min() || n > std::numeric_limits<int>::max())
      bad("Integer outside native representation");
    return static_cast<int>(n);
  }
  static Object write(int v) {
    return own(PyLong_FromLong(v));
  }
};
template <class T> struct Codec<std::optional<T>> {
  static std::optional<T> read(PyObject* p) {
    if (p == Py_None)
      return {};
    return python_records::read<T>(p);
  }
  static Object write(const std::optional<T>& v) {
    return v ? python_records::write(*v) : none();
  }
};
template <class T> struct Codec<std::vector<T>> {
  static std::vector<T> read(PyObject* p) {
    if (!PyList_Check(p) && !PyTuple_Check(p))
      bad("Expected list or tuple");
    const auto size = PySequence_Size(p);
    if (size < 0)
      throw PythonFailure{};
    std::vector<T> result;
    for (Py_ssize_t i = 0; i < size; ++i) {
      auto item = own(PySequence_GetItem(p, i));
      result.push_back(python_records::read<T>(item.get()));
    }
    return result;
  }
  static Object write(const std::vector<T>& v) {
    auto result = own(PyTuple_New(static_cast<Py_ssize_t>(v.size())));
    for (std::size_t i = 0; i < v.size(); ++i)
      if (PyTuple_SetItem(result.get(), static_cast<Py_ssize_t>(i),
                          python_records::write(v[i]).release()) < 0)
        throw PythonFailure{};
    return result;
  }
};
template <class T> struct Codec<std::map<std::string, T>> {
  static std::map<std::string, T> read(PyObject* p) {
    if (!PyDict_Check(p))
      bad("Expected dictionary");
    std::map<std::string, T> result;
    Py_ssize_t pos = 0;
    PyObject *key, *value;
    while (PyDict_Next(p, &pos, &key, &value))
      result.emplace(python_records::read<std::string>(key), python_records::read<T>(value));
    return result;
  }
  static Object write(const std::map<std::string, T>& v) {
    auto out = own(PyDict_New());
    for (const auto& [key, value] : v) {
      auto k = text(key);
      auto x = python_records::write(value);
      if (PyDict_SetItem(out.get(), k.get(), x.get()) < 0)
        throw PythonFailure{};
    }
    return out;
  }
};
template <class T, std::size_t N> struct Codec<std::array<T, N>> {
  static std::array<T, N> read(PyObject* p) {
    auto v = python_records::read<std::vector<T>>(p);
    if (v.size() != N)
      bad("Incorrect fixed collection length");
    std::array<T, N> result;
    std::move(v.begin(), v.end(), result.begin());
    return result;
  }
  static Object write(const std::array<T, N>& v) {
    return python_records::write(std::vector<T>(v.begin(), v.end()));
  }
};
#define ID_CODEC(T)                                                                                \
  template <> struct Codec<T> {                                                                    \
    static T read(PyObject* p) {                                                                   \
      return checked(T::parse(python_records::read<std::string>(p)));                              \
    }                                                                                              \
    static Object write(const T& v) {                                                              \
      return text(v.str());                                                                        \
    }                                                                                              \
  }
ID_CODEC(core::FeatureId);

ID_CODEC(core::Fingerprint);

ID_CODEC(core::Version);
#undef ID_CODEC
#define ENUM_CODEC(T, ...)                                                                         \
  template <> struct Codec<T> {                                                                    \
    inline static constexpr std::string_view names[] = {__VA_ARGS__};                              \
    static T read(PyObject* p) {                                                                   \
      auto name = python_records::read<std::string>(p);                                            \
      for (std::size_t i = 0; i < std::size(names); ++i)                                           \
        if (name == names[i])                                                                      \
          return static_cast<T>(i);                                                                \
      bad("Unknown scientific record enumeration");                                                \
    }                                                                                              \
    static Object write(T v) {                                                                     \
      auto i = static_cast<std::size_t>(v);                                                        \
      if (i >= std::size(names))                                                                   \
        bad("Invalid native enumeration");                                                         \
      return text(names[i]);                                                                       \
    }                                                                                              \
  }
ENUM_CODEC(core::ExecutionStatus, "structural_only", "executable", "conditionally_executable",
           "unsupported");
ENUM_CODEC(core::ScientificStatus, "defined", "partially_defined", "preserved_unresolved",
           "external_provider_required", "not_applicable");
ENUM_CODEC(core::PackageStatus, "draft", "pilot", "validated", "finalized", "deprecated",
           "superseded");
ENUM_CODEC(core::OperationEffect, "pure", "reads", "writes", "external");
ENUM_CODEC(ex::Mode, "inspect", "evaluate");
ENUM_CODEC(ex::Conclusion, "not_examined", "not_established", "satisfied", "refuted");
ENUM_CODEC(ex::EvidenceKind, "supplied_result", "witness_found", "incomplete_search",
           "sampled_test", "finite_exhaustive", "supplied_proof", "opaque_result",
           "local_predicate");
ENUM_CODEC(ex::ValuePurpose, "observation", "scientific_calibration", "ml_parameter_learning",
           "decision");
ENUM_CODEC(shared::CollectionKind, "scalar", "optional", "sequence", "set", "ordered_set",
           "multiset", "map", "ordered_map");
ENUM_CODEC(shared::UnresolvedStatus, "preserved_unresolved", "external_provider_required");
#undef ENUM_CODEC
#define F(x) member(#x, &T::x)
#define RECORD(Type, ...)                                                                          \
  template <> struct Fields<Type> {                                                                \
    using T = Type;                                                                                \
    static auto members() {                                                                        \
      return std::make_tuple(__VA_ARGS__);                                                         \
    }                                                                                              \
  }
RECORD(core::SpaceSignature, F(space), F(basis), F(domain), F(unit), F(convention));
template <> struct Codec<core::RepresentationSignature> {
  static core::RepresentationSignature read(PyObject* p) {
    auto space = python_records::read<core::SpaceSignature>(field(p, "space"));
    auto shape = python_records::read<std::vector<std::size_t>>(field(p, "shape"));
    auto scalar_type = python_records::read<std::string>(field(p, "scalar_type"));
    auto* axes = PyDict_GetItemString(p, "axes");
    return {std::move(space), std::move(shape), std::move(scalar_type),
            axes ? python_records::read<std::vector<std::string>>(axes)
                 : std::vector<std::string>{}};
  }
  static Object write(const core::RepresentationSignature& v) {
    auto out = own(PyDict_New());
    put(out.get(), "space", python_records::write(v.space));
    put(out.get(), "shape", python_records::write(v.shape));
    put(out.get(), "scalar_type", python_records::write(v.scalar_type));
    put(out.get(), "axes", python_records::write(v.axes));
    return out;
  }
};
RECORD(core::OperationPort, F(role), F(representation));
RECORD(core::OperationContract, F(identity), F(inputs), F(parameters), F(outputs), F(effect));
RECORD(shared::LineRange, F(start), F(end));
RECORD(shared::ScientificReference, F(source_path), F(object_id), F(section), F(subsection),
       F(source_commit), F(line_range));
template <> struct Codec<shared::OpaqueValue> {
  static shared::OpaqueValue read(PyObject* p) {
    return {python_records::read<std::string>(field(p, "semantic_type_id")),
            read_bytes(field(p, "payload")),
            python_records::read<shared::ScientificReference>(field(p, "source_reference")),
            python_records::read<std::optional<std::string>>(field(p, "encoding"))};
  }
  static Object write(const shared::OpaqueValue& v) {
    auto out = own(PyDict_New());
    put(out.get(), "semantic_type_id", text(v.semantic_type_id));
    put(out.get(), "payload", bytes(v.payload));
    put(out.get(), "source_reference", python_records::write(v.source_reference));
    put(out.get(), "encoding", python_records::write(v.encoding));
    return out;
  }
};
RECORD(shared::Traceability, F(categories));
RECORD(shared::SourceEntry, F(identity), F(role), F(source_object), F(source_relation), F(value),
       F(symbol_references), F(classification));
RECORD(shared::SourceRecordMetadata, F(feature_id), F(representation), F(unresolved),
       F(assumption_id), F(provenance));
RECORD(shared::UnresolvedItem, F(unresolved_id), F(classification), F(source_reference),
       F(blocking_scope), F(status));
RECORD(domains::disciple::DeferredEvidence, F(feature_id), F(references), F(opaque_inputs),
       F(unresolved), F(traceability));
RECORD(domains::community::SpecificationRequest, F(feature_id), F(operation), F(opaque_values),
       F(supplied_source_references));
RECORD(domains::cohort::TraitProfileEvidence, F(feature_id), F(coordinates),
       F(coordinate_domain_descriptor), F(provenance), F(reservations),
       F(canonicalization_requested));
template <> struct Codec<std::variant<std::string, shared::ScientificReference>> {
  using T = std::variant<std::string, shared::ScientificReference>;
  static T read(PyObject* p) {
    if (PyUnicode_Check(p))
      return python_records::read<std::string>(p);
    return python_records::read<shared::ScientificReference>(p);
  }
  static Object write(const T& v) {
    return std::visit([](const auto& x) { return python_records::write(x); }, v);
  }
};
RECORD(shared::ReferenceCollection, F(kind), F(members), F(keys), F(minimum), F(maximum),
       F(membership), F(ordering), F(duplicates), F(key_contract), F(value_contract));
RECORD(shared::DescriptorEnvelope, F(feature_id), F(representation), F(references), F(unresolved),
       F(dependencies), F(provenance), F(package_status), F(scientific_status),
       F(execution_status));
RECORD(ex::Scope, F(feature), F(snapshot), F(contract_version), F(subject), F(property), F(rule),
       F(domain), F(occurrence), F(revision));
RECORD(ex::Request, F(scope), F(execution_status), F(mode), F(property));
RECORD(ex::Evidence, F(scope), F(kind), F(method), F(content), F(reported_predicate),
       F(observations), F(limits));
RECORD(ex::ExaminationResult, F(scope), F(property), F(conclusion), F(evidence));
RECORD(ex::ValueIdentity, F(quantity), F(occurrence), F(context), F(unit));
RECORD(ex::ScientificValue, F(identity), F(purpose), F(value), F(method), F(observations),
       F(limits));
RECORD(bd::DependencyBoundary, F(confirmed), F(unresolved), F(nonproven), F(runtime), F(downstream),
       F(companions), F(unpublished));
RECORD(bd::BoundaryDeclaration, F(envelope), F(dependencies), F(claims), F(forbidden),
       F(refusal_code), F(feature_scientific_unresolved));
RECORD(hd::Trace, F(provenance), F(unresolved), F(assumptions));
RECORD(hd::Law, F(role), F(kind), F(expression));
RECORD(hd::MessageConvergenceConstraint, F(declaration), F(gamma), F(limit), F(phase_labels),
       F(trace), F(feature_id), F(convergence_evaluation), F(feature_boundary_identity),
       F(contract_id), F(result_type), F(feature_boundary_status), F(identity_status));
RECORD(hd::DimensionDynamicsCatalogue, F(entries), F(trace), F(feature_id),
       F(scientific_evaluation), F(contract_id), F(result_type));
RECORD(inv::Evidence, F(object_id), F(object_type), F(statement), F(truth_conditions),
       F(unresolved_ids));
RECORD(inv::RelationEvidence, F(relation_id), F(source_id), F(target_id), F(relation_type),
       F(reference));
RECORD(inv::RootEvidence, F(statement), F(truth_conditions), F(catalogue_status));
RECORD(inv::DocumentaryInput, F(records), F(relations), F(root), F(catalogue_status),
       F(assumption_id), F(request_scientific_evaluation), F(request_promotion), F(root_evidence));
template <> inline inv::DocumentaryInput Codec<inv::DocumentaryInput>::read(PyObject* p) {
  if (!PyDict_Check(p))
    bad("Scientific record must be a dictionary");
  auto* evidence = PyDict_GetItemString(p, "root_evidence");
  return {python_records::read<std::vector<inv::Evidence>>(field(p, "records")),
          python_records::read<std::vector<inv::RelationEvidence>>(field(p, "relations")),
          python_records::read<std::optional<shared::ScientificReference>>(field(p, "root")),
          python_records::read<std::string>(field(p, "catalogue_status")),
          python_records::read<std::string>(field(p, "assumption_id")),
          python_records::read<bool>(field(p, "request_scientific_evaluation")),
          python_records::read<bool>(field(p, "request_promotion")),
          evidence ? python_records::read<std::optional<inv::RootEvidence>>(evidence)
                   : std::nullopt};
}
RECORD(inv::DocumentaryResult, F(feature_id), F(result_type), F(snapshot), F(preserved),
       F(reservations), F(ir_reservations), F(scope));
RECORD(th::DeclarationMetadata, F(feature_id), F(provisional_assumption), F(proof_status),
       F(proof_reference), F(formalization), F(scientific_status), F(snapshot));
RECORD(th::ConservationClaim, F(axiom), F(experience), F(clauses), F(metadata));
RECORD(th::EquationRecord, F(object_id), F(role), F(expression));
RECORD(th::EquationCatalogue, F(records), F(metadata));
RECORD(th::ErgodicityHypothesis, F(operator_symbol), F(condition), F(metadata));
RECORD(th::SourcedClaim, F(identity), F(value));
RECORD(th::CNSClaims, F(transformation), F(removals), F(metadata));
RECORD(th::TheoremDeclaration, F(object_id), F(result_id), F(statement), F(proof_status),
       F(proof_reference), F(explicit_quantifier_count));
RECORD(th::TheoremIndex, F(declarations), F(metadata));
RECORD(th::ContextRelation, F(id), F(target), F(evidence));
RECORD(th::StabilityContext, F(sequence), F(limit), F(objects), F(relations), F(unresolved),
       F(metadata), F(scientific_assertion), F(unresolved_status));
RECORD(th::DimensionRole, F(ordinal), F(label), F(role), F(unresolved_mapping));
RECORD(th::SufficiencyRoles, F(roles), F(metadata));
RECORD(th::PrinciplesRole, F(role), F(rational_coherence_label), F(metadata));
#undef RECORD
#undef F

template <class T> PyObject* outcome(core::Result<T> result, ErrorMapper mapper) {
  if (!result)
    return mapper(*result.error_if());
  return write(*result.value_if()).release();
}
template <class T> T get(PyObject* input, const char* name) {
  return read<T>(field(input, name));
}
#include "m01_dynamics_records.inc"
#include "m01_model_records.inc"
#include "m01_values_records.inc"
// One native transport for structural operations; scientific semantics stay in their typed C++
// consumers.
inline PyObject* construct(PyObject* args, ErrorMapper mapper) {
  try {
    PyObject *id, *request;
    if (!PyArg_ParseTuple(args, "OO", &id, &request))
      return nullptr;
    auto feature = read<core::FeatureId>(id);
    const auto& name = feature.str();
    if (name == domains::cohort::trait_profile_id) {
      auto profile = checked(domains::cohort::TraitProfile::create(
          read<domains::cohort::TraitProfileEvidence>(request)));
      auto result = write(profile.evidence());
      put(result.get(), "descriptor", write(checked(profile.descriptor())));
      put(result.get(), "canonical", bytes(profile.canonical()));
      return result.release();
    }
    if (name.starts_with("TLC-FC-01-DISCIPLE-") || name.starts_with("TLC-FC-02-COMMUNITY-"))
      return construct_model(name, request, mapper);
    if (name.starts_with("TLC-FC-05-DYNAMICS-"))
      return construct_dynamics(name, request, mapper);
    if (name.starts_with("TLC-FC-09-VALUES-"))
      return construct_values(name, request, mapper);
    if (name.starts_with("TLC-FC-04-INVARIANTS-")) {
      const auto data = read<inv::DocumentaryInput>(request);
      using Fn = core::Result<inv::DocumentaryResult> (*)(const inv::DocumentaryInput&);
      static const std::map<std::string, Fn> ops{
          {"001", inv::build_admissibility_constraint_set},
          {"002", inv::index_definition_fragments},
          {"003", inv::build_invariant_declaration_catalog},
          {"004", inv::declare_disciple_invariant_scope},
          {"005", inv::attach_interpretation_annotations},
          {"007", inv::construct_disintegration_relation},
          {"008", inv::assemble_invariant_state_vocabulary},
          {"010", inv::index_state_interpretation_fragments}};
      const auto it = ops.find(name.substr(name.size() - 3));
      if (it != ops.end())
        return outcome(it->second(data), mapper);
    }
    using shared::OpaqueValue;
    if (name == "TLC-FC-03-HUIT-DIMENSIONS-DE-TL-002")
      return outcome(hd::build_message_convergence_constraint(
                         get<OpaqueValue>(request, "declaration"),
                         get<std::vector<std::string>>(request, "phase_labels"),
                         get<OpaqueValue>(request, "gamma"), get<OpaqueValue>(request, "limit"),
                         get<hd::Trace>(request, "trace"), get<bool>(request, "execute")),
                     mapper);
    if (name == "TLC-FC-03-HUIT-DIMENSIONS-DE-TL-005")
      return outcome(hd::index_dimension_dynamics_laws(get<std::vector<hd::Law>>(request, "laws"),
                                                       get<hd::Trace>(request, "trace"),
                                                       get<bool>(request, "execute"),
                                                       get<bool>(request, "invented_semantics")),
                     mapper);
    if (name == "TLC-FC-06-THEOREMS-001")
      return outcome(th::assemble_experiential_conservation_claim(
                         get<std::optional<OpaqueValue>>(request, "axiom"),
                         get<OpaqueValue>(request, "experience"),
                         get<std::vector<std::string>>(request, "clauses")),
                     mapper);
    if (name == "TLC-FC-06-THEOREMS-002")
      return outcome(th::register_theorem_dynamics_equations(
                         get<std::vector<th::EquationRecord>>(request, "records")),
                     mapper);
    if (name == "TLC-FC-06-THEOREMS-003")
      return outcome(th::catalogue_explicit_theorem_equations(
                         get<std::vector<th::EquationRecord>>(request, "records")),
                     mapper);
    if (name == "TLC-FC-06-THEOREMS-004")
      return outcome(th::construct_transmission_ergodicity_hypothesis(
                         get<std::optional<OpaqueValue>>(request, "operator_symbol"),
                         get<std::optional<OpaqueValue>>(request, "condition")),
                     mapper);
    if (name == "TLC-FC-06-THEOREMS-005")
      return outcome(th::register_cns_operator_claims(
                         get<std::optional<th::SourcedClaim>>(request, "transformation"),
                         get<std::map<std::string, th::SourcedClaim>>(request, "removals")),
                     mapper);
    if (name == "TLC-FC-06-THEOREMS-006")
      return outcome(th::index_theorem_declarations(
                         get<std::vector<th::TheoremDeclaration>>(request, "declarations")),
                     mapper);
    if (name == "TLC-FC-06-THEOREMS-007")
      return outcome(th::construct_community_stability_state(
                         get<std::optional<OpaqueValue>>(request, "sequence"),
                         get<std::optional<OpaqueValue>>(request, "limit"),
                         get<std::map<std::string, OpaqueValue>>(request, "objects"),
                         get<std::vector<th::ContextRelation>>(request, "relations"),
                         get<std::vector<std::string>>(request, "unresolved")),
                     mapper);
    if (name == "TLC-FC-06-THEOREMS-008")
      return outcome(th::assemble_eight_dimension_sufficiency_roles(
                         get<std::vector<th::DimensionRole>>(request, "roles")),
                     mapper);
    if (name == "TLC-FC-06-THEOREMS-009")
      return outcome(th::construct_principles_role_descriptor(
                         get<th::DimensionRole>(request, "role"),
                         get<OpaqueValue>(request, "rational_coherence_label")),
                     mapper);
    return mapper(core::Error{core::ErrorCode::unavailable_capability,
                              "Unsupported structural consumer",
                              name,
                              std::string(generated::specs_commit),
                              {},
                              "STRUCTURAL_CONSUMER_UNAVAILABLE"});
  } catch (const PythonFailure&) {
    return nullptr;
  } catch (const core::Error& e) {
    return mapper(e);
  }
}
inline PyObject* boundary(PyObject* args, ErrorMapper mapper) {
  try {
    PyObject *id, *proposal, *actions;
    int execute = 0;
    if (!PyArg_ParseTuple(args, "OOOp", &id, &proposal, &actions, &execute))
      return nullptr;
    auto feature = read<core::FeatureId>(id);
    if (execute)
      return outcome(bd::request_execution(feature), mapper);
    auto changes = read<std::vector<std::string>>(actions);
    if (proposal != Py_None)
      return outcome(bd::check_boundary(feature, read<bd::DependencyBoundary>(proposal), changes),
                     mapper);
    if (!changes.empty())
      bad("Boundary actions require an explicit proposal");
    return outcome(bd::inspect(feature), mapper);
  } catch (const PythonFailure&) {
    return nullptr;
  } catch (const core::Error& e) {
    return mapper(e);
  }
}
inline PyObject* examine(PyObject* args, ErrorMapper mapper) {
  try {
    PyObject *request, *evidence, *scope, *method, *callback, *expected = Py_None,
                                                              *actual = Py_None;
    PyObject* resolver = Py_None;
    if (!PyArg_ParseTuple(args, "OOOOO|OOO", &request, &evidence, &scope, &method, &callback,
                          &expected, &actual, &resolver))
      return nullptr;
    auto data = read<ex::Request>(request);
    if (evidence != Py_None) {
      if (callback != Py_None || scope != Py_None || method != Py_None || expected != Py_None ||
          actual != Py_None || resolver != Py_None)
        bad("Evidence capture and evaluator invocation are separate");
      return outcome(ex::capture_supplied(data, read<ex::Evidence>(evidence)), mapper);
    }
    if (data.mode == ex::Mode::inspect)
      return outcome(ex::inspect(data), mapper);
    if (callback == Py_None)
      return outcome(ex::examine_local_predicate(data, data.scope, data.scope.rule, {}), mapper);
    if (!PyCallable_Check(callback))
      bad("Explicit evaluator must be callable");
    auto evaluator_scope = read<ex::Scope>(scope);
    auto provenance = read<shared::ScientificReference>(method);
    if (resolver != Py_None) {
      if (!PyCallable_Check(resolver))
        bad("Documentary resolver must be callable");
      if (expected == Py_None || actual == Py_None)
        bad("Resolved examination requires both operation signatures");
      auto resolve = [&](const auto& reference) -> core::Result<shared::OpaqueValue> {
        try {
          auto argument = write(reference);
          Object value(PyObject_CallFunctionObjArgs(resolver, argument.get(), nullptr));
          if (!value)
            throw PythonFailure{};
          if (value.get() == Py_None)
            return core::Error{core::ErrorCode::unavailable_capability,
                               "Documentary source unavailable",
                               {},
                               {},
                               {},
                               "REFERENCE_SOURCE_UNAVAILABLE"};
          return read<shared::OpaqueValue>(value.get());
        } catch (const PythonFailure&) {
          PyErr_Clear();
          return core::Error{
              core::ErrorCode::internal_error, "Documentary resolver failed", {}, {}, {},
              "REFERENCE_RESOLVER_FAILED"};
        }
      };
      auto evaluate = [&](const ex::ResolvedScope& values) -> core::Result<bool> {
        try {
          auto argument = own(PyDict_New());
          put(argument.get(), "subject", write(values.subject));
          put(argument.get(), "property", write(values.property));
          put(argument.get(), "rule", write(values.rule));
          put(argument.get(), "domain", write(values.domain));
          put(argument.get(), "method", write(values.method));
          Object result(PyObject_CallFunctionObjArgs(callback, argument.get(), nullptr));
          if (result && PyBool_Check(result.get()))
            return result.get() == Py_True;
        } catch (const PythonFailure&) {
        }
        PyErr_Clear();
        return core::Error{core::ErrorCode::internal_error,
                           "Evaluator did not return a boolean",
                           data.scope.feature.str(),
                           data.scope.snapshot.str(),
                           {},
                           "EXAMINATION_EVALUATOR_FAILED"};
      };
      return outcome(ex::examine_resolved_predicate(
                         data, evaluator_scope, provenance, read<core::OperationContract>(expected),
                         read<core::OperationContract>(actual), {}, resolve, evaluate),
                     mapper);
    }
    auto evaluator = [&]() -> core::Result<bool> {
      Object result(PyObject_CallNoArgs(callback));
      if (!result || !PyBool_Check(result.get())) {
        PyErr_Clear();
        return core::Error{core::ErrorCode::internal_error,
                           "Evaluator did not return a boolean",
                           data.scope.feature.str(),
                           data.scope.snapshot.str(),
                           {},
                           "EXAMINATION_EVALUATOR_FAILED"};
      }
      return result.get() == Py_True;
    };
    if (expected != Py_None || actual != Py_None) {
      if (expected == Py_None || actual == Py_None)
        bad("Both operation signatures are required");
      return outcome(ex::examine_qualified_predicate(
                         data, evaluator_scope, provenance, read<core::OperationContract>(expected),
                         read<core::OperationContract>(actual), {}, evaluator),
                     mapper);
    }
    return outcome(ex::examine_local_predicate(data, evaluator_scope, provenance, evaluator),
                   mapper);
  } catch (const PythonFailure&) {
    return nullptr;
  } catch (const core::Error& e) {
    return mapper(e);
  }
}
inline PyObject* scientific_value(PyObject* args, ErrorMapper mapper) {
  try {
    PyObject *value, *identity, *purpose;
    if (!PyArg_ParseTuple(args, "OOO", &value, &identity, &purpose))
      return nullptr;
    return outcome(ex::check_value(read<ex::ScientificValue>(value),
                                   read<ex::ValueIdentity>(identity),
                                   read<ex::ValuePurpose>(purpose)),
                   mapper);
  } catch (const PythonFailure&) {
    return nullptr;
  } catch (const core::Error& e) {
    return mapper(e);
  }
}
} // namespace tllib::python_records
