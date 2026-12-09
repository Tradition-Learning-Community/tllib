"""Explicit Python callback adapters for the native tllib provider port.

The C++ frozen registry remains the sole authority for provider dispatch and errors.
No providers are discovered, and no scientific fallback is implemented here.
"""
from __future__ import annotations

from dataclasses import dataclass, field
from enum import Enum
import re as _re
from typing import Callable, Iterable, TypeAlias, TypedDict, NotRequired, Literal, Mapping, Sequence
from types import MappingProxyType

from . import _native

TllibError = _native.TllibError
__version__: str = _native.native_version()
# Numeric release components; the full version string retains any suffix.
_version_match = _re.match(r"^(\d+)\.(\d+)\.(\d+)", __version__)
if _version_match is None:
    raise RuntimeError("Invalid native tllib version")
VERSION: tuple[int, int, int] = tuple(map(int, _version_match.groups()))


def get_version() -> str:
    """Return the full version of the installed native library."""
    return __version__


@dataclass(frozen=True)
class NativeBuildInfo:
    """Linked native package and catalogue provenance, not coverage."""

    version: str
    specs_commit: str
    catalog_sha256: str
    catalog_feature_count: int


def native_build_info() -> NativeBuildInfo:
    """Read provenance from the compiled C++ library."""
    return NativeBuildInfo(**_native.native_build_info())

def show_config() -> None:
    """Print native provenance and the current Python runtime environment."""
    import platform

    info = native_build_info()
    print("Tradition Learning Library")
    print(f"Version: {info.version}")
    print(f"Python: {platform.python_implementation()} {platform.python_version()}")
    print(f"Platform: {platform.system()} {platform.machine()}")
    print(f"Specs commit: {info.specs_commit}")
    print(f"Catalog SHA-256: {info.catalog_sha256}")
    print(f"Catalog features (not coverage): {info.catalog_feature_count}")


# Native errors are constructed with one assignment per structured field.
# Once set by C++, publicly documented fields cannot be reassigned or deleted.
_READONLY_ERROR_FIELDS = frozenset(
    ("code", "category", "feature_id", "specs_provenance", "context")
)


def _set_error_attribute(self: TllibError, name: str, value: object) -> None:
    if name in _READONLY_ERROR_FIELDS and name in vars(self):
        raise AttributeError(f"{name} is a read-only tllib error attribute")
    BaseException.__setattr__(self, name, value)


def _del_error_attribute(self: TllibError, name: str) -> None:
    if name in _READONLY_ERROR_FIELDS and name in vars(self):
        raise AttributeError(f"{name} is a read-only tllib error attribute")
    BaseException.__delattr__(self, name)


TllibError.__setattr__ = _set_error_attribute
TllibError.__delattr__ = _del_error_attribute



ValidationError = _native.ValidationError
FeatureUnavailableError = _native.FeatureUnavailableError
ProviderRequiredError = _native.ProviderRequiredError
ProviderExecutionError = _native.ProviderExecutionError
IncompatibleSpecsError = _native.IncompatibleSpecsError
CancelledError = _native.CancelledError
IndeterminateOutcomeError = _native.IndeterminateOutcomeError


@dataclass(frozen=True)
class FeatureId:
    """Immutable/hashable TLC-FC identity validated by the authoritative C++ parser."""

    value: str

    def __post_init__(self) -> None:
        object.__setattr__(self, "value", _native.canonical_feature_id(self.value))

    def __str__(self) -> str:
        return self.value


@dataclass(frozen=True)
class DomainId:
    """Immutable/hashable domain identity validated by C++, without normalization."""

    value: str

    def __post_init__(self) -> None:
        object.__setattr__(self, "value", _native.canonical_domain_id(self.value))

    def __str__(self) -> str:
        return self.value


class ExecutionStatus(str, Enum):
    """Closed native execution-status vocabulary (not a compliance claim)."""

    STRUCTURAL_ONLY = "structural_only"
    EXECUTABLE = "executable"
    CONDITIONALLY_EXECUTABLE = "conditionally_executable"
    UNSUPPORTED = "unsupported"


def parse_execution_status(value: str) -> ExecutionStatus:
    """Validate with the C++ parser and return the matching Python enum."""
    return ExecutionStatus(_native.canonical_execution_status(value))


