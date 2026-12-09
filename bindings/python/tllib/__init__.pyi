from typing import Callable, Iterable, TypeAlias, TypedDict, NotRequired, Literal, Mapping, Sequence
from dataclasses import dataclass, field
from enum import Enum

__version__: str
VERSION: tuple[int, int, int]
def get_version() -> str: ...
def show_config() -> None: ...

@dataclass(frozen=True)
class NativeBuildInfo:
    version: str
    specs_commit: str
    catalog_sha256: str
    catalog_feature_count: int

def native_build_info() -> NativeBuildInfo: ...
class TllibError(Exception):
    code: str
    category: str
    feature_id: str | None
    specs_provenance: str | None
    context: dict[str, str]

class ValidationError(TllibError): ...
class FeatureUnavailableError(TllibError): ...
class ProviderRequiredError(TllibError): ...
class ProviderExecutionError(TllibError): ...
class IncompatibleSpecsError(TllibError): ...
class CancelledError(TllibError): ...
class IndeterminateOutcomeError(TllibError): ...

@dataclass(frozen=True)
class FeatureId:
    value: str
    def __str__(self) -> str: ...

@dataclass(frozen=True)
class DomainId:
    value: str
    def __str__(self) -> str: ...

class ExecutionStatus(str, Enum):
    STRUCTURAL_ONLY = "structural_only"
    EXECUTABLE = "executable"
    CONDITIONALLY_EXECUTABLE = "conditionally_executable"
    UNSUPPORTED = "unsupported"

def parse_execution_status(value: str) -> ExecutionStatus: ...
ProviderCallback: TypeAlias = Callable[[str, str, bytes, str, str], tuple[str, bytes]]
PayloadValidator: TypeAlias = Callable[[bytes], bool]

class ResourceOwner:
    def __init__(self, resource_id: str, owner: object, *, concurrent_reads: bool = ...) -> None: ...
    @property
    def resource_id(self) -> str: ...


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
    capability_id: str
    interface_version: str
    provider_id: str
    input_contract: str
    output_contract: str
    provenance: str
    callback: ProviderCallback | BoundProviderCallback
    validate_input: PayloadValidator
    validate_output: PayloadValidator
    concurrent_safe: bool = ...
    binding: ResourceBinding | None = ...

@dataclass(frozen=True)
class ProviderRequest:
    feature_id: str
    capability_id: str
    operation_id: str
    input_contract: str
    payload: bytes
    specs_fingerprint: str
    correlation_id: str
    interface_version: str
    resource_id: str = ...
    expected_output_contract: str = ...

@dataclass(frozen=True)
class ProviderResponse:
    output_contract: str
    payload: bytes
    resource_id: str = ...
    provider_id: str = ...
    evaluation_status: str | None = ...

@dataclass(frozen=True)
class BufferInfo:
    dtype: str
    shape: tuple[int, ...]
    strides: tuple[int, ...]
    layout: str
    readonly: bool
    nbytes: int
    zero_copy: bool

def inspect_buffer(value: object) -> BufferInfo: ...

class CancellationSource:
    def __init__(self) -> None: ...
    def request_stop(self) -> bool: ...
    def stop_requested(self) -> bool: ...

class ProviderRegistry:
    def __init__(self, registrations: Iterable[ProviderRegistration]) -> None: ...
    def has_capability(self, capability_id: str, resource_id: str | None = ...) -> bool: ...
    def inspect_resource(self, capability_id: str, resource_id: str) -> ResourceBindingInfo | None: ...
    def inspect_resource_buffer(self, capability_id: str, owner: ResourceOwner) -> BufferInfo: ...
    def examine_master_opaque(
        self, contract_id: str, request: OpaqueExaminationRequest, *,
        mode: Literal["unresolved", "evaluated"] = ...,
        selection: OpaqueEvaluationSelection | None = ...,
        symbol: SuppliedReadOnlySymbol | None = ...,
        cancellation: CancellationSource | None = ..., timeout_ms: int | None = ...,
    ) -> OpaqueExaminationResult: ...
    def invoke(
        self, request: ProviderRequest, *, cancellation: CancellationSource | None = ...,
        timeout_ms: int | None = ...
    ) -> ProviderResponse: ...

def system_health(
    cohesion: float | None, diversity: float | None, resilience: float | None,
    adaptability: float | None, synergy: float | None,
    cohesion_weight: float | None, diversity_weight: float | None,
    resilience_weight: float | None, adaptability_weight: float | None,
    synergy_weight: float | None,
) -> float: ...

def cohort_metrics(
    a: object, b: object, *, left_representation: Mapping[str, object] | None = ...,
    right_representation: Mapping[str, object] | None = ...,
) -> tuple[float, float]: ...
def resistance_total(cultural: float | None, social: float | None,
                     political: float | None, economic: float | None, *,
                     representations: Sequence[Mapping[str, object]] | None = ...) -> float: ...
def fidelity_artifact_reference(distances: Sequence[float | None], projection_available: Sequence[bool]) -> float: ...
def fidelity_elder_average(distances: Sequence[float | None]) -> float: ...
def fidelity_artifact_count_guard(count: int) -> bool: ...
def fidelity_elder_count_guard(count: int) -> bool: ...
def continuity_denominator_guard(norm: float) -> bool: ...

def assess_fairness_017(value: float) -> bool: ...
def evaluate_robustness_034(value: float) -> bool: ...
def reproduction_rate(new_transmitters: int, transmitters_at_t: int) -> float: ...
def reproduction_regime(rate: float) -> str: ...
def critical_reproduction_threshold(sigma_R_squared: float | None, expected_R: float | None, f_rho_kappa: float | None) -> float: ...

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
    feature_id: str
    fields: Mapping[str, object]


@dataclass(frozen=True)
class ExaminationOutcome:
    scope: Mapping[str, object]
    property: Mapping[str, object]
    conclusion: Literal['not_examined', 'not_established', 'satisfied', 'refuted']
    evidence: Mapping[str, object] | None


def construct_scientific_descriptor(feature: str | FeatureId, request: Mapping[str, object]) -> ScientificDescriptor: ...
def validate_systemic_coherence_matrix_structure(declared_order: int, matrix: Sequence[Sequence[float]]) -> ScientificDescriptor: ...
def inspect_scientific_boundary(feature: str | FeatureId, *, proposal: ScientificDependencyBoundary | Mapping[str, object] | None = ..., actions: Sequence[str] = ..., execute: bool = ...) -> ScientificDescriptor: ...
def examine_scientific_property(
    request: ExaminationRequest | Mapping[str, object],
    *,
    evidence: ExaminationEvidence | Mapping[str, object] | None = ...,
    evaluator_scope: ExaminationScope | Mapping[str, object] | None = ...,
    method: ScientificReferenceRecord | Mapping[str, object] | None = ...,
    evaluator: Callable[[], bool] | Callable[[Mapping[str, object]], bool] | None = ...,
    expected_operation: Mapping[str, object] | None = ...,
    actual_operation: Mapping[str, object] | None = ...,
    resolver: Callable[[ScientificReferenceRecord], OpaqueScientificRecord | None] | None = ...,
) -> ExaminationOutcome: ...
def check_scientific_value(value: ScientificValueRecord | Mapping[str, object], expected: ScientificValueIdentity | Mapping[str, object], purpose: str) -> Mapping[str, object]: ...
