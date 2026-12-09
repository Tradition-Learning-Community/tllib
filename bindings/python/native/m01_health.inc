// Include within provider_bridge.cpp's anonymous namespace, after set_error and guarded.
PyObject* m01_health_impl(PyObject*, PyObject* args) {
  std::array<PyObject*,10> supplied{};
  if (!PyArg_ParseTuple(args,"OOOOOOOOOO",&supplied[0],&supplied[1],&supplied[2],
      &supplied[3],&supplied[4],&supplied[5],&supplied[6],&supplied[7],&supplied[8],&supplied[9]))
    return nullptr;
  std::array<std::optional<double>,10> values{};
  for (std::size_t i=0;i<values.size();++i) {
    if (supplied[i]==Py_None) continue;
    if (!PyFloat_Check(supplied[i])) {
      PyErr_SetString(PyExc_TypeError,"health operands must be float or None; convert explicitly");
      return nullptr;
    }
    const double v=PyFloat_AsDouble(supplied[i]);
    if (PyErr_Occurred()) return nullptr;
    values[i]=v;
  }
  const auto result=tllib::domains::evaluation::system_health({values[0],values[1],values[2],
      values[3],values[4],values[5],values[6],values[7],values[8],values[9]});
  if (!result) return set_error(*result.error_if());
  return PyFloat_FromDouble(*result.value_if());
}
PyObject* safe_m01_health(PyObject* self,PyObject* args) {
  return guarded(m01_health_impl,self,args);
}
