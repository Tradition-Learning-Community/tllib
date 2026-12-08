// Transport only: distances are explicitly supplied, never generated here.
namespace fidelity = tllib::domains::fidelity_to_invariant_core;
namespace records = tllib::python_records;
std::vector<std::optional<double>> m01_distance_inputs(PyObject* values) {
  if (!PyList_Check(values) && !PyTuple_Check(values))
    records::bad("Expected a list or tuple of provider-final distances");
  const auto size = PySequence_Size(values);
  if (size < 0)
    throw records::PythonFailure{};
  std::vector<std::optional<double>> out;
  out.reserve(static_cast<std::size_t>(size));
  for (Py_ssize_t i = 0; i < size; ++i) {
    auto item = records::own(PySequence_GetItem(values, i));
    if (!item.get())
      throw records::PythonFailure{};
    if (item.get() == Py_None) {
      out.emplace_back();
    } else {
      if (!PyFloat_Check(item.get()))
        records::bad("Distance must be float or None; convert explicitly");
      const auto value = PyFloat_AsDouble(item.get());
      if (PyErr_Occurred())
        throw records::PythonFailure{};
      out.emplace_back(value);
    }
  }
  return out;
}
PyObject* m01_fidelity_impl(PyObject*, PyObject* args) {
  const char* operation = nullptr;
  PyObject* input = nullptr;
  PyObject* projected = Py_None;
  if (!PyArg_ParseTuple(args, "sO|O", &operation, &input, &projected))
    return nullptr;
  try {
    const std::string_view op{operation};
    if (op == "artifact_reference") {
      auto distances = m01_distance_inputs(input);
      auto flags = records::read<std::vector<bool>>(projected);
      if (distances.size() != flags.size())
        records::bad("Projection availability must align with each distance");
      std::vector<fidelity::ArtifactDistance> candidates;
      for (std::size_t i = 0; i < distances.size(); ++i)
        candidates.push_back({flags[i], distances[i]});
      const auto result = fidelity::artifact_reference(candidates);
      return result ? PyFloat_FromDouble(*result.value_if()) : set_error(*result.error_if());
    }
    if (op == "elder_average") {
      const auto distances = m01_distance_inputs(input);
      const auto result = fidelity::elder_average(distances);
      return result ? PyFloat_FromDouble(*result.value_if()) : set_error(*result.error_if());
    }
    if (op == "artifact_count_guard" || op == "elder_count_guard") {
      const auto count = records::read<std::size_t>(input);
      const auto result = op == "artifact_count_guard" ? fidelity::artifact_count_guard(count)
                                                       : fidelity::elder_count_guard(count);
      return result ? PyBool_FromLong(*result.value_if()) : set_error(*result.error_if());
    }
    if (op == "continuity_denominator_guard") {
      if (!PyFloat_Check(input))
        records::bad("Norm must be float; convert explicitly");
      const auto norm = PyFloat_AsDouble(input);
      if (PyErr_Occurred())
        return nullptr;
      const auto result = tllib::domains::drift_and_correction::continuity_denominator_guard(norm);
      return result ? PyBool_FromLong(*result.value_if()) : set_error(*result.error_if());
    }
    records::bad("Unknown local operation");
    return nullptr;
  } catch (const records::PythonFailure&) {
    return nullptr;
  } catch (const Error& error) {
    return set_error(error);
  }
}
PyObject* safe_m01_fidelity(PyObject* self, PyObject* args) {
  return guarded(m01_fidelity_impl, self, args);
}