ProviderCallback: TypeAlias = Callable[[str, str, bytes, str, str], tuple[str, bytes]]
PayloadValidator: TypeAlias = Callable[[bytes], bool]


class ResourceOwner:
    """Retain an attested host resource; reuse this owner for all its aliases."""
    __slots__ = ("_handle", "_id")

    def __init__(self, resource_id: str, owner: object, *, concurrent_reads: bool = False) -> None:
        self._handle = _native.new_resource_owner(resource_id, owner, concurrent_reads)
        self._id = resource_id

    @property
    def resource_id(self) -> str:
        return self._id


@dataclass(frozen=True)
class ResourceBinding:
    owner: ResourceOwner
    read_allowed: bool
    write_allowed: bool = False
    mode: Literal["read", "write"] = "read"
    configuration: Mapping[str, str] = field(default_factory=dict)
    replayability: Literal["unspecified", "replayable", "non_replayable"] = "unspecified"


@dataclass(frozen=True)
class ResourceBindingInfo:
    resource_id: str
    provider_id: str
    available: bool
    authorized: bool
    mode: str
    replayability: str


class BoundProviderContext(TypedDict):
    resource_id: str
    configuration: dict[str, str]
    reference_bundle: bytes | None
    opaque_input: bytes | None
    external_symbol: bytes | None
    dependency_domain: str


BoundProviderCallback: TypeAlias = Callable[
    [str, str, bytes, str, str, BoundProviderContext],
    tuple[str, bytes] | tuple[str, bytes, str],
]


class ScientificReferenceInput(TypedDict):
    source_path: str
    object_id: NotRequired[str | None]
    section: NotRequired[str | None]
    subsection: NotRequired[str | None]
    source_commit: NotRequired[str | None]
    line_range: NotRequired[tuple[int, int] | None]


class UnresolvedReferenceInput(TypedDict):
    unresolved_id: str
    classification: str
    source_reference: ScientificReferenceInput
    blocking_scope: str
    status: Literal["preserved_unresolved", "external_provider_required"]


class OpaqueValueInput(TypedDict):
    semantic_type_id: str
    payload: bytes
    source_reference: ScientificReferenceInput
    encoding: NotRequired[str | None]


class OpaqueEvaluationSelection(TypedDict):
    capability_id: str
    resource_id: str
    interface_version: str
    input_contract: str
    output_contract: str


class SuppliedReadOnlySymbol(TypedDict):
    domain: str
    reference: ScientificReferenceInput


@dataclass(frozen=True)
class OpaqueExaminationRequest:
    feature_id: str
    scientific_object_refs: tuple[str | ScientificReferenceInput, ...]
    relation_refs: tuple[str | ScientificReferenceInput, ...]
    unresolved_refs: tuple[UnresolvedReferenceInput, ...]
    source_provenance: dict[str, tuple[ScientificReferenceInput, ...]]
    opaque_inputs: OpaqueValueInput | None = None


@dataclass(frozen=True)
class OpaqueExaminationResult:
    feature_id: str
    representation: str
    evaluation_status: str
    scientific_object_refs: tuple[str, ...]
    relation_refs: tuple[str, ...]
    unresolved_refs: tuple[str, ...]
    dependencies: tuple[str, ...]
    descriptor: bytes
    provenance: bytes
    provider_response: ProviderResponse | None
    external_symbol: bytes | None
    package_status: str | None = None
    scientific_status: str | None = None
    execution_status: str | None = None


@dataclass(frozen=True)
class ProviderRegistration:
    """A caller-supplied capability and its owned Python callback.

    The interface contracts must refer to the consuming feature's published contract.
    """

    capability_id: str
    interface_version: str
    provider_id: str
    input_contract: str
    output_contract: str
    provenance: str
    callback: ProviderCallback | BoundProviderCallback
    validate_input: PayloadValidator
    validate_output: PayloadValidator
    concurrent_safe: bool = False
    binding: ResourceBinding | None = None


@dataclass(frozen=True)
class ProviderRequest:
    """Validated native request metadata and opaque bytes; no inferred capability."""

    feature_id: str
    capability_id: str
    operation_id: str
    input_contract: str
    payload: bytes
    specs_fingerprint: str
    correlation_id: str
    interface_version: str
    resource_id: str = ""
    expected_output_contract: str = ""


@dataclass(frozen=True)
class ProviderResponse:
    """Bytes returned after the native output validator has accepted them."""

    output_contract: str
    payload: bytes
    resource_id: str = ""
    provider_id: str = ""
    evaluation_status: str | None = None



