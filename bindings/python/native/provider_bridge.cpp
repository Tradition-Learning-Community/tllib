#define PY_SSIZE_T_CLEAN
#include "scientific_records.hpp"
#include "scientific_scalars.hpp"
#include <Python.h>
#include <array>
#include <chrono>
#include <cstdint>
#include <initializer_list>
#include <limits>
#include <memory>
#include <nanobind/nanobind.h>
#include <new>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tllib/build_info.hpp>
#include <tllib/core/array_view.hpp>
#include <tllib/domains/cohort/metrics.hpp>
#include <tllib/domains/drift_and_correction/continuity.hpp>
#include <tllib/domains/evaluation/health.hpp>
#include <tllib/domains/expansion/resistance.hpp>
#include <tllib/domains/fidelity_to_invariant_core/local_metrics.hpp>
#include <tllib/domains/master/opaque_examination.hpp>
#include <tllib/providers/provider.hpp>
#include <tllib/runtime/execution_context.hpp>
#include <utility>

#ifdef TLLIB_TEST_NATIVE_CONSUMER
#include "native_provider_consumer.hpp"
#include <exception>
#include <thread>
#endif

namespace {
using tllib::core::Error;
using tllib::core::Result;
namespace p=tllib::providers;
namespace r=tllib::runtime;
namespace nb = nanobind;
constexpr const char* registry_capsule = "tllib.native.ProviderRegistry.v1";
constexpr const char* cancellation_capsule = "tllib.native.CancellationSource.v1";
int registry_cookie;
int cancellation_cookie;

// The named, versioned capsule and its module-local cookie must both match.
// This is an in-process adapter, not a sandbox against arbitrary native code.
template <class T> T* checked_capsule(PyObject* capsule, const char* name, void* cookie) {
  if (!PyCapsule_IsValid(capsule, name) || PyCapsule_GetContext(capsule) != cookie) {
    PyErr_SetString(PyExc_TypeError, "Invalid or foreign tllib native handle");
    return nullptr;
  }
  return static_cast<T*>(PyCapsule_GetPointer(capsule, name));
}

template <class T>
PyObject* make_capsule(std::unique_ptr<T> owner, const char* name, void* cookie,
                       PyCapsule_Destructor destroy) {
  PyObject* capsule = PyCapsule_New(owner.get(), name, nullptr);
  if (!capsule)
    return nullptr;
  if (PyCapsule_SetContext(capsule, cookie) < 0 || PyCapsule_SetDestructor(capsule, destroy) < 0) {
    Py_DECREF(capsule);
    return nullptr;
  }
  owner.release();
  return capsule;
}
PyObject* error_class=nullptr;
PyObject* validation_error_class=nullptr;
PyObject* feature_unavailable_class=nullptr;
PyObject* provider_required_class=nullptr;
PyObject* provider_execution_class=nullptr;
PyObject* incompatible_specs_class=nullptr;
PyObject* cancelled_error_class=nullptr;
PyObject* indeterminate_outcome_class=nullptr;

class OwnedCallable {
 public:
  explicit OwnedCallable(PyObject* object):object_(object){Py_INCREF(object_);}
  ~OwnedCallable(){
    if(Py_IsInitialized()){
      const auto gil=PyGILState_Ensure();
      Py_DECREF(object_);
      PyGILState_Release(gil);
    }
  }
  OwnedCallable(const OwnedCallable&)=delete;
  OwnedCallable& operator=(const OwnedCallable&)=delete;
  PyObject* get() const noexcept {return object_;}
 private:
  PyObject* object_;
};
using Callable=std::shared_ptr<OwnedCallable>;
struct GIL {
  GIL():state_(PyGILState_Ensure()){}
  ~GIL(){PyGILState_Release(state_);}
  GIL(const GIL&)=delete;
  GIL& operator=(const GIL&)=delete;
 private:
  PyGILState_STATE state_;
};
// Local owned CPython references; these scopes always hold the GIL.
struct PyDecref {
  void operator()(PyObject* value) const noexcept {
    Py_DECREF(value);
  }
};
using OwnedPyObject = std::unique_ptr<PyObject, PyDecref>;

bool text_field(PyObject* dict,const char* key,std::string& output){
  PyObject* item=PyDict_GetItemString(dict,key);
  if(!item || !PyUnicode_Check(item)){
    PyErr_Format(PyExc_TypeError,"%s must be a string",key);
    return false;
  }
  Py_ssize_t size=0;
  const char* data=PyUnicode_AsUTF8AndSize(item,&size);
  if(!data)return false;
  output.assign(data,static_cast<std::size_t>(size));
  if(output.find('\0')!=std::string::npos){
    PyErr_Format(PyExc_ValueError,"%s cannot contain NUL",key);
    return false;
  }
  return true;
}
bool callable_field(PyObject* dict,const char* key,Callable& output){
  PyObject* item=PyDict_GetItemString(dict,key);
  if(!item || !PyCallable_Check(item)){
    PyErr_Format(PyExc_TypeError,"%s must be callable",key);
    return false;
  }
  output=std::make_shared<OwnedCallable>(item);
  return true;
}
bool payload_field(PyObject* dict,const char* key,std::string& output){
  PyObject* item=PyDict_GetItemString(dict,key);
  if(!item || !PyBytes_Check(item)){
    PyErr_Format(PyExc_TypeError,"%s must be bytes",key);
    return false;
  }
  output.assign(PyBytes_AsString(item), static_cast<std::size_t>(PyBytes_Size(item)));
  return true;
}
Error callback_failure(){
  return {tllib::core::ErrorCode::unavailable_capability,
    "Python provider callback failed; reconcile effects before retry",
    {},{},{{"retry","reconciliation_required"}},"OUTCOME_INDETERMINATE"};
}
PyObject* bound_request_info(const p::ProviderRequest& request);
class PythonProvider final: public p::Provider {
 public:
   explicit PythonProvider(Callable callback, bool bound = false)
       : callback_(std::move(callback)), bound_(bound) {}
   Result<p::ProviderResponse> invoke(const p::ProviderRequest& req,
                                      const r::ExecutionContext&) const override {
     GIL gil;
     OwnedPyObject args(PyTuple_New(bound_ ? 6 : 5));
     if (!args) {
       PyErr_Clear();
       return callback_failure();
     }
     const auto& fid = req.feature_id.str();
     const auto& operation = req.operation_id;
     const auto& payload = req.payload;
     const auto& correlation = req.correlation_id;
     const auto& fingerprint = req.specs_fingerprint;
     const auto length = [](std::string_view value) {
       return static_cast<Py_ssize_t>(value.size());
     };
     std::array<OwnedPyObject, 5> parts;
     parts[0].reset(PyUnicode_FromStringAndSize(fid.data(), length(fid)));
     parts[1].reset(PyUnicode_FromStringAndSize(operation.data(), length(operation)));
     parts[2].reset(PyBytes_FromStringAndSize(payload.data(), length(payload)));
     parts[3].reset(PyUnicode_FromStringAndSize(correlation.data(), length(correlation)));
     parts[4].reset(PyUnicode_FromStringAndSize(fingerprint.data(), length(fingerprint)));
     // Validate every allocation before transferring any reference into the tuple.
     // Partial construction must not decref references already stolen by a tuple.
     for (const auto& part : parts) {
       if (!part) {
         PyErr_Clear();
         return callback_failure();
       }
     }
     for (std::size_t i = 0; i < parts.size(); ++i) {
       if (PyTuple_SetItem(args.get(), static_cast<Py_ssize_t>(i), parts[i].release()) < 0) {
         PyErr_Clear();
         return callback_failure();
       }
     }
     if (bound_) {
       OwnedPyObject metadata(bound_request_info(req));
       if (!metadata || PyTuple_SetItem(args.get(), 5, metadata.release()) < 0) {
         PyErr_Clear();
         return callback_failure();
       }
     }
     OwnedPyObject result(PyObject_CallObject(callback_->get(), args.get()));
     if (!result) {
       PyErr_Clear();
       return callback_failure();
     }
     const auto count = PyTuple_Check(result.get()) ? PyTuple_Size(result.get()) : 0;
     const bool tuple = count == 2 || (bound_ && count == 3);
     const bool valid = tuple && PyUnicode_Check(PyTuple_GetItem(result.get(), 0)) &&
                        PyBytes_Check(PyTuple_GetItem(result.get(), 1)) &&
                        (count != 3 || PyUnicode_Check(PyTuple_GetItem(result.get(), 2)));
     if (!valid) {
       return Error{
           tllib::core::ErrorCode::invalid_argument,
           "Python provider must return contract and bytes; bound evaluators may add their status",
           {},
           {},
           {},
           "INVALID_PROVIDER_OUTPUT"};
     }
     PyObject* label = PyTuple_GetItem(result.get(), 0);
     PyObject* bytes = PyTuple_GetItem(result.get(), 1);
     Py_ssize_t size = 0;
     const char* str = PyUnicode_AsUTF8AndSize(label, &size);
     if (!str) {
       PyErr_Clear();
       return callback_failure();
     }
     std::string output_contract(str, static_cast<std::size_t>(size));
     std::string output_payload(PyBytes_AsString(bytes),
                                static_cast<std::size_t>(PyBytes_Size(bytes)));
     p::ProviderResponse response{std::move(output_contract), std::move(output_payload)};
     if (count == 3) {
       Py_ssize_t n = 0;
       const char* status = PyUnicode_AsUTF8AndSize(PyTuple_GetItem(result.get(), 2), &n);
       if (!status) {
         PyErr_Clear();
         return callback_failure();
       }
       response.evaluation_status = std::string(status, static_cast<std::size_t>(n));
     }
     return response;
   }

