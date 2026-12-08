// Local adapters. The synchronous borrowed float64 buffer is never retained.
// No profile validation or scientific compatibility is inferred from its shape.
tllib::core::Result<std::span<const double>> m01_profile_buffer(const BufferLease& lease) {
  using tllib::core::ErrorCode;
  constexpr auto feature="TLC-FC-16-COHORT-002";
  constexpr auto snapshot="8d45656a9384c437bc972e0414735e2b689617c2";
  const auto fail=[&](ErrorCode c,const char* code)->Error{return {c,code,feature,snapshot,{},code};};
  if(!lease.held)return fail(ErrorCode::invalid_argument,"NOT_A_BUFFER");
  const auto& b=lease.buffer;
  if(b.ndim!=1 || !b.shape || b.shape[0]!=12)
    return fail(ErrorCode::invalid_shape,"InvalidTraitCoordinateCount");
  std::string_view format=b.format?b.format:"";
  if(!format.empty() && (format.front()=='@'||format.front()=='='))format.remove_prefix(1);
  if(format!="d"||b.itemsize!=static_cast<Py_ssize_t>(sizeof(double)))
    return fail(ErrorCode::invalid_argument,"UNSUPPORTED_DTYPE");
  if(!b.buf || b.len!=static_cast<Py_ssize_t>(12*sizeof(double)) || (b.suboffsets && b.suboffsets[0]>=0))
    return fail(ErrorCode::invalid_argument,"INVALID_BUFFER");
  if(PyBuffer_IsContiguous(&b,'C')!=1)
    return fail(ErrorCode::invalid_shape,"NON_CONTIGUOUS_BUFFER");
  const std::array<std::size_t,1> shape{12};
  const std::array<std::ptrdiff_t,1> strides{static_cast<std::ptrdiff_t>(sizeof(double))};
  auto checked=tllib::core::ArrayView::create(
      {static_cast<const std::byte*>(b.buf),static_cast<std::size_t>(b.len)},
      0,tllib::core::DType::float64,shape,strides);
  if(!checked)return *checked.error_if();
  return std::span<const double>{reinterpret_cast<const double*>(checked.value_if()->data()),12};
}
PyObject* m01_cohort_impl(PyObject*,PyObject* args) {
  PyObject *a=nullptr,*b=nullptr,*left_signature=Py_None,*right_signature=Py_None;
  if(!PyArg_ParseTuple(args,"OO|OO",&a,&b,&left_signature,&right_signature))return nullptr;
  if ((left_signature == Py_None) != (right_signature == Py_None)) {
    PyErr_SetString(PyExc_TypeError,"Supply both representation signatures or neither");
    return nullptr;
  }
  BufferLease left(a);
  if(!left.held)PyErr_Clear();
  auto x=m01_profile_buffer(left);
  if(!x)return set_error(*x.error_if());
  BufferLease right(b);
  if(!right.held)PyErr_Clear();
  auto y=m01_profile_buffer(right);
  if(!y)return set_error(*y.error_if());
  auto calculate = [&]() -> tllib::core::Result<tllib::domains::cohort::CohortMetrics> {
    if (left_signature == Py_None)
      return tllib::domains::cohort::cohort_metrics(*x.value_if(),*y.value_if());
    auto ls = tllib::python_records::read<tllib::core::RepresentationSignature>(left_signature);
    auto rs = tllib::python_records::read<tllib::core::RepresentationSignature>(right_signature);
    return tllib::domains::cohort::cohort_metrics(*x.value_if(),ls,*y.value_if(),rs);
  };
  try {
    auto r=calculate();
    if(!r)return set_error(*r.error_if());
    return Py_BuildValue("(dd)",r.value_if()->euclidean_distance,r.value_if()->cosine_similarity);
  } catch (const tllib::python_records::PythonFailure&) {
    return nullptr;
  } catch (const Error& error) {
    return set_error(error);
  }
}
PyObject* safe_m01_cohort(PyObject* self,PyObject* args){return guarded(m01_cohort_impl,self,args);}
PyObject* m01_resistance_impl(PyObject*,PyObject* args){
  std::array<PyObject*,4> supplied{};
  PyObject* signatures = Py_None;
  if(!PyArg_ParseTuple(args,"OOOO|O",&supplied[0],&supplied[1],&supplied[2],&supplied[3],&signatures))return nullptr;
  std::array<std::optional<double>,4> v{};
  for(std::size_t i=0;i<v.size();++i){
    if(supplied[i]==Py_None)continue;
    if(!PyFloat_Check(supplied[i])){PyErr_SetString(PyExc_TypeError,"resistance operands must be float or None; convert explicitly");return nullptr;}
    v[i]=PyFloat_AsDouble(supplied[i]);
    if(PyErr_Occurred())return nullptr;
  }
  try {
    const tllib::domains::expansion::ResistanceInputs input{v[0],v[1],v[2],v[3]};
    const auto r = signatures == Py_None
        ? tllib::domains::expansion::resistance_total(input)
        : tllib::domains::expansion::resistance_total_checked(input,
            tllib::python_records::read<std::array<tllib::core::RepresentationSignature, 4>>(signatures));
    if(!r)return set_error(*r.error_if());
    return PyFloat_FromDouble(*r.value_if());
  } catch(const tllib::python_records::PythonFailure&) {
    return nullptr;
  } catch(const Error& error) {
    return set_error(error);
  }
}
PyObject* safe_m01_resistance(PyObject* self,PyObject* args){return guarded(m01_resistance_impl,self,args);}
