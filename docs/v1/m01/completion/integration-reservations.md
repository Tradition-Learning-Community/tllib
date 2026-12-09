# M01 integration reservations

## VALUES-018 active authority and historical artifacts

Snapshot: `8d45656a9384c437bc972e0414735e2b689617c2`.

The active registry IR and selector agree with the handoff traceability fingerprints. The finalized handoff explicitly requires active-contract precedence where the generic optimized IR, algorithm and oracle wording diverges. The matrix validator follows that active contract. No category is evaluated.

The two historical comparison artifacts' Git blob IDs differ from those recorded in `handoff/features/TLC-FC-09-VALUES-018/traceability.json`:

| Historical path (under ir/TLC-FC-09-VALUES-018/) | Handoff fingerprint | Actual blob at locked commit |
| --- | --- | --- |
| ir-functional.candidate.json | c49a99aad8f82c351bb4c48aad1663a7de75b4fd | 0c3dd7852d24b34fe3e1e4dcccaa915a4af312e6 |
| ir-semantic.candidate.json | c0d5647172a734ebf1c27f51df5405e06c8d8450 | 337cf1decc9b93e17c4c62088b424ab6635f189d |

GitHub returned the actual locked blob IDs independently. The integration test verifies these exact historical blobs solely as comparison material; they are never treated as active authority. The handoff fingerprint discrepancy remains for the specifications maintainer to examine. No source or scientific specification was changed.

## Cascade domain versus feature dependency scope

The locked domain-17 module specification preserves unresolved domain 04. CAS-039 has the same feature-local unresolved dependency; CAS-040 through CAS-044 and CAS-064 have empty feature-local unresolved dependency declarations. CAS-064's global invariant still preserves the domain-17 unresolved dependency. The boundary descriptor now exposes these two levels separately rather than promoting or discarding either. This is a structural distinction, not a new scientific dependency.
