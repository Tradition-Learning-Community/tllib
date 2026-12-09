// Included after resource_bridge.hpp; all scientific validation and dispatch
// are delegated to the native local examination. These are host conversions
// of the existing HC value types, not independent scientific algorithms.
namespace master = tllib::domains::master;
namespace hc = tllib::shared;

bool only_fields(PyObject* dict, std::initializer_list<std::string_view> allowed) {
  if (!dict || !PyDict_Check(dict)) {
    PyErr_SetString(PyExc_TypeError, "Expected a typed dictionary");
    return false;
  }
  Py_ssize_t pos = 0;
  PyObject *key = nullptr, *value = nullptr;
  while (PyDict_Next(dict, &pos, &key, &value)) {
    std::string field;
    if (!read_unicode(key, field))
      return false;
    if (std::find(allowed.begin(), allowed.end(), field) == allowed.end()) {
      PyErr_SetString(PyExc_ValueError, "Unknown field in typed examination input");
      return false;
    }
  }
  return true;
}
bool optional_text(PyObject* dict, const char* key, std::optional<std::string>& out) {
  auto* value = PyDict_GetItemString(dict, key);
  if (!value || value == Py_None)
    return true;
  std::string text;
  if (!read_unicode(value, text))
    return false;
  out = std::move(text);
  return true;
}
bool read_size(PyObject* value, std::size_t& out) {
  if (!value || !PyLong_Check(value) || PyBool_Check(value)) {
    PyErr_SetString(PyExc_TypeError, "Expected a nonnegative integer");
    return false;
  }
  out = PyLong_AsSize_t(value);
  return !PyErr_Occurred();
}
PyObject* sequence_tuple(PyObject* source) {
  if (!source || (!PyTuple_Check(source) && !PyList_Check(source))) {
    PyErr_SetString(PyExc_TypeError, "Expected an explicit list or tuple of metadata");
    return nullptr;
  }
  return PySequence_Tuple(source);
}
bool read_reference(PyObject* input, hc::ScientificReference& out) {
  if (!only_fields(input, {"source_path", "object_id", "section", "subsection", "source_commit",
                           "line_range"}))
    return false;
  if (!text_field(input, "source_path", out.source_path) ||
      !optional_text(input, "object_id", out.object_id) ||
      !optional_text(input, "section", out.section) ||
      !optional_text(input, "subsection", out.subsection) ||
      !optional_text(input, "source_commit", out.source_commit))
    return false;
  auto* line = PyDict_GetItemString(input, "line_range");
  if (line && line != Py_None) {
    OwnedPyObject tuple(sequence_tuple(line));
    if (!tuple)
      return false;
    if (PyTuple_Size(tuple.get()) != 2) {
      PyErr_SetString(PyExc_ValueError, "line_range must contain two inclusive bounds");
      return false;
    }
    hc::LineRange range;
    if (!read_size(PyTuple_GetItem(tuple.get(), 0), range.start) ||
        !read_size(PyTuple_GetItem(tuple.get(), 1), range.end))
      return false;
    out.line_range = range;
  }
  return true;
}
bool read_collection(PyObject* input, hc::ReferenceCollection& out) {
  OwnedPyObject items(sequence_tuple(input));
  if (!items)
    return false;
  out.kind = hc::CollectionKind::ordered_set;
  out.minimum = static_cast<std::size_t>(PyTuple_Size(items.get()));
  out.maximum = out.minimum;
  out.membership = "exact";
  out.ordering = "required";
  out.duplicates = "forbidden";
  for (Py_ssize_t i = 0; i < PyTuple_Size(items.get()); ++i) {
    auto* item = PyTuple_GetItem(items.get(), i);
    if (PyUnicode_Check(item)) {
      std::string id;
      if (!read_unicode(item, id))
        return false;
      out.members.emplace_back(std::move(id));
    } else {
      hc::ScientificReference reference;
      if (!read_reference(item, reference))
        return false;
      out.members.emplace_back(std::move(reference));
    }
  }
  return true;
}
bool read_unresolved(PyObject* input, std::vector<hc::UnresolvedItem>& out) {
  OwnedPyObject items(sequence_tuple(input));
  if (!items)
    return false;
  for (Py_ssize_t i = 0; i < PyTuple_Size(items.get()); ++i) {
    auto* item = PyTuple_GetItem(items.get(), i);
    hc::UnresolvedItem value;
    std::string status;
    if (!only_fields(item, {"unresolved_id", "classification", "source_reference", "blocking_scope",
                            "status"}) ||
        !text_field(item, "unresolved_id", value.unresolved_id) ||
        !text_field(item, "classification", value.classification) ||
        !text_field(item, "blocking_scope", value.blocking_scope) ||
        !text_field(item, "status", status) ||
        !read_reference(PyDict_GetItemString(item, "source_reference"), value.source_reference))
      return false;
    auto parsed = hc::unresolved_status(status);
    if (!parsed) {
      set_error(*parsed.error_if());
      return false;
    }
    value.status = *parsed.value_if();
    out.push_back(std::move(value));
  }
  return true;
}
bool read_traceability(PyObject* input, hc::Traceability& out) {
  if (!input || !PyDict_Check(input)) {
    PyErr_SetString(PyExc_TypeError, "source_provenance must be a dict of HC categories");
    return false;
  }
  Py_ssize_t pos = 0;
  PyObject *key = nullptr, *value = nullptr;
  while (PyDict_Next(input, &pos, &key, &value)) {
    std::string name;
    if (!read_unicode(key, name))
      return false;
    const auto it = std::find(hc::Traceability::names.begin(), hc::Traceability::names.end(), name);
    if (it == hc::Traceability::names.end()) {
      PyErr_SetString(PyExc_ValueError, "Unknown provenance category");
      return false;
    }
    auto& target = out.categories[static_cast<std::size_t>(it - hc::Traceability::names.begin())];
    OwnedPyObject items(sequence_tuple(value));
    if (!items)
      return false;
    for (Py_ssize_t i = 0; i < PyTuple_Size(items.get()); ++i) {
      hc::ScientificReference reference;
      if (!read_reference(PyTuple_GetItem(items.get(), i), reference))
        return false;
      target.push_back(std::move(reference));
    }
  }
  return true;
}
bool read_opaque(PyObject* input, std::optional<hc::OpaqueValue>& out) {
  if (!input || input == Py_None)
    return true;
  hc::OpaqueValue value;
  if (!only_fields(input, {"semantic_type_id", "payload", "source_reference", "encoding"}) ||
      !text_field(input, "semantic_type_id", value.semantic_type_id) ||
      !payload_field(input, "payload", value.payload) ||
      !read_reference(PyDict_GetItemString(input, "source_reference"), value.source_reference) ||
      !optional_text(input, "encoding", value.encoding))
    return false;
  out = std::move(value);
  return true;
}
bool read_selection(PyObject* input, std::optional<master::OpaqueEvaluationSelection>& out) {
  if (!input || input == Py_None)
    return true;
  std::string cid, resource, version, in, out_contract;
  if (!only_fields(input, {"capability_id", "resource_id", "interface_version", "input_contract",
                           "output_contract"}) ||
      !text_field(input, "capability_id", cid) || !text_field(input, "resource_id", resource) ||
      !text_field(input, "interface_version", version) ||
      !text_field(input, "input_contract", in) ||
      !text_field(input, "output_contract", out_contract))
    return false;
  auto cap = p::CapabilityId::parse(cid);
  auto ver = tllib::core::Version::parse(version);
  if (!cap || !ver) {
    set_error(!cap ? *cap.error_if() : *ver.error_if());
    return false;
  }
  out.emplace(master::OpaqueEvaluationSelection{
      {*cap.value_if(), *ver.value_if(), std::move(in), std::move(out_contract)},
      std::move(resource)});
  return true;
}
bool read_symbol(PyObject* input, std::optional<master::SuppliedReadOnlySymbol>& out) {
  if (!input || input == Py_None)
    return true;
  master::SuppliedReadOnlySymbol symbol;
  if (!only_fields(input, {"domain", "reference"}) || !text_field(input, "domain", symbol.domain) ||
      !read_reference(PyDict_GetItemString(input, "reference"), symbol.reference))
    return false;
  out = std::move(symbol);
  return true;
}
template <class Range, class Transform>
PyObject* string_tuple(const Range& input, Transform transform) {
  if (input.size() > static_cast<std::size_t>(PY_SSIZE_T_MAX)) {
    PyErr_SetString(PyExc_OverflowError, "Reference collection too large");
    return nullptr;
  }
  OwnedPyObject result(PyTuple_New(static_cast<Py_ssize_t>(input.size())));
  if (!result)
    return nullptr;
  Py_ssize_t i = 0;
  for (const auto& value : input) {
    OwnedPyObject item(unicode_value(transform(value)));
    if (!item)
      return nullptr;
    if (PyTuple_SetItem(result.get(), i++, item.release()) < 0)
      return nullptr;
  }
  return result.release();
}
PyObject* examination_result(const master::OpaqueExaminationResult& value) {
  const auto& descriptor = value.descriptor();
  auto id = [](const auto& item) -> std::string_view {
    if (const auto* s = std::get_if<std::string>(&item))
      return *s;
    return *std::get<hc::ScientificReference>(item).object_id;
  };
  OwnedPyObject result(PyDict_New());
  if (!result)
    return nullptr;
  // Native envelope metadata; do not infer these statuses from the evaluator.
  try {
    if (!put_value(result.get(), "package_status",
                   tllib::python_records::write(descriptor.package_status).release()) ||
        !put_value(result.get(), "scientific_status",
                   tllib::python_records::write(descriptor.scientific_status).release()) ||
        !put_value(result.get(), "execution_status",
                   tllib::python_records::write(descriptor.execution_status).release()))
      return nullptr;
  } catch (const tllib::python_records::PythonFailure&) {
    return nullptr;
  }
  if (!put_value(result.get(), "feature_id", unicode_value(descriptor.feature_id.str())) ||
      !put_value(result.get(), "representation", unicode_value(descriptor.representation)) ||
      !put_value(result.get(), "evaluation_status", unicode_value(value.evaluation_status())) ||
      !put_value(result.get(), "scientific_object_refs",
                 string_tuple(descriptor.references.at("scientific_object_refs").members, id)) ||
      !put_value(result.get(), "relation_refs",
                 string_tuple(descriptor.references.at("relation_refs").members, id)) ||
      !put_value(
          result.get(), "unresolved_refs",
          string_tuple(descriptor.unresolved,
                       [](const auto& item) -> std::string_view { return item.unresolved_id; })) ||
      !put_value(result.get(), "dependencies",
                 string_tuple(descriptor.dependencies,
                              [](const auto& item) -> std::string_view { return item; })) ||
      !put_value(result.get(), "descriptor", binary_value(descriptor.canonical())) ||
      !put_value(result.get(), "provenance", binary_value(descriptor.provenance.canonical())) ||
      !put_value(result.get(), "provider_response",
                 value.provider_response()
                     ? provider_response_tuple(*value.provider_response(), true)
                     : Py_NewRef(Py_None)) ||
      !put_value(result.get(), "external_symbol",
                 value.external_symbol()
                     ? binary_value(value.external_symbol()->reference.canonical())
                     : Py_NewRef(Py_None)))
    return nullptr;
  return result.release();
}
PyObject* examine_master_native(PyObject*, PyObject* args) {
  PyObject *owner = nullptr, *request = nullptr, *settings = nullptr;
  if (!PyArg_ParseTuple(args, "OOO", &owner, &request, &settings))
    return nullptr;
  auto* registry = checked_capsule<p::ProviderRegistry>(owner, registry_capsule, &registry_cookie);
  if (!registry)
    return nullptr;
  std::string contract_id, feature_id, mode;
  if (!only_fields(request, {"contract_id", "feature_id", "mode", "scientific_object_refs",
                             "relation_refs", "unresolved_refs", "source_provenance",
                             "opaque_inputs", "selection", "symbol"}) ||
      !text_field(request, "contract_id", contract_id) ||
      !text_field(request, "feature_id", feature_id) || !text_field(request, "mode", mode))
    return nullptr;
  auto fid = tllib::core::FeatureId::parse(feature_id);
  if (!fid)
    return set_error(Error{tllib::core::ErrorCode::invalid_identifier,
                           "Invalid opaque feature identity",
                           feature_id,
                           std::string(master::specs_snapshot),
                           {},
                           "MASTER_INVALID_FEATURE_ID"});
  if (mode != "unresolved" && mode != "evaluated") {
    PyErr_SetString(PyExc_ValueError, "Invalid examination mode");
    return nullptr;
  }
  master::OpaqueExaminationRequest native{*fid.value_if(), {}, {}, {}, {}};
  std::optional<master::OpaqueEvaluationSelection> selection;
  std::optional<master::SuppliedReadOnlySymbol> symbol;
  if (!read_collection(PyDict_GetItemString(request, "scientific_object_refs"), native.objects) ||
      !read_collection(PyDict_GetItemString(request, "relation_refs"), native.relations) ||
      !read_unresolved(PyDict_GetItemString(request, "unresolved_refs"), native.unresolved) ||
      !read_traceability(PyDict_GetItemString(request, "source_provenance"),
                         native.source_provenance) ||
      !read_opaque(PyDict_GetItemString(request, "opaque_inputs"), native.opaque_inputs) ||
      !read_selection(PyDict_GetItemString(request, "selection"), selection) ||
      !read_symbol(PyDict_GetItemString(request, "symbol"), symbol))
    return nullptr;
  r::ExecutionContext context;
  if (!context_from_settings(settings, context))
    return nullptr;
  std::optional<Result<master::OpaqueExaminationResult>> result;
  {
    nb::gil_scoped_release release;
    result.emplace(master::examine_opaque(contract_id, native,
                                          mode == "evaluated" ? master::ExaminationMode::evaluated
                                                              : master::ExaminationMode::unresolved,
                                          *registry, context, selection, symbol));
  }
  if (!*result)
    return set_error(*result->error_if());
  return examination_result(*result->value_if());
}