 private:
  Callable callback_;
  bool bound_;
};
p::PayloadValidator validator(Callable callback) {
  return [callback = std::move(callback)](std::string_view payload) -> bool {
    GIL gil;
    const auto size = static_cast<Py_ssize_t>(payload.size());
    OwnedPyObject arg(PyBytes_FromStringAndSize(payload.data(), size));
    if (!arg) {
      PyErr_Clear();
      return false;
    }
    OwnedPyObject answer(PyObject_CallFunctionObjArgs(callback->get(), arg.get(), nullptr));
    if (!answer) {
      PyErr_Clear();
      return false;
    }
    // Boolean contract: never silently coerce arbitrary Python objects.
    return PyBool_Check(answer.get()) && answer.get() == Py_True;
  };
}
PyObject* set_error(const Error& error){
  if(!error_class){PyErr_SetString(PyExc_RuntimeError,"Native provider error class unavailable");return nullptr;}
  const std::string stable=error.stable_code.value_or("");
  PyObject* target=error_class;
  const char* category="internal";
  if (stable == "PROVIDER_REQUIRED" || stable == "CriticalThresholdProviderUnavailable" ||
      stable == "MASTER_OPAQUE_PROVIDER_REQUIRED") {
    target = provider_required_class;
    category = "provider_required";
  } else if (stable == "OUTCOME_INDETERMINATE") {
    target = indeterminate_outcome_class;
    category = "indeterminate_outcome";
  } else if (stable == "CANCELLED" || stable == "TIMEOUT") {
    target = cancelled_error_class;
    category = "cancelled";
  } else if (stable == "PROVIDER_INCOMPATIBLE" ||
             error.code == tllib::core::ErrorCode::unsupported_version) {
    target=incompatible_specs_class;category="incompatible_specs";
  } else if (stable.starts_with("PROVIDER_") || stable == "INVALID_PROVIDER_OUTPUT" ||
             stable == "INVALID_PROVIDER_INPUT" || stable == "MASTER_OPAQUE_PROVIDER_FAILURE") {
    target=provider_execution_class;category="provider_execution";
  } else if (error.code == tllib::core::ErrorCode::unavailable_capability) {
    target=feature_unavailable_class;category="feature_unavailable";
  } else if (error.code == tllib::core::ErrorCode::invalid_identifier ||
             error.code == tllib::core::ErrorCode::invalid_shape ||
             error.code == tllib::core::ErrorCode::invalid_argument ||
             error.code == tllib::core::ErrorCode::out_of_range ||
             error.code == tllib::core::ErrorCode::invalid_domain) {
    target=validation_error_class;category="validation";
  }
  if(!target)target=error_class;
  PyObject* instance=PyObject_CallFunction(target,"s#",error.message.data(),
    static_cast<Py_ssize_t>(error.message.size()));
  if(!instance)return nullptr;
  const auto generic_code=[](tllib::core::ErrorCode category)->std::string {
    switch(category){
      case tllib::core::ErrorCode::invalid_argument:return "INVALID_ARGUMENT";
      case tllib::core::ErrorCode::invalid_identifier:return "INVALID_IDENTIFIER";
      case tllib::core::ErrorCode::unsupported_version:return "UNSUPPORTED_VERSION";
      case tllib::core::ErrorCode::invalid_shape:return "INVALID_SHAPE";
      case tllib::core::ErrorCode::out_of_range:return "OUT_OF_RANGE";
      case tllib::core::ErrorCode::invalid_domain:return "INVALID_DOMAIN";
      case tllib::core::ErrorCode::unavailable_capability:return "UNAVAILABLE_CAPABILITY";
      case tllib::core::ErrorCode::internal_error:return "INTERNAL_ERROR";
    }
    return "INTERNAL_ERROR";
  };
  const std::string code=error.stable_code.value_or(generic_code(error.code));
  auto attr=[&](const char* key,PyObject* obj)->bool {
    if(!obj)return false;
    const int status=PyObject_SetAttrString(instance,key,obj);
    Py_DECREF(obj);return status==0;
  };
  PyObject* ctx=PyDict_New();
  if(!ctx){Py_DECREF(instance);return nullptr;}
  for(const auto& [key,value]:error.context){
    PyObject* val=PyUnicode_FromStringAndSize(value.data(),static_cast<Py_ssize_t>(value.size()));
    if(!val || PyDict_SetItemString(ctx,key.c_str(),val)<0){
      Py_XDECREF(val);Py_DECREF(ctx);Py_DECREF(instance);return nullptr;
    }
    Py_DECREF(val);
  }
  PyObject* feature=error.feature_id?PyUnicode_FromString(error.feature_id->c_str()):Py_NewRef(Py_None);
  PyObject* provenance=error.provenance?PyUnicode_FromString(error.provenance->c_str()):Py_NewRef(Py_None);
  PyObject* fields[]={
    PyUnicode_FromString(code.c_str()),
    feature,
    provenance,
    ctx,
    PyUnicode_FromString(category)
  };
  const char* names[]={"code","feature_id","specs_provenance","context","category"};
  for(std::size_t i=0;i<5;++i){
    if(!attr(names[i],fields[i])){
      for(std::size_t j=i+1;j<5;++j)Py_XDECREF(fields[j]);
      Py_DECREF(instance);
      return nullptr;
    }
  }
  PyErr_SetObject(target,instance);
  Py_DECREF(instance);
  return nullptr;
}

PyObject* canonical_identity(PyObject* args, bool feature){
  PyObject* value=nullptr;
  if(!PyArg_ParseTuple(args,"U",&value))return nullptr;
  Py_ssize_t n=0;
  const char* bytes=PyUnicode_AsUTF8AndSize(value,&n);
  if(!bytes)return nullptr;
  const std::string_view text(bytes,static_cast<std::size_t>(n));
  if(feature){
    auto parsed=tllib::core::FeatureId::parse(text);
    if(!parsed)return set_error(*parsed.error_if());
    const auto& normalized=parsed.value_if()->str();
    return PyUnicode_FromStringAndSize(normalized.data(),static_cast<Py_ssize_t>(normalized.size()));
  }
  auto parsed=tllib::core::DomainId::parse(text);
  if(!parsed)return set_error(*parsed.error_if());
  const auto& normalized=parsed.value_if()->str();
  return PyUnicode_FromStringAndSize(normalized.data(),static_cast<Py_ssize_t>(normalized.size()));
}
PyObject* canonical_feature_id(PyObject*,PyObject* args){return canonical_identity(args,true);}
PyObject* canonical_domain_id(PyObject*,PyObject* args){return canonical_identity(args,false);}
PyObject* canonical_execution_status(PyObject*,PyObject* args){
  PyObject* value=nullptr;
  if(!PyArg_ParseTuple(args,"U",&value))return nullptr;
  Py_ssize_t n=0;
  const char* bytes=PyUnicode_AsUTF8AndSize(value,&n);
  if(!bytes)return nullptr;
  const std::string_view original(bytes,static_cast<std::size_t>(n));
  auto parsed=tllib::core::parse_execution_status(original);
  if(!parsed)return set_error(*parsed.error_if());
  return PyUnicode_FromStringAndSize(original.data(),static_cast<Py_ssize_t>(original.size()));
}

void registry_destroy(PyObject* capsule) {
  auto* data = checked_capsule<p::ProviderRegistry>(capsule, registry_capsule, &registry_cookie);
  if (data)
    delete data;
  else
    PyErr_Clear();
}
void cancellation_destroy(PyObject* capsule) {
  auto* data =
      checked_capsule<r::CancellationSource>(capsule, cancellation_capsule, &cancellation_cookie);
  if (data)
    delete data;
  else
    PyErr_Clear();
}
#include "resource_bridge.hpp"

// The examination adapter uses the resource and response codecs above.
#include "master_examination_bridge.hpp"

PyObject* create_registry(PyObject*, PyObject* args) {
  PyObject* items = nullptr;
  if (!PyArg_ParseTuple(args, "O", &items))
    return nullptr;
  OwnedPyObject seq(PySequence_Tuple(items));
  if (!seq)
    return nullptr;
  p::ProviderRegistry::Builder builder;
  const Py_ssize_t count = PyTuple_Size(seq.get());
  for (Py_ssize_t i = 0; i < count; ++i) {
    PyObject* item = PyTuple_GetItem(seq.get(), i);
    if (!PyDict_Check(item)) {
      PyErr_SetString(PyExc_TypeError, "registration must be a dict");
      return nullptr;
    }
    std::string cid, version, id, input, output, provenance;
    Callable callback, input_check, output_check;
    const auto text = [&](const char* key, std::string& value) {
      return text_field(item, key, value);
    };
    if (!text("capability_id", cid) || !text("interface_version", version))
      return nullptr;
    if (!text("provider_id", id) || !text("input_contract", input))
      return nullptr;
    if (!text("output_contract", output) || !text("provenance", provenance))
      return nullptr;
    if (!callable_field(item, "callback", callback))
      return nullptr;
    if (!callable_field(item, "validate_input", input_check))
      return nullptr;
    if (!callable_field(item, "validate_output", output_check))
      return nullptr;
    PyObject* safety = PyDict_GetItemString(item, "concurrent_safe");
    if (safety && !PyBool_Check(safety)) {
      PyErr_SetString(PyExc_TypeError, "concurrent_safe must be bool");
      return nullptr;
    }
    auto cap = p::CapabilityId::parse(cid);
    auto ver = tllib::core::Version::parse(version);
    if (!cap || !ver)
      return set_error(!cap ? *cap.error_if() : *ver.error_if());
    p::ProviderDescriptor desc{
        .capability = *cap.value_if(),
        .interface_version = *ver.value_if(),
        .provider_id = std::move(id),
        .input_contract = std::move(input),
        .output_contract = std::move(output),
        .provenance = std::move(provenance),
        .concurrent_safe = safety == Py_True,
    };
    std::optional<rs::ResourceBinding> binding;
    if (!parse_binding(item, binding))
      return nullptr;
    auto impl = std::make_shared<PythonProvider>(std::move(callback), binding.has_value());
    auto in = validator(std::move(input_check));
    auto out = validator(std::move(output_check));
    auto inserted = builder.add(
        {std::move(desc), std::move(impl), std::move(in), std::move(out), std::move(binding)});
    if (!inserted)
      return set_error(*inserted.error_if());
  }
  auto frozen = builder.freeze();
  if (!frozen)
    return set_error(*frozen.error_if());
  return make_capsule(std::make_unique<p::ProviderRegistry>(std::move(frozen).take_value()),
                      registry_capsule, &registry_cookie, registry_destroy);
}
PyObject* new_source(PyObject*,PyObject*){
  return make_capsule(std::make_unique<r::CancellationSource>(), cancellation_capsule,
                      &cancellation_cookie, cancellation_destroy);
}
PyObject* request_stop(PyObject*,PyObject* args){
  PyObject* obj=nullptr;
  if(!PyArg_ParseTuple(args,"O",&obj))return nullptr;
  auto* ptr =
      checked_capsule<r::CancellationSource>(obj, cancellation_capsule, &cancellation_cookie);
  if(!ptr)return nullptr;
  if(ptr->request_stop())Py_RETURN_TRUE;
  Py_RETURN_FALSE;
}
PyObject* invoke(PyObject*,PyObject* args){
  PyObject *owner=nullptr,*request=nullptr,*settings=nullptr;
  if(!PyArg_ParseTuple(args,"OOO",&owner,&request,&settings))return nullptr;
  auto* registry = checked_capsule<p::ProviderRegistry>(owner, registry_capsule, &registry_cookie);
  if(!registry)return nullptr;
  if(!PyDict_Check(request)||!PyDict_Check(settings)){
    PyErr_SetString(PyExc_TypeError,"request and context must be dictionaries");return nullptr;
  }
  std::string feature,capability,operation,input_contract,payload,snapshot,correlation,version;
  if(!text_field(request,"feature_id",feature) ||
     !text_field(request,"capability_id",capability) ||
     !text_field(request,"operation_id",operation) ||
     !text_field(request,"input_contract",input_contract) ||
     !payload_field(request,"payload",payload) ||
     !text_field(request,"specs_fingerprint",snapshot) ||
     !text_field(request,"correlation_id",correlation) ||
     !text_field(request,"interface_version",version))return nullptr;
  auto fid=tllib::core::FeatureId::parse(feature);
  auto cap=p::CapabilityId::parse(capability);
  auto ver=tllib::core::Version::parse(version);
  auto fingerprint=tllib::core::Fingerprint::parse(snapshot);
  if(!fid)return set_error(*fid.error_if());
  if(!cap)return set_error(*cap.error_if());
  if(!ver)return set_error(*ver.error_if());
  if(!fingerprint)return set_error(*fingerprint.error_if());
  p::ProviderRequest req{*fid.value_if(),*cap.value_if(),std::move(operation),
    std::move(input_contract),std::move(payload),std::move(snapshot),std::move(correlation)};
  if (PyDict_GetItemString(request, "resource_id") &&
      !text_field(request, "resource_id", req.resource_id))
    return nullptr;
  if (PyDict_GetItemString(request, "expected_output_contract") &&
      !text_field(request, "expected_output_contract", req.expected_output_contract))
    return nullptr;
  r::ExecutionContext context;
  if (!context_from_settings(settings, context))
    return nullptr;
  std::optional<Result<p::ProviderResponse>> response;
  // Only native code runs without the GIL. PythonProvider and Python validators reacquire it.
  try {
    nb::gil_scoped_release release;
    response.emplace(p::invoke_registered(*registry, req, *ver.value_if(), context));
  } catch (const std::bad_alloc&) {
    throw;
  } catch (...) {
    response.emplace(callback_failure());
  }
  if(!*response)return set_error(*response->error_if());
  return provider_response_tuple(*response->value_if(), !req.resource_id.empty());
}
// No C++ exception may cross the CPython extension boundary.
using NativeEntry=PyObject* (*)(PyObject*,PyObject*);
PyObject* guarded(NativeEntry entry,PyObject* self,PyObject* args){
  try{return entry(self,args);}
  catch(const std::bad_alloc&){return PyErr_NoMemory();}
  catch(...){
    PyErr_SetString(PyExc_RuntimeError,"Native provider bridge failed");
    return nullptr;
  }
}
PyObject* inspect_buffer(PyObject*,PyObject*);
PyObject* same_buffer_start(PyObject*,PyObject*);
PyObject* safe_canonical_feature_id(PyObject* self,PyObject* args){return guarded(canonical_feature_id,self,args);}
PyObject* safe_canonical_domain_id(PyObject* self,PyObject* args){return guarded(canonical_domain_id,self,args);}
PyObject* safe_canonical_execution_status(PyObject* self,PyObject* args){return guarded(canonical_execution_status,self,args);}
PyObject* safe_create_registry(PyObject* self,PyObject* args){return guarded(create_registry,self,args);}
PyObject* safe_invoke(PyObject* self,PyObject* args){return guarded(invoke,self,args);}
PyObject* safe_new_source(PyObject* self,PyObject* args){return guarded(new_source,self,args);}
PyObject* safe_request_stop(PyObject* self,PyObject* args){return guarded(request_stop,self,args);}
PyObject* safe_inspect_buffer(PyObject* self,PyObject* args){return guarded(inspect_buffer,self,args);}
PyObject* safe_new_resource_owner(PyObject* self, PyObject* args) {
  return guarded(new_resource_owner, self, args);
}
PyObject* safe_inspect_resource_binding(PyObject* self, PyObject* args) {
  return guarded(inspect_resource_binding, self, args);
}
PyObject* safe_inspect_bound_buffer(PyObject* self, PyObject* args) {
  return guarded(inspect_bound_buffer, self, args);
}
PyObject* safe_same_buffer_start(PyObject* self,PyObject* args){return guarded(same_buffer_start,self,args);}
PyObject* native_version(PyObject*, PyObject*) {
  const auto version = tllib::native_build_info().version;
  return PyUnicode_FromStringAndSize(version.data(), static_cast<Py_ssize_t>(version.size()));
}

struct BufferLease final {
  Py_buffer buffer{};
  bool held=false;
  explicit BufferLease(PyObject* source) {
    held=PyObject_GetBuffer(source,&buffer,PyBUF_FORMAT|PyBUF_STRIDES)==0;
  }
  ~BufferLease(){if(held)PyBuffer_Release(&buffer);}
  BufferLease(const BufferLease&)=delete;
  BufferLease& operator=(const BufferLease&)=delete;
};

// Only borrows a numeric Python buffer during this synchronous call.
// No pointer or ArrayView survives the PyBuffer_Release at function exit.
PyObject* inspect_buffer(PyObject*,PyObject* args) {
  PyObject* source=nullptr;
  if(!PyArg_ParseTuple(args,"O",&source))return nullptr;
  BufferLease lease(source);
  const auto fail=[](const char* message,const char* code)->PyObject* {
    return set_error(Error{tllib::core::ErrorCode::invalid_argument,message,{},{},{},code});
  };
  if(!lease.held) {PyErr_Clear();return fail("Object does not export a buffer","NOT_A_BUFFER");}
  const auto& b=lease.buffer;
  if(b.ndim<1 || b.ndim>2 || !b.shape)
    return fail("Only 1D/2D numeric buffers are supported","INVALID_SHAPE");
  if (b.len < 0 || b.itemsize <= 0 || (b.len > 0 && !b.buf))
    return fail("Invalid buffer size or missing storage", "INVALID_BUFFER");
  if (b.suboffsets)
    for (int i = 0; i < b.ndim; ++i)
      if (b.suboffsets[i] >= 0)
        return fail("Indirect buffers are not supported", "INVALID_BUFFER");
  if(PyBuffer_IsContiguous(&lease.buffer,'A')!=1)
    return fail("Buffer is not contiguous; explicit user copy is required","NON_CONTIGUOUS_BUFFER");
  tllib::core::DType dtype{};
  std::string_view format = b.format ? b.format : "";
  // Native byte order, including the standard-size spelling. PEP 3118
  // signed long is four bytes on Windows (LLP64), but not on LP64.
  if (!format.empty() && (format.front() == '@' || format.front() == '='))
    format.remove_prefix(1);
  const char* dtype_name = nullptr;
  if ((format == "i" || format == "l") && b.itemsize == 4) {
    dtype = tllib::core::DType::int32;
    dtype_name = "int32";
  } else if (format == "d" && b.itemsize == 8) {
    dtype = tllib::core::DType::float64;
    dtype_name = "float64";
  } else
    return fail("Unsupported or non-native numeric buffer dtype", "UNSUPPORTED_DTYPE");
  std::array<std::size_t,2> shape{};
  std::array<std::ptrdiff_t,2> strides{};
  for(int i=0;i<b.ndim;++i){
    if(b.shape[i]<0)return fail("Negative dimension","INVALID_SHAPE");
    shape[static_cast<std::size_t>(i)]=static_cast<std::size_t>(b.shape[i]);
    if(b.strides)strides[static_cast<std::size_t>(i)]=static_cast<std::ptrdiff_t>(b.strides[i]);
  }
  if(!b.strides){
    std::size_t next=static_cast<std::size_t>(b.itemsize);
    for(int i=b.ndim-1;i>=0;--i) {
      if(next>static_cast<std::size_t>(std::numeric_limits<std::ptrdiff_t>::max()))
        return fail("Implicit stride overflow","SHAPE_OVERFLOW");
      strides[static_cast<std::size_t>(i)]=static_cast<std::ptrdiff_t>(next);
      if(shape[static_cast<std::size_t>(i)]>0 &&
         next>std::numeric_limits<std::size_t>::max()/shape[static_cast<std::size_t>(i)])
        return fail("Implicit stride overflow","SHAPE_OVERFLOW");
      next*=shape[static_cast<std::size_t>(i)];
    }
  }
  const std::size_t rank=static_cast<std::size_t>(b.ndim);
  const std::size_t nbytes=static_cast<std::size_t>(b.len);
  // A contiguous export must describe exactly its logical byte extent.
  std::size_t logical = static_cast<std::size_t>(b.itemsize);
  if (shape[0] == 0 || (rank == 2 && shape[1] == 0)) {
    logical = 0;
  } else {
    for (std::size_t i = 0; i < rank; ++i) {
      if (logical > std::numeric_limits<std::size_t>::max() / shape[i])
        return fail("Buffer size overflow", "SHAPE_OVERFLOW");
      logical *= shape[i];
    }
  }
  if (logical != nbytes)
    return fail("Buffer byte length differs from shape", "INVALID_BUFFER");
  tllib::core::Result<tllib::core::ArrayView> checked =
      b.readonly ? tllib::core::ArrayView::create(
        std::span<const std::byte>(reinterpret_cast<const std::byte*>(b.buf),nbytes),
        0,dtype,std::span(shape.data(),rank),std::span(strides.data(),rank))
      : tllib::core::ArrayView::create_mutable(
        std::span<std::byte>(reinterpret_cast<std::byte*>(b.buf),nbytes),
        0,dtype,std::span(shape.data(),rank),std::span(strides.data(),rank));
  if(!checked)return set_error(*checked.error_if());
  PyObject* dimensions=PyTuple_New(b.ndim);
  PyObject* steps=PyTuple_New(b.ndim);
  if(!dimensions || !steps){Py_XDECREF(dimensions);Py_XDECREF(steps);return nullptr;}
  for(int i=0;i<b.ndim;++i){
    PyObject* dim=PyLong_FromSize_t(shape[static_cast<std::size_t>(i)]);
    PyObject* step=PyLong_FromLongLong(static_cast<long long>(strides[static_cast<std::size_t>(i)]));
    if(!dim || !step){Py_XDECREF(dim);Py_XDECREF(step);Py_DECREF(dimensions);Py_DECREF(steps);return nullptr;}
    if (PyTuple_SetItem(dimensions, i, dim) < 0) {
      Py_DECREF(step);
      Py_DECREF(dimensions);
      Py_DECREF(steps);
      return nullptr;
    }
    if (PyTuple_SetItem(steps, i, step) < 0) {
      Py_DECREF(dimensions);
      Py_DECREF(steps);
      return nullptr;
    }
  }
  PyObject* result=PyDict_New();
  if(!result){Py_DECREF(dimensions);Py_DECREF(steps);return nullptr;}
  const auto put=[&](const char* key,PyObject* value)->bool {
    if(!value)return false;
    const int rc=PyDict_SetItemString(result,key,value);
    Py_DECREF(value);return rc==0;
  };
  const char* layout=checked.value_if()->layout()==tllib::core::Layout::row_major?"row_major":
    checked.value_if()->layout()==tllib::core::Layout::column_major?"column_major":"strided";
  const auto put_owned=[&](const char* key,PyObject*& value)->bool {
    PyObject* owned=std::exchange(value,nullptr);
    return put(key,owned);
  };
  const bool ok=put("dtype",PyUnicode_FromString(dtype_name)) &&
    put_owned("shape",dimensions) && put_owned("strides",steps) &&
    put("layout",PyUnicode_FromString(layout)) &&
    put("readonly",PyBool_FromLong(b.readonly)) &&
    put("nbytes",PyLong_FromSize_t(nbytes)) &&
    put("zero_copy",PyBool_FromLong(1));
  if(!ok){Py_XDECREF(dimensions);Py_XDECREF(steps);Py_DECREF(result);return nullptr;}
  return result;
}

// Tests whether two Python exporters currently reference the same first byte,
// without ever exposing a native process address to Python callers.
PyObject* same_buffer_start(PyObject*,PyObject* args){
  PyObject *a=nullptr,*b=nullptr;
  if(!PyArg_ParseTuple(args,"OO",&a,&b))return nullptr;
  BufferLease left(a),right(b);
  if(!left.held || !right.held){PyErr_Clear();return set_error(Error{
    tllib::core::ErrorCode::invalid_argument,"Object does not export a buffer",{},{},{},"NOT_A_BUFFER"});}
  if(left.buffer.buf==right.buffer.buf)Py_RETURN_TRUE;
  Py_RETURN_FALSE;
}

#include "m01_health.inc"
#include "m01_profile_resistance.inc"
#include "m01_fidelity.inc"

PyObject* bind_assess_fairness_017(PyObject*, PyObject* args) {
  return tllib::python_scientific::fairness(args, set_error);
}
PyObject* safe_assess_fairness_017(PyObject* self, PyObject* args) {
  return guarded(bind_assess_fairness_017, self, args);
}
PyObject* bind_evaluate_robustness_034(PyObject*, PyObject* args) {
  return tllib::python_scientific::robustness(args, set_error);
}
PyObject* safe_evaluate_robustness_034(PyObject* self, PyObject* args) {
  return guarded(bind_evaluate_robustness_034, self, args);
}
PyObject* bind_reproduction_rate(PyObject*, PyObject* args) {
  return tllib::python_scientific::reproduction_rate(args, set_error);
}
PyObject* safe_reproduction_rate(PyObject* self, PyObject* args) {
  return guarded(bind_reproduction_rate, self, args);
}
PyObject* bind_reproduction_regime(PyObject*, PyObject* args) {
  return tllib::python_scientific::reproduction_regime(args, set_error);
}
PyObject* safe_reproduction_regime(PyObject* self, PyObject* args) {
  return guarded(bind_reproduction_regime, self, args);
}
PyObject* bind_critical_reproduction_threshold(PyObject*, PyObject* args) {
  return tllib::python_scientific::critical_reproduction_threshold(args, set_error);
}
PyObject* safe_critical_reproduction_threshold(PyObject* self, PyObject* args) {
  return guarded(bind_critical_reproduction_threshold, self, args);
}

PyObject* bind_construct_scientific_descriptor(PyObject*, PyObject* args) {
  return tllib::python_records::construct(args, set_error);
}
PyObject* safe_construct_scientific_descriptor(PyObject* self, PyObject* args) {
  return guarded(bind_construct_scientific_descriptor, self, args);
}
PyObject* bind_inspect_scientific_boundary(PyObject*, PyObject* args) {
  return tllib::python_records::boundary(args, set_error);
}
PyObject* safe_inspect_scientific_boundary(PyObject* self, PyObject* args) {
  return guarded(bind_inspect_scientific_boundary, self, args);
}
PyObject* bind_examine_scientific_property(PyObject*, PyObject* args) {
  return tllib::python_records::examine(args, set_error);
}
PyObject* safe_examine_scientific_property(PyObject* self, PyObject* args) {
  return guarded(bind_examine_scientific_property, self, args);
}
PyObject* bind_check_scientific_value(PyObject*, PyObject* args) {
  return tllib::python_records::scientific_value(args, set_error);
}
PyObject* safe_check_scientific_value(PyObject* self, PyObject* args) {
  return guarded(bind_check_scientific_value, self, args);
}

PyMethodDef methods[] = {
    {"cohort_metrics", safe_m01_cohort, METH_VARARGS,
     "Evaluate metrics on supplied compatible profiles."},
    {"resistance_total", safe_m01_resistance, METH_VARARGS,
     "Evaluate the four-term resistance sum."},
    {"local_fidelity", safe_m01_fidelity, METH_VARARGS,
     "Evaluate supplied fidelity operands and local guards."},
    {"system_health", safe_m01_health, METH_VARARGS,
     "Evaluate the native five-term health expression."},
    {"construct_scientific_descriptor", safe_construct_scientific_descriptor, METH_VARARGS,
     "Native contract-scoped scientific record."},
    {"inspect_scientific_boundary", safe_inspect_scientific_boundary, METH_VARARGS,
     "Native contract-scoped scientific record."},
    {"examine_scientific_property", safe_examine_scientific_property, METH_VARARGS,
     "Native contract-scoped scientific record."},
    {"check_scientific_value", safe_check_scientific_value, METH_VARARGS,
     "Native contract-scoped scientific record."},
    {"assess_fairness_017", safe_assess_fairness_017, METH_VARARGS,
     "Native local scientific operation."},
    {"evaluate_robustness_034", safe_evaluate_robustness_034, METH_VARARGS,
     "Native local scientific operation."},
    {"reproduction_rate", safe_reproduction_rate, METH_VARARGS,
     "Native local scientific operation."},
    {"reproduction_regime", safe_reproduction_regime, METH_VARARGS,
     "Native local scientific operation."},
    {"critical_reproduction_threshold", safe_critical_reproduction_threshold, METH_VARARGS,
     "Native local scientific operation."},
    {"canonical_feature_id", safe_canonical_feature_id, METH_VARARGS,
     "Parse via native C++ FeatureId Result."},
    {"canonical_domain_id", safe_canonical_domain_id, METH_VARARGS,
     "Parse via native C++ DomainId Result."},
    {"canonical_execution_status", safe_canonical_execution_status, METH_VARARGS,
     "Parse via native C++ ExecutionStatus Result."},
    {"inspect_buffer", safe_inspect_buffer, METH_VARARGS,
     "Inspect a borrowed contiguous numeric buffer; no copy."},
    {"same_buffer_start", safe_same_buffer_start, METH_VARARGS,
     "Diagnostic pointer equality without exposing addresses."},
    {"native_version", native_version, METH_NOARGS, "Version of the compiled C++ package."},
    {"create_provider_registry", safe_create_registry, METH_VARARGS,
     "Freeze explicit native provider registrations."},
    {"invoke_provider", safe_invoke, METH_VARARGS,
     "Invoke native provider with structured errors."},
    {"new_resource_owner", safe_new_resource_owner, METH_VARARGS,
     "Create an explicit host resource owner."},
    {"inspect_resource_binding", safe_inspect_resource_binding, METH_VARARGS,
     "Inspect resource metadata without invocation."},
    {"inspect_bound_buffer", safe_inspect_bound_buffer, METH_VARARGS,
     "Inspect the resource buffer under its owner lease."},
    {"new_cancellation_source", safe_new_source, METH_NOARGS,
     "Create cooperative cancellation source."},
    {"request_stop", safe_request_stop, METH_VARARGS, "Request cooperative cancellation."},
    {nullptr, nullptr, 0, nullptr}};
// The legacy CPython methods and nanobind additions are registered in one module.
// Both adapters borrow the very same checked capsule-owned C++ objects.
void initialize_bridge(nb::module_& module) {
  if (PyModule_AddFunctions(module.ptr(), methods) < 0)
    throw nb::python_error();
  error_class = PyErr_NewException("tllib._native.TllibError", PyExc_Exception, nullptr);
  if (!error_class)
    throw nb::python_error();
  if (PyModule_AddObject(module.ptr(), "TllibError", error_class) < 0) {
    Py_DECREF(error_class);
    throw nb::python_error();
  }
  struct Derived {
    const char* name;
    const char* qualified;
    PyObject** target;
  };
  const Derived derived[] = {
      {"ValidationError", "tllib._native.ValidationError", &validation_error_class},
      {"FeatureUnavailableError", "tllib._native.FeatureUnavailableError",
       &feature_unavailable_class},
      {"ProviderRequiredError", "tllib._native.ProviderRequiredError", &provider_required_class},
      {"ProviderExecutionError", "tllib._native.ProviderExecutionError", &provider_execution_class},
      {"IncompatibleSpecsError", "tllib._native.IncompatibleSpecsError", &incompatible_specs_class},
      {"CancelledError", "tllib._native.CancelledError", &cancelled_error_class},
      {"IndeterminateOutcomeError", "tllib._native.IndeterminateOutcomeError",
       &indeterminate_outcome_class},
  };
  for (const auto& entry : derived) {
    PyObject* klass = PyErr_NewException(entry.qualified, error_class, nullptr);
    if (!klass)
      throw nb::python_error();
    if (PyModule_AddObject(module.ptr(), entry.name, klass) < 0) {
      Py_DECREF(klass);
      throw nb::python_error();
    }
    *entry.target = klass;
  }
}

nb::dict linked_build_info() {
  const auto info = tllib::native_build_info();
  nb::dict result;
  result["version"] = nb::str(info.version.data(), info.version.size());
  result["specs_commit"] = nb::str(info.specs_commit.data(), info.specs_commit.size());
  result["catalog_sha256"] = nb::str(info.catalog_sha256.data(), info.catalog_sha256.size());
  result["catalog_feature_count"] = nb::int_(info.catalog_feature_count);
  return result;
}

bool registry_has_capability(nb::handle owner, nb::str capability) {
  auto* registry =
      checked_capsule<p::ProviderRegistry>(owner.ptr(), registry_capsule, &registry_cookie);
  if (!registry)
    throw nb::python_error();
  Py_ssize_t size = 0;
  const char* value = PyUnicode_AsUTF8AndSize(capability.ptr(), &size);
  if (!value)
    throw nb::python_error();
  const auto parsed =
      p::CapabilityId::parse(std::string_view(value, static_cast<std::size_t>(size)));
  if (!parsed) {
    set_error(*parsed.error_if());
    throw nb::python_error();
  }
  return registry->find(*parsed.value_if()) != nullptr;
}

bool cancellation_requested(nb::handle owner) {
  auto* source = checked_capsule<r::CancellationSource>(owner.ptr(), cancellation_capsule,
                                                        &cancellation_cookie);
  if (!source)
    throw nb::python_error();
  return source->token().stop_requested();
}

#ifdef TLLIB_TEST_NATIVE_CONSUMER
// Compiled only into the non-installable integration-test extension. Owning
// Python arguments stay alive until the native worker has finished and the
// GIL is held again. No pointer, alternate provider registry or token is exported.
nb::object test_dispatch_provider(nb::object registry_owner, nb::object source_owner) {
  auto* registry = checked_capsule<p::ProviderRegistry>(registry_owner.ptr(), registry_capsule,
                                                        &registry_cookie);
  if (!registry)
    throw nb::python_error();
  auto* source = checked_capsule<r::CancellationSource>(source_owner.ptr(), cancellation_capsule,
                                                        &cancellation_cookie);
  if (!source)
    throw nb::python_error();
  r::ExecutionContext context;
  context.cancellation = source->token();
  std::optional<Result<std::string>> response;
  std::exception_ptr failure;
  {
    nb::gil_scoped_release release;
    // Exercise callbacks and validators from a genuine C++-created thread.
    // The thread is an explicit test harness, not production scheduling.
    std::thread worker([&] {
      try {
        response.emplace(tllib::test::dispatch_provider_fixture(*registry, context));
      } catch (...) {
        failure = std::current_exception();
      }
    });
    worker.join();
  }
  if (failure)
    std::rethrow_exception(failure);
  if (!response)
    throw std::logic_error("Native integration test did not return a result");
  if (!*response) {
    set_error(*response->error_if());
    throw nb::python_error();
  }
  const auto& value = *response->value_if();
  PyObject* bytes = PyBytes_FromStringAndSize(value.data(), static_cast<Py_ssize_t>(value.size()));
  if (!bytes)
    throw nb::python_error();
  return nb::steal<nb::object>(bytes);
}
#endif
} // namespace

NB_MODULE(_native, module) {
  initialize_bridge(module);
  module.def("native_build_info", &linked_build_info);
  module.def("registry_has_capability", &registry_has_capability);
  module.def("cancellation_requested", &cancellation_requested);
  module.def("examine_master_opaque", [](nb::handle registry, nb::dict request, nb::dict settings) {
    OwnedPyObject args(PyTuple_Pack(3, registry.ptr(), request.ptr(), settings.ptr()));
    if (!args)
      throw nb::python_error();
    PyObject* result = guarded(examine_master_native, nullptr, args.get());
    if (!result)
      throw nb::python_error();
    return nb::steal<nb::object>(result);
  });
#ifdef TLLIB_TEST_NATIVE_CONSUMER
  module.def("_test_dispatch_provider", &test_dispatch_provider);
#endif
}