@dataclass(frozen=True)
class BufferInfo:
    """Metadata observed while a Python exporter was held through Py_buffer.

    The metadata does not retain the exporter or reveal its native address.
    """

    dtype: str
    shape: tuple[int, ...]
    strides: tuple[int, ...]
    layout: str
    readonly: bool
    nbytes: int
    zero_copy: bool


def inspect_buffer(value: object) -> BufferInfo:
    """Inspect a CPU contiguous int32/float64 exporter with no data copy.

    A non-contiguous, non-native-endian, unsupported dtype or unsafe layout is
    rejected with a structured TllibError. Create an explicit copy yourself if
    the original representation is not compatible.
    """
    return BufferInfo(**_native.inspect_buffer(value))

class CancellationSource:
    """Explicit C++ stop source; safe to request cancellation from another thread."""

    __slots__ = ("_source",)

    def __init__(self) -> None:
        self._source = _native.new_cancellation_source()

    def request_stop(self) -> bool:
        return bool(_native.request_stop(self._source))

    def stop_requested(self) -> bool:
        """Observe the same cooperative stop token without changing it."""
        return bool(_native.cancellation_requested(self._source))


class ProviderRegistry:
    """Immutable native registry owning supplied callbacks until its last reference dies.

    A Python callback receives (feature_id, operation_id, payload, correlation_id,
    specs_fingerprint) and must return (output_contract, payload: bytes).
    Input/output validators receive bytes and return exactly bool.
    """

    __slots__ = ("_handle",)

    def __init__(self, registrations: Iterable[ProviderRegistration]) -> None:
        data = []
        for entry in registrations:
            if not isinstance(entry, ProviderRegistration):
                raise TypeError("registrations must contain ProviderRegistration objects")
            data.append(
                {
                    "capability_id": entry.capability_id,
                    "interface_version": entry.interface_version,
                    "provider_id": entry.provider_id,
                    "input_contract": entry.input_contract,
                    "output_contract": entry.output_contract,
                    "provenance": entry.provenance,
                    "callback": entry.callback,
                    "validate_input": entry.validate_input,
                    "validate_output": entry.validate_output,
                    "concurrent_safe": entry.concurrent_safe,
                }
            )
            binding = entry.binding
            if binding is not None:
                data[-1].update(
                    resource_owner=binding.owner._handle,
                    read_allowed=binding.read_allowed, write_allowed=binding.write_allowed,
                    access_mode=binding.mode, replayability=binding.replayability,
                    configuration=dict(binding.configuration),
                )
        self._handle = _native.create_provider_registry(data)

    def has_capability(self, capability_id: str, resource_id: str | None = None) -> bool:
        """Inspect registration only; this does not authorize or execute a capability."""
        if resource_id is not None:
            return self.inspect_resource(capability_id, resource_id) is not None
        return bool(_native.registry_has_capability(self._handle, capability_id))

    def inspect_resource(self, capability_id: str, resource_id: str) -> ResourceBindingInfo | None:
        data = _native.inspect_resource_binding(self._handle, capability_id, resource_id)
        return ResourceBindingInfo(**data) if data is not None else None

    def inspect_resource_buffer(self, capability_id: str, owner: ResourceOwner) -> BufferInfo:
        return BufferInfo(**_native.inspect_bound_buffer(self._handle, capability_id, owner._handle))

    def examine_master_opaque(
        self, contract_id: str, request: OpaqueExaminationRequest, *,
        mode: Literal["unresolved", "evaluated"] = "unresolved",
        selection: OpaqueEvaluationSelection | None = None,
        symbol: SuppliedReadOnlySymbol | None = None,
        cancellation: CancellationSource | None = None, timeout_ms: int | None = None,
    ) -> OpaqueExaminationResult:
        """Examine supplied references, never construct or qualify a Master."""
        if not isinstance(request, OpaqueExaminationRequest):
            raise TypeError("request must be OpaqueExaminationRequest")
        if cancellation is not None and not isinstance(cancellation, CancellationSource):
            raise TypeError("cancellation must be CancellationSource or None")
        result = _native.examine_master_opaque(
            self._handle,
            {"contract_id": contract_id, "feature_id": request.feature_id, "mode": mode,
             "scientific_object_refs": request.scientific_object_refs,
             "relation_refs": request.relation_refs, "unresolved_refs": request.unresolved_refs,
             "source_provenance": request.source_provenance, "opaque_inputs": request.opaque_inputs,
             "selection": selection, "symbol": symbol},
            {"source": cancellation._source if cancellation is not None else None,
             "timeout_ms": timeout_ms},
        )
        if result["provider_response"] is not None:
            result["provider_response"] = ProviderResponse(*result["provider_response"])
        return OpaqueExaminationResult(**result)

    def invoke(
        self,
        request: ProviderRequest,
        *,
        cancellation: CancellationSource | None = None,
        timeout_ms: int | None = None,
    ) -> ProviderResponse:
        """Invoke synchronously; no false preemption of blocking callbacks.

        A cancellation/deadline after a callback began yields OUTCOME_INDETERMINATE
        and requires reconciliation before retrying.
        """
        if not isinstance(request, ProviderRequest):
            raise TypeError("request must be ProviderRequest")
        if cancellation is not None and not isinstance(cancellation, CancellationSource):
            raise TypeError("cancellation must be CancellationSource or None")
        result = _native.invoke_provider(
            self._handle,
            {
                "feature_id": request.feature_id,
                "capability_id": request.capability_id,
                "operation_id": request.operation_id,
                "input_contract": request.input_contract,
                "payload": request.payload,
                "specs_fingerprint": request.specs_fingerprint,
                "correlation_id": request.correlation_id,
                "interface_version": request.interface_version,
                "resource_id": request.resource_id,
                "expected_output_contract": request.expected_output_contract,
            },
            {"source": cancellation._source if cancellation is not None else None,
             "timeout_ms": timeout_ms},
        )
        return ProviderResponse(*result)


