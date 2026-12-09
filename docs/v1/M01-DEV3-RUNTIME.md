# M01 DEV 3: resource ports and local opaque examinations

Baseline `cca5b059af04b713be3fd309e4dbc4c57005563b`, adopted specification
`8d45656a9384c437bc972e0414735e2b689617c2`. This patch is a local implementation
candidate. It is not a conformity declaration and changes no scientific source.

- `ResourceAccess::create(owner, concurrent_reads)` creates one gate for one
  attested resource. Keep the owner alive; all aliases must share this gate.
  A lease pins its owner. Availability is advisory, distinct from access rights.
  The host must attest the real identity, ownership, physical extent and safety
  of the resource, including when used by code outside this registry. There is
  no global alias detection and no implicit parallelism.
- `ProviderRegistry::Builder::add` accepts an optional `ResourceBinding`.
  `ProviderRequest.resource_id` selects one exact capability/resource pair.
  The legacy unbound M00 port still works, but cannot be mixed with bound ports
  for the same capability. Metadata inspection never invokes a provider.
  `Invocation.resource_selection` carries the explicit choices through dispatch.
  Bound external mutations are refused pending #351; cancellation after an
  external call retains `OUTCOME_INDETERMINATE`.
- `ArrayLease` ties a native view to a lease, using the actual allocation extent
  and origin. Native strided read access is supported by the underlying
  `ArrayView`; no unqualified mutable layout is enabled. Row selection validates
  common scope and length, retaining one index mapping for data and targets.
  No hidden host-device transfer or payload copy. The candidate Python adapter
  retains the existing contiguous CPU `Py_buffer` restrictions and returns only
  metadata under the lease; no Python buffer pointer survives release. Reversed
  and unsupported Python views are refused, not silently copied.
- `domains::master::examine_opaque` uses the same registry and HC objects for
  MASTER-003/004/007/008/009/010/011/012/014. It preserves exact ordered references,
  unresolved items and provenance. Evaluated mode requires an explicitly bound
  read-only evaluator and, for the applicable contracts, a supplied read-only
  symbol. It does not construct, qualify or transform a Master. Provider status
  is preserved, never interpreted or inferred.
- Candidate Python API: `ResourceOwner`, `ResourceBinding`, `ProviderRegistry`
  selection and inspection, `OpaqueExaminationRequest`, `examine_master_opaque`.
  Reuse the same owner object for aliases; keep it alive while invoking. The
  original five-argument callback remains; bound callbacks receive a sixth
  metadata dict. The returned tuple is `(contract, bytes)` or `(contract, bytes,
  status)` for an evaluator. The metadata contains HC canonical bytes only at
  this explicit external bytes port. Pure native operations do not serialize.

## Validation and boundaries

22 selected native scenarios passed under GCC 14.2, C++20, with assertions and
warnings as errors, and in ASan/UBSan and TSan builds. The standalone CTest harness
used M00 headers verified against GitHub blob identities, not a complete clone.
The whole product build, wheel, Python callbacks and Windows remain untested.
The Python changes and their tests require review with the orchestrator.

Integrate the actual #288 reference/revision resolver, #342 PC05/09/11 contracts
and #344 PC29 examination interface before claiming the relevant obligations.
`SuppliedReadOnlySymbol` is a local supplied reference, not proof of resolution
or authority. No living TL system is implemented. The nine fixture-based test
scenarios do not certify the 77 specification acceptance cases. Conformity
manifest/evidence mapping and exact acceptance execution are pending. No claim
of free-threaded Python, subinterpreter or finalization support is made.
