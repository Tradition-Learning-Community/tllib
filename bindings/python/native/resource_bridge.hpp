// Included by provider_bridge.cpp inside its anonymous namespace, after the
// existing OwnedCallable, capsule, structured error and text helpers.
// No additional module, provider registry or cancellation source.
namespace rs = tllib::runtime::resources;
constexpr const char* resource_capsule = "tllib.native.ResourceOwner.v1";
int resource_cookie;
struct HostResourceOwner {
  std::string id;
  Callable object;
  rs::ResourceAccess access;
};
void resource_destroy(PyObject* capsule) {
  auto* owner = checked_capsule<HostResourceOwner>(capsule, resource_capsule, &resource_cookie);
  if (owner)
    delete owner;
  else
    PyErr_Clear();
}
PyObject* unicode_value(std::string_view text) {
  if (text.size() > static_cast<std::size_t>(PY_SSIZE_T_MAX)) {
    PyErr_SetString(PyExc_OverflowError, "Text too large");
    return nullptr;
  }
  return PyUnicode_FromStringAndSize(text.data(), static_cast<Py_ssize_t>(text.size()));
}
PyObject* binary_value(std::string_view bytes) {
  if (bytes.size() > static_cast<std::size_t>(PY_SSIZE_T_MAX)) {
    PyErr_SetString(PyExc_OverflowError, "Payload too large");
    return nullptr;
  }
  return PyBytes_FromStringAndSize(bytes.data(), static_cast<Py_ssize_t>(bytes.size()));
}
bool read_unicode(PyObject* value, std::string& result) {
  if (!value || !PyUnicode_Check(value)) {
    PyErr_SetString(PyExc_TypeError, "Expected a string");
    return false;
  }
  Py_ssize_t size = 0;
  const char* text = PyUnicode_AsUTF8AndSize(value, &size);
  if (!text)
    return false;
  result.assign(text, static_cast<std::size_t>(size));
  if (result.find('\0') != std::string::npos) {
    PyErr_SetString(PyExc_ValueError, "Text contains NUL");
    return false;
  }
  return true;
}
bool put_value(PyObject* target, const char* key, PyObject* value) {
  OwnedPyObject owned(value);
  return owned && PyDict_SetItemString(target, key, owned.get()) == 0;
}
PyObject* new_resource_owner(PyObject*, PyObject* args) {
  PyObject *id = nullptr, *object = nullptr, *concurrent = nullptr;
  if (!PyArg_ParseTuple(args, "UOO", &id, &object, &concurrent))
    return nullptr;
  std::string resource;
  if (!read_unicode(id, resource))
    return nullptr;
  if (!rs::valid_resource_id(resource) || object == Py_None || !PyBool_Check(concurrent)) {
    PyErr_SetString(PyExc_ValueError,
                    "Resource requires an identity, owner and explicit bool concurrency policy");
    return nullptr;
  }
  auto owner = std::make_shared<OwnedCallable>(object);
  auto access = rs::ResourceAccess::create(owner, concurrent == Py_True);
  if (!access)
    return set_error(*access.error_if());
  return make_capsule(std::make_unique<HostResourceOwner>(HostResourceOwner{
                          std::move(resource), std::move(owner), std::move(access).take_value()}),
                      resource_capsule, &resource_cookie, resource_destroy);
}
bool parse_binding(PyObject* item, std::optional<rs::ResourceBinding>& binding) {
  PyObject* owner_value = PyDict_GetItemString(item, "resource_owner");
  if (!owner_value || owner_value == Py_None)
    return true;
  auto* owner = checked_capsule<HostResourceOwner>(owner_value, resource_capsule, &resource_cookie);
  if (!owner)
    return false;
  auto* read = PyDict_GetItemString(item, "read_allowed");
  auto* write = PyDict_GetItemString(item, "write_allowed");
  if (!read || !write || !PyBool_Check(read) || !PyBool_Check(write)) {
    PyErr_SetString(PyExc_TypeError, "Resource rights must be explicit bools");
    return false;
  }
  std::string mode, replay;
  if (!text_field(item, "access_mode", mode) || !text_field(item, "replayability", replay))
    return false;
  if (mode != "read" && mode != "write") {
    PyErr_SetString(PyExc_ValueError, "Invalid resource access mode");
    return false;
  }
  rs::Replayability replayability = rs::Replayability::unspecified;
  if (replay == "replayable")
    replayability = rs::Replayability::replayable;
  else if (replay == "non_replayable")
    replayability = rs::Replayability::non_replayable;
  else if (replay != "unspecified") {
    PyErr_SetString(PyExc_ValueError, "Invalid replayability");
    return false;
  }
  auto* configuration = PyDict_GetItemString(item, "configuration");
  if (!configuration || !PyDict_Check(configuration)) {
    PyErr_SetString(PyExc_TypeError, "Configuration must be a dict");
    return false;
  }
  std::map<std::string, std::string> config;
  Py_ssize_t pos = 0;
  PyObject *key = nullptr, *value = nullptr;
  while (PyDict_Next(configuration, &pos, &key, &value)) {
    std::string k, v;
    if (!read_unicode(key, k) || !read_unicode(value, v))
      return false;
    config.emplace(std::move(k), std::move(v));
  }
  binding.emplace(rs::ResourceBinding{owner->id,
                                      owner->access,
                                      {read == Py_True, write == Py_True},
                                      mode == "read" ? rs::AccessMode::read : rs::AccessMode::write,
                                      std::move(config),
                                      replayability});
  return true;
}
// This is the explicit external bytes port, using the existing HC canonical
// representation for the optional examination metadata. Native calls retain
// their typed objects and do not use this transport.
PyObject* bound_request_info(const p::ProviderRequest& request) {
  OwnedPyObject result(PyDict_New()), config(PyDict_New());
  if (!result || !config)
    return nullptr;
  for (const auto& [key, value] : request.configuration) {
    OwnedPyObject k(unicode_value(key)), v(unicode_value(value));
    if (!k || !v || PyDict_SetItem(config.get(), k.get(), v.get()) < 0)
      return nullptr;
  }
  const auto& a = request.examination;
  if (!put_value(result.get(), "resource_id", unicode_value(request.resource_id)) ||
      PyDict_SetItemString(result.get(), "configuration", config.get()) < 0 ||
      !put_value(result.get(), "reference_bundle",
                 a.reference_bundle ? binary_value(a.reference_bundle->canonical())
                                    : Py_NewRef(Py_None)) ||
      !put_value(result.get(), "opaque_input",
                 a.opaque_input ? binary_value(a.opaque_input->canonical()) : Py_NewRef(Py_None)) ||
      !put_value(result.get(), "external_symbol",
                 a.external_symbol ? binary_value(a.external_symbol->canonical())
                                   : Py_NewRef(Py_None)) ||
      !put_value(result.get(), "dependency_domain", unicode_value(a.dependency_domain)))
    return nullptr;
  return result.release();
}
PyObject* provider_response_tuple(const p::ProviderResponse& response, bool bound) {
  OwnedPyObject contract(unicode_value(response.output_contract)),
      payload(binary_value(response.payload));
  if (!contract || !payload)
    return nullptr;
  if (!bound)
    return PyTuple_Pack(2, contract.get(), payload.get());
  OwnedPyObject resource(unicode_value(response.resource_id)),
      provider(unicode_value(response.provider_id)),
      status(response.evaluation_status ? unicode_value(*response.evaluation_status)
                                        : Py_NewRef(Py_None));
  if (!resource || !provider || !status)
    return nullptr;
  return PyTuple_Pack(5, contract.get(), payload.get(), resource.get(), provider.get(),
                      status.get());
}
PyObject* inspect_resource_binding(PyObject*, PyObject* args) {
  PyObject *handle = nullptr, *capability = nullptr, *resource = nullptr;
  if (!PyArg_ParseTuple(args, "OUU", &handle, &capability, &resource))
    return nullptr;
  auto* registry = checked_capsule<p::ProviderRegistry>(handle, registry_capsule, &registry_cookie);
  if (!registry)
    return nullptr;
  std::string cid, id;
  if (!read_unicode(capability, cid) || !read_unicode(resource, id))
    return nullptr;
  auto parsed = p::CapabilityId::parse(cid);
  if (!parsed)
    return set_error(*parsed.error_if());
  const auto* binding = registry->binding(*parsed.value_if(), id);
  if (!binding)
    Py_RETURN_NONE;
  const auto* descriptor = registry->find(*parsed.value_if(), id);
  const char* replay = binding->replayability == rs::Replayability::replayable ? "replayable"
                       : binding->replayability == rs::Replayability::non_replayable
                           ? "non_replayable"
                           : "unspecified";
  OwnedPyObject result(PyDict_New());
  if (!result)
    return nullptr;
  if (!put_value(result.get(), "resource_id", unicode_value(id)) ||
      !put_value(result.get(), "provider_id", unicode_value(descriptor->provider_id)) ||
      !put_value(result.get(), "available", PyBool_FromLong(binding->access.available())) ||
      !put_value(result.get(), "authorized", PyBool_FromLong(rs::authorized(*binding))) ||
      !put_value(result.get(), "mode",
                 PyUnicode_FromString(binding->mode == rs::AccessMode::read ? "read" : "write")) ||
      !put_value(result.get(), "replayability", PyUnicode_FromString(replay)))
    return nullptr;
  return result.release();
}
PyObject* inspect_buffer(PyObject*, PyObject*);
PyObject* inspect_bound_buffer(PyObject*, PyObject* args) {
  PyObject *handle = nullptr, *capability = nullptr, *owner_handle = nullptr;
  if (!PyArg_ParseTuple(args, "OUO", &handle, &capability, &owner_handle))
    return nullptr;
  auto* registry = checked_capsule<p::ProviderRegistry>(handle, registry_capsule, &registry_cookie);
  if (!registry)
    return nullptr;
  auto* owner =
      checked_capsule<HostResourceOwner>(owner_handle, resource_capsule, &resource_cookie);
  if (!owner)
    return nullptr;
  std::string cid;
  if (!read_unicode(capability, cid))
    return nullptr;
  auto cap = p::CapabilityId::parse(cid);
  if (!cap)
    return set_error(*cap.error_if());
  const auto* binding = registry->binding(*cap.value_if(), owner->id);
  if (!binding || !binding->access.same_resource(owner->access) ||
      binding->mode != rs::AccessMode::read)
    return set_error(Error{tllib::core::ErrorCode::unavailable_capability,
                           "Incompatible buffer resource binding",
                           {},
                           {},
                           {},
                           "RESOURCE_ACCESS_DENIED"});
  if (binding->replayability == rs::Replayability::non_replayable)
    return set_error(Error{tllib::core::ErrorCode::unavailable_capability,
                           "Non-replayable resource cannot be inspected as a buffer",
                           {},
                           {},
                           {},
                           "RESOURCE_STREAM_INSPECTION_DENIED"});
  auto access = binding->access.acquire(rs::AccessMode::read, binding->rights, {});
  if (!access)
    return set_error(*access.error_if());
  // The exact owner remains pinned until the existing Py_buffer lease is
  // released. The existing bridge rejects unsupported physical extents.
  OwnedPyObject call_args(PyTuple_Pack(1, owner->object->get()));
  if (!call_args)
    return nullptr;
  return inspect_buffer(nullptr, call_args.get());
}
bool context_from_settings(PyObject* settings, r::ExecutionContext& context) {
  if (!PyDict_Check(settings)) {
    PyErr_SetString(PyExc_TypeError, "Context must be a dict");
    return false;
  }
  PyObject* token = PyDict_GetItemString(settings, "source");
  if (token && token != Py_None) {
    auto* source =
        checked_capsule<r::CancellationSource>(token, cancellation_capsule, &cancellation_cookie);
    if (!source)
      return false;
    context.cancellation = source->token();
  }
  PyObject* timeout = PyDict_GetItemString(settings, "timeout_ms");
  if (timeout && timeout != Py_None) {
    if (!PyLong_Check(timeout) || PyBool_Check(timeout)) {
      PyErr_SetString(PyExc_TypeError, "timeout_ms must be a nonnegative integer");
      return false;
    }
    const long long ms = PyLong_AsLongLong(timeout);
    if (PyErr_Occurred())
      return false;
    if (ms < 0 || ms > 86400000LL) {
      PyErr_SetString(PyExc_ValueError, "timeout_ms out of range 0..86400000");
      return false;
    }
    context.deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(ms);
  }
  return true;
}