def system_health(
    cohesion: float | None, diversity: float | None, resilience: float | None,
    adaptability: float | None, synergy: float | None,
    cohesion_weight: float | None, diversity_weight: float | None,
    resilience_weight: float | None, adaptability_weight: float | None,
    synergy_weight: float | None,
) -> float:
    """Evaluate EVALUATION-016 on ten supplied compatible float64 scalars.

    None denotes a missing operand and is rejected by the native contract.
    No component, coefficient, normalization or health classification is inferred.
    """
    return _native.system_health(
        cohesion, diversity, resilience, adaptability, synergy,
        cohesion_weight, diversity_weight, resilience_weight,
        adaptability_weight, synergy_weight,
    )


def cohort_metrics(
    a: object, b: object, *, left_representation: Mapping[str, object] | None = None,
    right_representation: Mapping[str, object] | None = None,
) -> tuple[float, float]:
    """Calculate on validated float64 buffers; optionally check explicit representations natively.

    Without signatures the caller remains responsible for compatibility.
    Supplying both signatures checks their declared space, basis, domain,
    unit, convention, shape and scalar representation before arithmetic.
    Neither path resolves the scientific source's coordinate-domain ambiguity.
    """
    return _native.cohort_metrics(
        a, b, _scientific_input(left_representation), _scientific_input(right_representation)
    )


def resistance_total(cultural: float | None, social: float | None,
                     political: float | None, economic: float | None, *,
                     representations: Sequence[Mapping[str, object]] | None = None) -> float:
    """Sum four supplied compatible components; validate explicit signatures if provided."""
    return _native.resistance_total(cultural, social, political, economic, representations)


def fidelity_artifact_reference(distances: Sequence[float | None],
                                projection_available: Sequence[bool]) -> float:
    """Minimum of already validated artifact distances, with explicit projection availability."""
    return _native.local_fidelity("artifact_reference", distances, projection_available)


def fidelity_elder_average(distances: Sequence[float | None]) -> float:
    """Mean of supplied elder distances; never select elders or construct norms."""
    return _native.local_fidelity("elder_average", distances)


def fidelity_artifact_count_guard(count: int) -> bool:
    return _native.local_fidelity("artifact_count_guard", count)


def fidelity_elder_count_guard(count: int) -> bool:
    return _native.local_fidelity("elder_count_guard", count)


def continuity_denominator_guard(norm: float) -> bool:
    return _native.local_fidelity("continuity_denominator_guard", norm)


def assess_fairness_017(value: float) -> bool:
    """Execute the corresponding native local scientific operation."""
    return _native.assess_fairness_017(value)


