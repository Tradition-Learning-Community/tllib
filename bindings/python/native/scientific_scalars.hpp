#pragma once

#include <Python.h>
#include <cstdint>
#include <limits>
#include <optional>
#include <tllib/domains/fairness/contextual_threshold.hpp>
#include <tllib/domains/generational_propagation/reproduction.hpp>
#include <tllib/domains/robustness/health_threshold.hpp>

namespace tllib::python_scientific {

using ErrorMapper = PyObject* (*)(const core::Error&);
namespace gp = domains::generational_propagation;

inline PyObject* fairness(PyObject* args, ErrorMapper map_error) {
  double value = 0.0;
  if (!PyArg_ParseTuple(args, "d", &value))
    return nullptr;
  const auto result = domains::fairness::assess_fairness_017(value);
  return result ? PyBool_FromLong(*result.value_if()) : map_error(*result.error_if());
}

inline PyObject* robustness(PyObject* args, ErrorMapper map_error) {
  double value = 0.0;
  if (!PyArg_ParseTuple(args, "d", &value))
    return nullptr;
  const auto result = domains::robustness::evaluate_robustness_034(value);
  return result ? PyBool_FromLong(*result.value_if()) : map_error(*result.error_if());
}

inline bool count(PyObject* value, std::uint64_t& output) {
  if (!PyLong_Check(value) || PyBool_Check(value)) {
    PyErr_SetString(PyExc_TypeError, "Transmitter count must be an integer");
    return false;
  }
  const auto converted = PyLong_AsUnsignedLongLong(value);
  if (PyErr_Occurred())
    return false;
  if (converted > std::numeric_limits<std::uint64_t>::max()) {
    PyErr_SetString(PyExc_OverflowError, "Transmitter count exceeds native representation");
    return false;
  }
  output = static_cast<std::uint64_t>(converted);
  return true;
}

inline PyObject* reproduction_rate(PyObject* args, ErrorMapper map_error) {
  PyObject* new_count = nullptr;
  PyObject* existing_count = nullptr;
  if (!PyArg_ParseTuple(args, "OO", &new_count, &existing_count))
    return nullptr;
  std::uint64_t new_transmitters = 0, transmitters_at_t = 0;
  if (!count(new_count, new_transmitters) || !count(existing_count, transmitters_at_t))
    return nullptr;
  const auto result = gp::reproduction_rate(new_transmitters, transmitters_at_t);
  return result ? PyFloat_FromDouble(*result.value_if()) : map_error(*result.error_if());
}

inline PyObject* reproduction_regime(PyObject* args, ErrorMapper map_error) {
  double rate = 0.0;
  if (!PyArg_ParseTuple(args, "d", &rate))
    return nullptr;
  const auto result = gp::reproduction_regime(rate);
  if (!result)
    return map_error(*result.error_if());
  switch (*result.value_if()) {
  case gp::ReproductionRegime::decline:
    return PyUnicode_FromString("decline");
  case gp::ReproductionRegime::fragile_stability:
    return PyUnicode_FromString("fragile_stability");
  case gp::ReproductionRegime::expansion:
    return PyUnicode_FromString("expansion");
  }
  PyErr_SetString(PyExc_RuntimeError, "Invalid native reproduction regime");
  return nullptr;
}

inline bool optional_scalar(PyObject* value, std::optional<double>& output) {
  if (value == Py_None) {
    output.reset();
    return true;
  }
  const double converted = PyFloat_AsDouble(value);
  if (PyErr_Occurred())
    return false;
  output = converted;
  return true;
}

inline PyObject* critical_reproduction_threshold(PyObject* args, ErrorMapper map_error) {
  PyObject* variance = nullptr;
  PyObject* expected = nullptr;
  PyObject* factor = nullptr;
  if (!PyArg_ParseTuple(args, "OOO", &variance, &expected, &factor))
    return nullptr;
  std::optional<double> sigma_R_squared, expected_R, f_rho_kappa;
  if (!optional_scalar(variance, sigma_R_squared) || !optional_scalar(expected, expected_R) ||
      !optional_scalar(factor, f_rho_kappa))
    return nullptr;
  const auto result = gp::critical_reproduction_threshold(sigma_R_squared, expected_R, f_rho_kappa);
  return result ? PyFloat_FromDouble(*result.value_if()) : map_error(*result.error_if());
}

} // namespace tllib::python_scientific
