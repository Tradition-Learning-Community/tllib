from typing import Callable, Iterable, TypeAlias
from dataclasses import dataclass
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

@dataclass(frozen=True)
class ProviderRegistration:
    capability_id: str
    interface_version: str
    provider_id: str
    input_contract: str
    output_contract: str
    provenance: str
    callback: ProviderCallback
    validate_input: PayloadValidator
    validate_output: PayloadValidator
    concurrent_safe: bool = ...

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

@dataclass(frozen=True)
class ProviderResponse:
    output_contract: str
    payload: bytes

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
    def has_capability(self, capability_id: str) -> bool: ...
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

def cohort_metrics(a: object, b: object) -> tuple[float, float]: ...
def resistance_total(cultural: float | None, social: float | None,
                     political: float | None, economic: float | None) -> float: ...