def evaluate_robustness_034(value: float) -> bool:
    """Execute the corresponding native local scientific operation."""
    return _native.evaluate_robustness_034(value)


def reproduction_rate(new_transmitters: int, transmitters_at_t: int) -> float:
    """Execute the corresponding native local scientific operation."""
    return _native.reproduction_rate(new_transmitters, transmitters_at_t)


def reproduction_regime(rate: float) -> str:
    """Execute the corresponding native local scientific operation."""
    return _native.reproduction_regime(rate)


def critical_reproduction_threshold(sigma_R_squared: float | None, expected_R: float | None, f_rho_kappa: float | None) -> float:
    """Execute the corresponding native local scientific operation."""
    return _native.critical_reproduction_threshold(sigma_R_squared, expected_R, f_rho_kappa)


class ScientificReferenceRecord(TypedDict):
    source_path: str
    object_id: str | None
    section: str | None
    subsection: str | None
    source_commit: str | None
    line_range: Mapping[str, int] | None


class OpaqueScientificRecord(TypedDict):
    semantic_type_id: str
    payload: bytes
    source_reference: ScientificReferenceRecord
    encoding: str | None


class ExaminationScope(TypedDict):
    feature: str
    snapshot: str
    contract_version: str
    subject: ScientificReferenceRecord
    property: ScientificReferenceRecord
    rule: ScientificReferenceRecord
    domain: ScientificReferenceRecord
    occurrence: str
    revision: str | None


class ExaminationRequest(TypedDict):
    scope: ExaminationScope
    execution_status: str
    mode: Literal['inspect', 'evaluate']
    property: OpaqueScientificRecord


class ExaminationEvidence(TypedDict):
    scope: ExaminationScope
    kind: str
    method: ScientificReferenceRecord
    content: OpaqueScientificRecord | None
    reported_predicate: bool | None
    observations: Sequence[ScientificReferenceRecord]
    limits: Sequence[OpaqueScientificRecord]


class ScientificValueIdentity(TypedDict):
    quantity: ScientificReferenceRecord
    occurrence: str
    context: ScientificReferenceRecord
    unit: str | None


class ScientificValueRecord(TypedDict):
    identity: ScientificValueIdentity
    purpose: str
    value: OpaqueScientificRecord | None
    method: ScientificReferenceRecord | None
    observations: Sequence[ScientificReferenceRecord]
    limits: Sequence[OpaqueScientificRecord]


class ScientificDependencyBoundary(TypedDict):
    confirmed: Sequence[int]
    unresolved: Sequence[int]
    nonproven: Sequence[int]
    runtime: Sequence[int]
    downstream: Sequence[int]
    companions: Sequence[int]
    unpublished: Sequence[int]


@dataclass(frozen=True)
class ScientificDescriptor:
    """Read-only transport of a structural result; never a scientific verdict."""
    feature_id: str
    fields: Mapping[str, object]


@dataclass(frozen=True)
class ExaminationOutcome:
    scope: Mapping[str, object]
    property: Mapping[str, object]
    conclusion: Literal['not_examined', 'not_established', 'satisfied', 'refuted']
    evidence: Mapping[str, object] | None


def _scientific_input(value: object) -> object:
    # Structural copying only. No parsing of scientific content or numeric fallback.
    if isinstance(value, Mapping):
        return {key: _scientific_input(item) for key, item in value.items()}
    if isinstance(value, (list, tuple)):
        return tuple(_scientific_input(item) for item in value)
    return value


def _scientific_output(value: object) -> object:
    if isinstance(value, dict):
        return MappingProxyType({key: _scientific_output(item) for key, item in value.items()})
    if isinstance(value, (list, tuple)):
        return tuple(_scientific_output(item) for item in value)
    return value


def construct_scientific_descriptor(feature: str | FeatureId, request: Mapping[str, object]) -> ScientificDescriptor:
    """Construct a contract-specific structural result through its native consumer."""
    identity = str(feature)
    result = _native.construct_scientific_descriptor(identity, _scientific_input(request))
    return ScientificDescriptor(identity, _scientific_output(result))


def validate_systemic_coherence_matrix_structure(
    declared_order: int, matrix: Sequence[Sequence[float]]
) -> ScientificDescriptor:
    """Validate explicit float64 rows against VALUES-018 without a coherence category."""
    return construct_scientific_descriptor(
        "TLC-FC-09-VALUES-018",
        {"declared_order": declared_order, "matrix": matrix, "execute": False},
    )


