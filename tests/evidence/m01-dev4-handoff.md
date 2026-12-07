# M01 DEV 4 — handoff

Scope: #344, #148, #361, #295, #359. Implementation head: 6a1400f20694fc17e89b96e10fb8f044219842ce.
Adopted tllib-specs snapshot: 8d45656a9384c437bc972e0414735e2b689617c2.
No scientific source, catalogue decision, other development branch or integration branch changed by DEV 4.

## Implemented consumers

- PC29: examination.hpp, contextual_examination.hpp, qualified_examination.hpp; inspection, scoped evidence, strict comparison, explicit local evaluator, declared signature/effect checks, value provenance. No automatic scientific decision.
- FAIRNESS-017 and ROBUSTNESS-034: distinct fixed strict predicates, with native error provenance.
- GP022–024: native reproduction rate, regime and critical threshold on supplied compatible quantities; technical representability errors, explicit missing/zero errors; no invented estimator, population or provider.
- #295: 23 structural consumers in huit_dimensions/structural.hpp, invariants/structural.hpp and scientific_boundaries/boundaries.hpp.
- #359: nine structural theorem consumers in theorems/structural.hpp; no proof engine.
- Python: the five scalar functions, construct_scientific_descriptor, inspect_scientific_boundary, examine_scientific_property, check_scientific_value and typed records/stubs; immutable transport and native implementation. For explicit callbacks, supply expected_operation and actual_operation to check PC11 signatures; without them the consumer is responsible for qualification before invocation.

## Independent test evidence (2026-12-07)

A reduced native harness built the DEV 4 sources and verified dependency header blobs. CTest: 57 passed, 0 failed. The isolated CPython native adapter ran the five methods in test_scientific_records.py, all passed, including the 32 structural cards and PC29. This is not a run of the complete installed package or a global conformity verdict.

Native CTest associations:
- #344: PC29-mode_*, PC29-strict_order, PC29-unordered, PC29-integral_exact, PC29-context-*, DEV4-PC29-qualified.
- #148: DEV4-FAIR-017-A01/A02; DEV4-ROB034-A01/A02/A03-interface; DEV4-unordered. A03-interface checks the fixed signature, not a separate universal calibration engine.
- #361: DEV4-GP022-A01, DEV4-GP023-A01, DEV4-GP024-A01, DEV4-GP024-refusals; the propagation dependency boundary is separately exercised by DEV4-boundary-29-GENERATIONAL-PROPAGATION-028.
- #295: DEV4-structural-huit002/huit005, DEV4-structural-001/002/003/004/005/007/008/010 (invariants); DEV4-boundary-<domain-and-feature suffix> for each of the 13 boundary cards.
- #359: DEV4-theorem-001 through DEV4-theorem-009.

The parity manifest and test_scientific_records.py associate the native/Python surfaces with their tests. Grouped feature tests are not individual acceptance certification; the complete exact acceptance-by-acceptance evidence and full package parity have not been qualified. Registry support dispositions remain unchanged.

## Integration inputs

Reuse the actual shared implementation from DEV 1 and DEV 2, not copies or replacement implementations:
- DEV 1: d71440423ca83b79bde9b3c40b3581ed2292eb01; core/representation.hpp blob 960c1c71cb78d33c2c18c29793db0d3eb7fce954, core/operation_contract.hpp blob ec7b5677e4fc4778de0bbbd1060c66178f2c40d4; runtime/execution_context.hpp blob 002746e8460d07c37dfbb9072ccebc43b287cd27.
- DEV 2: fab669dcbb6bb4e52a057353eb034b1dda80a702; src/detail/numeric/scalar.hpp blob fe2a120122154da879b6299aea56b870b94f6ac8.
- CMake registers DEV 4 reproduction.cpp and the scoped tests. The branch intentionally references these common headers; standalone full build before integration requires those dependencies. No duplicate private arithmetic or signature implementation is committed.
- PC29 transports opaque represented properties and checks local signatures; no implicit equivalence between a PC10 expression and a callable is established. The consumer binds the property, operation and prerequisites.

The orchestrator owns integration and final reception. DEV 4 does not merge or mark the issues qualified on the basis of the reduced harness.