def inspect_scientific_boundary(feature: str | FeatureId, *, proposal: ScientificDependencyBoundary | Mapping[str, object] | None = None, actions: Sequence[str] = (), execute: bool = False) -> ScientificDescriptor:
    """Inspect a source boundary or check an explicit proposal; execution is refused."""
    identity = str(feature)
    result = _native.inspect_scientific_boundary(identity, _scientific_input(proposal), tuple(actions), execute)
    return ScientificDescriptor(identity, _scientific_output(result))


def examine_scientific_property(
    request: ExaminationRequest | Mapping[str, object],
    *,
    evidence: ExaminationEvidence | Mapping[str, object] | None = None,
    evaluator_scope: ExaminationScope | Mapping[str, object] | None = None,
    method: ScientificReferenceRecord | Mapping[str, object] | None = None,
    evaluator: Callable[[], bool] | Callable[[Mapping[str, object]], bool] | None = None,
    expected_operation: Mapping[str, object] | None = None,
    actual_operation: Mapping[str, object] | None = None,
    resolver: Callable[[ScientificReferenceRecord], OpaqueScientificRecord | None] | None = None,
) -> ExaminationOutcome:
    """Examine a local property through the native engine.

    Without a resolver the evaluator takes no arguments. With a resolver it
    receives the five resolved opaque records, after exact native reference and
    operation checks. Returning None from a resolver means unavailable.
    No discovery, historical substitution, or implicit scientific verification.
    """
    result = _native.examine_scientific_property(
        _scientific_input(request),
        _scientific_input(evidence),
        _scientific_input(evaluator_scope),
        _scientific_input(method),
        evaluator,
        _scientific_input(expected_operation),
        _scientific_input(actual_operation),
        resolver,
    )
    return ExaminationOutcome(**_scientific_output(result))


def check_scientific_value(value: ScientificValueRecord | Mapping[str, object], expected: ScientificValueIdentity | Mapping[str, object], purpose: str) -> Mapping[str, object]:
    """Preserve a compatible supplied value, including an absent value."""
    return _scientific_output(_native.check_scientific_value(_scientific_input(value), _scientific_input(expected), purpose))


__all__ = [
    "cohort_metrics",
    "resistance_total",
    "fidelity_artifact_reference",
    "fidelity_elder_average",
    "fidelity_artifact_count_guard",
    "fidelity_elder_count_guard",
    "continuity_denominator_guard",
    "system_health",
    "ScientificReferenceRecord",
    "OpaqueScientificRecord",
    "ExaminationScope",
    "ExaminationRequest",
    "ExaminationEvidence",
    "ScientificValueIdentity",
    "ScientificValueRecord",
    "ScientificDependencyBoundary",
    "ScientificDescriptor",
    "ExaminationOutcome",
    "construct_scientific_descriptor",
    "validate_systemic_coherence_matrix_structure",
    "inspect_scientific_boundary",
    "examine_scientific_property",
    "check_scientific_value",
    "assess_fairness_017",
    "evaluate_robustness_034",
    "reproduction_rate",
    "reproduction_regime",
    "critical_reproduction_threshold",
    "BufferInfo",
    "NativeBuildInfo",
    "native_build_info",
    "FeatureId",
    "DomainId",
    "ExecutionStatus",
    "parse_execution_status",
    "ValidationError",
    "FeatureUnavailableError",
    "ProviderRequiredError",
    "ProviderExecutionError",
    "IncompatibleSpecsError",
    "CancelledError",
    "IndeterminateOutcomeError",
    "inspect_buffer",
    "CancellationSource",
    "PayloadValidator",
    "ProviderCallback",
    "BoundProviderCallback",
    "BoundProviderContext",
    "ResourceOwner",
    "ResourceBinding",
    "ResourceBindingInfo",
    "ScientificReferenceInput",
    "UnresolvedReferenceInput",
    "OpaqueValueInput",
    "OpaqueEvaluationSelection",
    "SuppliedReadOnlySymbol",
    "OpaqueExaminationRequest",
    "OpaqueExaminationResult",
    "ProviderRegistration",
    "ProviderRegistry",
    "ProviderRequest",
    "ProviderResponse",
    "TllibError",
    "__version__",
    "VERSION",
    "get_version",
    "show_config",
]
