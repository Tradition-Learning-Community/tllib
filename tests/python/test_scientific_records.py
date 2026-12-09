"""Native structural and examination consumers, using independent contract fixtures."""

import copy
import unittest
import tllib

SNAPSHOT = "8d45656a9384c437bc972e0414735e2b689617c2"
SOURCE = "68a4d4c728bab655631543b3e1788d4f0da31e8e"
BINARY = b"\x00\xffopaque\x00"


def ref(object_id, path="fixtures/pc29", first=None, last=None, commit=None):
    return dict(
        source_path=path,
        object_id=object_id,
        section=None,
        subsection=None,
        source_commit=commit,
        line_range=None if first is None else dict(start=first, end=last),
    )


def opaque(reference, payload=BINARY):
    return dict(
        semantic_type_id="opaque", payload=payload, source_reference=reference, encoding=None
    )


def theorem(n, first, last=None, payload=BINARY):
    return opaque(
        ref(
            f"TLC-SO-THEOREMS-{n:03}",
            "maths/06-theorems/theorems.md",
            first,
            first if last is None else last,
            SOURCE,
        ),
        payload,
    )


def hd(n, first, last):
    return opaque(
        ref(
            f"TLC-SO-HUIT-DIMENSIONS-DE-TL-{n:03}",
            "maths/03-huit-dimensions-de-tl/huit-dimensions-de-tl.md",
            first,
            last,
            SOURCE,
        )
    )


def feature(domain, n):
    return f"TLC-FC-{domain}-{n:03}"


def thid(n):
    return f"TLC-SO-THEOREMS-{n:03}"


def ur(n):
    return f"TLC-UT-THEOREMS-{n:03}"


def trace_for(n, values):
    return dict(
        provenance=dict(
            categories=(tuple(x["source_reference"] for x in values), (), (), (), (), (), (), ())
        ),
        unresolved=tuple(
            f"TLC-UNRES-HUIT-{n:03}-{s}"
            for s in (
                "TYPE",
                "SIGNATURE",
                "UNITS",
                "ORDER",
                "AGGREGATION",
                "NUMERICS",
                "ORACLE",
                "BOUNDARY",
            )
            + (("IDENTITY",) if n == 2 else ())
        ),
        assumptions=(f"TLC-EA-HUIT-{n:03}-001",),
    )


# Independent source registry fixtures: object ID -> (object type, inclusive line range).
INVARIANT_OBJECTS = (
    ("Concept", 1, 5),
    ("Invariant", 7, 9),
    ("Invariant", 11, 22),
    ("Invariant", 24, 36),
    ("Invariant", 38, 49),
    ("Invariant", 51, 53),
    ("Invariant", 59, 61),
    ("Invariant", 63, 74),
    ("Invariant", 76, 87),
    ("Axiom", 89, 100),
    ("Invariant", 102, 106),
    ("Invariant", 110, 112),
    ("Lemma", 114, 126),
    ("Invariant", 128, 136),
    ("Invariant", 138, 146),
    ("Invariant", 148, 153),
    ("Definition", 13, 13),
    ("Invariant", 14, 14),
    ("Invariant", 15, 17),
    ("Invariant", 19, 21),
    ("State", 22, 22),
    ("Definition", 26, 26),
    ("Invariant", 27, 27),
    ("Invariant", 28, 30),
    ("Invariant", 32, 34),
    ("State", 36, 36),
    ("Definition", 40, 40),
    ("Invariant", 41, 41),
    ("Invariant", 42, 44),
    ("Invariant", 46, 48),
    ("Invariant", 49, 49),
    ("Axiom", 55, 55),
    ("Axiom", 56, 56),
    ("Invariant", 57, 57),
    ("Definition", 65, 65),
    ("Invariant", 66, 66),
    ("Invariant", 67, 69),
    ("Invariant", 71, 73),
    ("State", 74, 74),
    ("Definition", 78, 78),
    ("Concept", 79, 79),
    ("Invariant", 80, 82),
    ("Invariant", 84, 86),
    ("Invariant", 87, 87),
    ("Definition", 91, 91),
    ("Axiom", 92, 92),
    ("Invariant", 93, 95),
    ("Invariant", 97, 99),
    ("Invariant", 100, 100),
    ("Concept", 104, 104),
    ("Concept", 105, 105),
    ("Concept", 106, 106),
    ("Definition", 116, 116),
    ("Concept", 117, 117),
    ("Invariant", 118, 120),
    ("Invariant", 122, 124),
    ("Lemma", 126, 126),
    ("Definition", 130, 130),
    ("Concept", 131, 131),
    ("Invariant", 132, 134),
    ("Concept", 136, 136),
    ("Definition", 140, 140),
    ("Concept", 141, 141),
    ("Invariant", 142, 144),
    ("Concept", 146, 146),
    ("Concept", 150, 150),
    ("Concept", 151, 151),
    ("Relation", 152, 152),
    ("Concept", 153, 153),
)
INVARIANT_CASES = {
    1: (
        (10, 32, 33, 46),
        "retained_with_reservations",
        "ConstraintSet",
        "DuplicateAxiomId",
        "UnknownAxiomId",
        "ScientificEvaluationProhibited",
    ),
    2: (
        (17, 22, 27, 35, 40, 45, 53, 58, 62),
        "rejected_as_feature",
        "DefinitionEvidenceIndex",
        "DuplicateDefinitionId",
        "InvalidCoveredIdentifier",
        "FeatureStatusPromotion",
    ),
    3: (
        (
            2,
            3,
            4,
            5,
            6,
            8,
            9,
            11,
            12,
            14,
            15,
            16,
            18,
            19,
            20,
            23,
            24,
            25,
            28,
            29,
            30,
            34,
            36,
            37,
            38,
            42,
            43,
            47,
            48,
            55,
            56,
            60,
            64,
        ),
        "deferred_for_scientific_decision",
        "InvariantDeclarationCatalog",
        "DuplicateIdentifier",
        "UnknownDeclarationId",
        "ScientificEvaluationProhibited",
    ),
    4: (
        (7,),
        "deferred_for_scientific_decision",
        "ScopedInvariantDeclaration",
        "DuplicateIdentifier",
        "WrongScopeObject",
        "StatusPromotionProhibited",
    ),
    5: (
        (31, 44, 49),
        "deferred_for_scientific_decision",
        "AnnotatedInvariantEvidence",
        "DuplicateIdentifier",
        "UnknownAnnotationId",
        "StatusPromotionProhibited",
    ),
    7: (
        (68,),
        "retained_with_reservations",
        "DisintegrationRelationRecord",
        "DuplicateIdentifier",
        "EndpointMismatch",
        "ScientificEvaluationProhibited",
    ),
    8: (
        (1, 41, 50, 51, 52, 54, 59, 61, 63, 66, 67, 69),
        "deferred_for_targeted_extraction",
        "InvariantStateVocabulary",
        "DuplicateIdentifier",
        "UnknownStateTermId",
        "ScientificEvaluationProhibited",
    ),
    10: (
        (21, 26, 39),
        "rejected_as_feature",
        "RejectedStateAnnotationIndex",
        "DuplicateStateFragmentId",
        "InvalidCoveredIdentifier",
        "OperationalStatePromotion",
    ),
}
MAPPING = {
    obj: f"TLC-UT-INVARIANTS-{i:03}"
    for obj, i in (
        (41, 1),
        (50, 2),
        (51, 3),
        (52, 4),
        (54, 5),
        (59, 6),
        (61, 7),
        (63, 8),
        (66, 10),
        (67, 11),
        (69, 12),
    )
}


def invariant_ref(n):
    _, first, last = INVARIANT_OBJECTS[n - 1]
    result = ref(
        f"TLC-SO-INVARIANTS-{n:03}", "maths/04-invariants/invariants.md", first, last, SOURCE
    )
    if n == 1:
        result["section"] = "Invariants de la maîtrise, du disciple et de la communauté"
    elif 2 <= n <= 6 or 17 <= n <= 34:
        result["section"] = "Invariants du Maître"
    elif 7 <= n <= 11 or 35 <= n <= 52:
        result["section"] = "Invariants du Disciple"
    else:
        result["section"] = "Invariants de la Communauté"
    return result


def invariant_input(n):
    ids, status, *_ = INVARIANT_CASES[n]
    records = [
        dict(
            object_id=invariant_ref(i)["object_id"],
            object_type=INVARIANT_OBJECTS[i - 1][0],
            statement=opaque(invariant_ref(i)),
            truth_conditions=opaque(invariant_ref(i), b"unknown"),
            unresolved_ids=[MAPPING[i]] if n == 8 and i in MAPPING else [],
        )
        for i in ids
    ]
    relation_objects = range(2, 70) if n == 8 else (i for i in ids if i > 1)
    relations = [
        dict(
            relation_id=f"TLC-SR-INVARIANTS-{i - 1:03}",
            source_id=invariant_ref(i)["object_id"],
            target_id=invariant_ref(1)["object_id"],
            relation_type="refers_to",
            reference=invariant_ref(i),
        )
        for i in relation_objects
    ]
    return dict(
        records=records,
        relations=relations,
        root=invariant_ref(1),
        root_evidence=dict(
            statement=opaque(invariant_ref(1)),
            truth_conditions=opaque(invariant_ref(1), b"unknown root truth"),
            catalogue_status="unresolved root status",
        )
        if n == 5
        else None,
        catalogue_status=status,
        assumption_id=f"TLC-EA-INVARIANTS-{n:03}-001",
        request_scientific_evaluation=False,
        request_promotion=False,
    )


class ScientificRecordsTests(unittest.TestCase):
    def reject(self, code, action):
        with self.assertRaises(tllib.TllibError) as error:
            action()
        self.assertEqual(error.exception.code, code)

    def construct(self, domain, n, request):
        return tllib.construct_scientific_descriptor(feature(domain, n), request).fields

    def test_cohort_profile(self):
        fid = "TLC-FC-16-COHORT-001"
        paths = (
            "maths/16-cohort/cohort.md",
            f"registry/math-contracts/{fid}/contract.yaml",
            f"registry/ir/{fid}/ir.yaml",
            f"registry/optimized-ir/cohort/{fid}/ir.yaml",
            f"registry/algorithms/cohort/{fid}/algorithm.yaml",
            f"registry/test-plans/{fid}/test-plan.yaml",
            f"registry/oracles/cohort/{fid}/oracle.yaml",
            "registry/domain-finalization/cohort/feature-status.yaml",
        )
        source = ref(None, paths[0], commit=SNAPSHOT)
        coordinates = [opaque(source, bytes([i, 0, 255])) for i in range(12)]
        domain = opaque(source, b"[0,1] or continuous interval")
        reservations = [
            dict(
                unresolved_id=key,
                classification="source-reservation",
                source_reference=source,
                blocking_scope="scientific-resolution",
                status="preserved_unresolved",
            )
            for key in ("TLC-UR-COHORT-001", "TLC-UR-COHORT-006")
        ]
        request = dict(
            feature_id=fid,
            coordinates=coordinates,
            coordinate_domain_descriptor=domain,
            provenance=dict(categories=[[ref(None, path, commit=SNAPSHOT)] for path in paths]),
            reservations=reservations,
            canonicalization_requested=False,
        )
        result = tllib.construct_scientific_descriptor(fid, request)
        self.assertEqual(result.feature_id, fid)
        self.assertEqual(result.fields["coordinates"], tuple(coordinates))
        self.assertEqual(result.fields["coordinate_domain_descriptor"], domain)
        self.assertEqual(result.fields["reservations"], tuple(reservations))
        self.assertEqual(result.fields["descriptor"]["execution_status"], "structural_only")
        self.assertIsInstance(result.fields["canonical"], bytes)
        with self.assertRaises(TypeError):
            result.fields["coordinates"][0]["payload"] = b"changed"
        self.reject(
            "InvalidTraitCoordinateCount",
            lambda: tllib.construct_scientific_descriptor(
                fid, dict(request, coordinates=coordinates * 7)
            ),
        )
        self.reject(
            "CoordinateDomainCanonicalizationProhibited",
            lambda: tllib.construct_scientific_descriptor(
                fid, dict(request, canonicalization_requested=True)
            ),
        )

    def test_invariant_consumers(self):
        for n, (ids, status, result_type, duplicate, unknown, promotion) in INVARIANT_CASES.items():
            with self.subTest(feature=n):
                request = invariant_input(n)

                def run(x):
                    return self.construct("04-INVARIANTS", n, x)

                output = run(request)
                self.assertEqual(output["result_type"], result_type)
                self.assertEqual(output["snapshot"], SNAPSHOT)
                self.assertEqual(output["preserved"]["catalogue_status"], status)
                self.assertEqual(output["scope"], "disciple" if n == 4 else None)
                self.assertTrue(output["ir_reservations"])
                if n == 5:
                    self.assertEqual(output["preserved"]["root_evidence"], request["root_evidence"])
                    bad = copy.deepcopy(request)
                    bad["root_evidence"] = None
                    self.reject("MissingSourceReference", lambda: run(bad))
                    bad = copy.deepcopy(request)
                    bad["records"].reverse()
                    self.reject("PreservationViolation", lambda: run(bad))
                    bad = copy.deepcopy(request)
                    bad["records"][0]["truth_conditions"]["payload"] = b"changed annotation"
                    self.assertEqual(
                        run(bad)["preserved"]["root_evidence"], request["root_evidence"]
                    )
                if n == 3:
                    bad = copy.deepcopy(request)
                    bad["records"].pop(0)
                    self.reject("DanglingEvidenceRelation", lambda: run(bad))
                    bad = copy.deepcopy(request)
                    bad["records"][0]["statement"]["source_reference"]["section"] = None
                    self.reject("MissingSourceReference", lambda: run(bad))
                    bad = copy.deepcopy(request)
                    bad["records"][0]["truth_conditions"]["source_reference"]["section"] = "other"
                    self.reject("MissingSourceReference", lambda: run(bad))
                self.assertEqual(
                    tuple(x["object_id"] for x in output["preserved"]["records"]),
                    tuple(invariant_ref(i)["object_id"] for i in ids),
                )
                self.assertEqual(output["preserved"]["records"][0]["statement"]["payload"], BINARY)
                self.assertEqual(output, run(request))
                with self.assertRaises(TypeError):
                    output["preserved"]["records"][0]["object_id"] = "mutated"
                bad = copy.deepcopy(request)
                bad["records"].append(bad["records"][0])
                self.reject(duplicate, lambda: run(bad))
                bad = copy.deepcopy(request)
                bad["records"][0]["object_id"] = "unknown"
                self.reject(unknown, lambda: run(bad))
                bad = copy.deepcopy(request)
                bad["request_promotion"] = True
                self.reject(promotion, lambda: run(bad))
                bad = copy.deepcopy(request)
                bad["records"][0]["statement"]["source_reference"]["line_range"] = None
                self.reject("MissingSourceReference", lambda: run(bad))
                bad = copy.deepcopy(request)
                bad["relations"][0]["target_id"] = "other"
                with self.assertRaises(tllib.TllibError):
                    run(bad)
                if n in (3, 4, 5):
                    bad = copy.deepcopy(request)
                    bad["root"] = None
                    self.reject(
                        "MissingRootReference" if n == 4 else "MissingSourceReference",
                        lambda: run(bad),
                    )
                if n == 8:
                    for change in ("missing", "extra", "misattached"):
                        bad = copy.deepcopy(request)
                        if change == "missing":
                            bad["records"][1]["unresolved_ids"] = []
                        elif change == "extra":
                            bad["records"][1]["unresolved_ids"].append("extra")
                        else:
                            (
                                bad["records"][1]["unresolved_ids"],
                                bad["records"][2]["unresolved_ids"],
                            ) = (
                                bad["records"][2]["unresolved_ids"],
                                bad["records"][1]["unresolved_ids"],
                            )
                        self.reject("UnresolvedMappingLoss", lambda: run(bad))
                request["records"][0]["statement"]["payload"] = b"changed"
                self.assertEqual(output["preserved"]["records"][0]["statement"]["payload"], BINARY)

    def test_dimension_consumers(self):
        value = hd(11, 77, 84)
        request = dict(
            declaration=value,
            phase_labels=("germination", "crystallisation", "stabilisation"),
            gamma=value,
            limit=value,
            trace=trace_for(2, (value,)),
            execute=False,
        )

        def run(x):
            return self.construct("03-HUIT-DIMENSIONS-DE-TL", 2, x)

        out = run(request)
        self.assertEqual(out["phase_labels"], request["phase_labels"])
        self.assertEqual(out["convergence_evaluation"], "unresolved")
        self.assertEqual(out["feature_boundary_identity"], "unresolved")
        self.assertEqual(out["gamma"]["payload"], BINARY)
        self.assertEqual(out, run(request))
        self.assertEqual(
            out, run(dict(request, phase_labels=tuple(reversed(request["phase_labels"]))))
        )
        self.assertEqual(out["result_type"], "MessageConvergenceConstraint")
        self.reject(
            "FAIL_HUIT_002_OPERATION", lambda: run(dict(request, phase_labels=("germination",)))
        )
        self.reject("FAIL_HUIT_002_SCIENTIFIC_INVENTION", lambda: run(dict(request, execute=True)))
        self.reject(
            "FAIL_HUIT_002_MISSING_TRACE",
            lambda: run(dict(request, trace=dict(request["trace"], unresolved=()))),
        )
        laws = [
            dict(role=role, kind=kind, expression=hd(obj, a, b))
            for role, kind, obj, a, b in (
                ("virtue_development_law", "OpaqueDifferentialLaw", 85, 138, 140),
                ("capacity_evolution_law", "OpaqueStochasticLaw", 94, 179, 181),
                ("practice_acquisition_law", "OpaqueDifferentialLaw", 108, 234, 236),
                ("lived_experience_evolution_law", "OpaqueDifferentialLaw", 115, 258, 260),
            )
        ]
        request = dict(
            laws=laws,
            trace=trace_for(5, [law["expression"] for law in laws]),
            execute=False,
            invented_semantics=False,
        )

        def run(x):
            return self.construct("03-HUIT-DIMENSIONS-DE-TL", 5, x)

        out = run(request)
        self.assertEqual(set(out["entries"]), {law["role"] for law in laws})
        self.assertEqual(out["scientific_evaluation"], "not_performed")
        self.assertEqual(out, run(dict(request, laws=list(reversed(laws)))))
        self.reject("FAIL_HUIT_005_OPERATION", lambda: run(dict(request, execute=True)))
        self.reject(
            "FAIL_HUIT_005_OPERATION", lambda: run(dict(request, laws=laws[:-1] + [laws[0]]))
        )
        self.reject(
            "FAIL_HUIT_005_SCIENTIFIC_INVENTION",
            lambda: run(dict(request, invented_semantics=True)),
        )
        self.reject(
            "FAIL_HUIT_005_MISSING_TRACE",
            lambda: run(dict(request, trace=dict(request["trace"], assumptions=()))),
        )

    def test_boundary_consumers(self):
        cases = [
            ("17-CASCADE-TRANSMISSION", n, (), (4,), count, code)
            for n, count, code in (
                (39, 9, "ScientificBoundaryPartial"),
                (40, 9, "ScientificBoundaryUnresolved"),
                (41, 10, "ScientificBoundaryPartial"),
                (42, 18, "ScientificBoundaryUnresolved"),
                (43, 11, "ProviderRequired"),
                (44, 14, "ScientificBoundaryUnresolved"),
                (64, 9, "SourceBoundaryExceeded"),
            )
        ]
        cases += [
            ("21-FAIRNESS", 18, (), (), 14, "FairnessScientificProviderRequired"),
            ("29-GENERATIONAL-PROPAGATION", 28, (4,), (), 0, "STRUCTURAL_ONLY"),
            ("30-EXPANSION", 29, (4, 24, 29), (), 0, "STRUCTURAL_ONLY"),
            (
                "31-INSTITUTIONALIZATION",
                37,
                (4, 29),
                (24,),
                2,
                "Domain31DependencyBoundaryViolation",
            ),
            ("32-DRIFT-AND-CORRECTION", 18, (4,), (), 3, "DriftScopeViolation"),
            ("35-FIDELITY-TO-INVARIANT-CORE", 18, (4,), (), 1, "FidelityScopeViolation"),
        ]
        for domain, n, confirmed, unresolved, count, code in cases:
            identity = feature(domain, n)
            with self.subTest(feature=identity):

                def run(**kwargs):
                    return tllib.inspect_scientific_boundary(identity, **kwargs).fields

                out = run()
                deps = out["dependencies"]
                envelope = out["envelope"]
                self.assertEqual(envelope["feature_id"], identity)
                self.assertEqual(envelope["execution_status"], "structural_only")
                self.assertEqual(deps["confirmed"], confirmed)
                self.assertEqual(deps["unresolved"], unresolved)
                local_unresolved = (
                    () if domain == "17-CASCADE-TRANSMISSION" and n != 39 else unresolved
                )
                self.assertEqual(out["feature_scientific_unresolved"], local_unresolved)
                self.assertEqual(deps["runtime"], ())
                self.assertEqual(len(envelope["references"]["unresolved_ids"]["members"]), count)
                self.assertEqual(len(envelope["references"]["shared_contracts"]["members"]), 8)
                self.assertEqual(run(proposal=deps), out)
                self.reject(code, lambda: run(execute=True))
                self.reject(code, lambda: run(proposal=dict(deps, runtime=(99,))))
                for action in out["forbidden"]:
                    expected = (
                        "FairnessAmbiguityUnresolved"
                        if domain == "21-FAIRNESS"
                        and action
                        in (
                            "repair_lagrangian_sign",
                            "choose_entropy_sign",
                            "regularize_zero_denominator",
                            "clamp_procedural_robustness",
                        )
                        else code
                    )
                    self.reject(expected, lambda: run(proposal=deps, actions=(action,)))
                if domain == "17-CASCADE-TRANSMISSION" and n != 64:
                    self.assertEqual(out["claims"][1]["semantic_type_id"], "source_claim")
                    self.assertEqual(len(out["claims"]), 2)
                if domain == "21-FAIRNESS":
                    self.assertEqual(deps["downstream"], (20,))
                    self.assertEqual(deps["unpublished"], (20, 32, 35))
                if domain == "32-DRIFT-AND-CORRECTION":
                    self.assertEqual(deps["companions"], (35,))
                if domain == "35-FIDELITY-TO-INVARIANT-CORE":
                    self.assertEqual(deps["companions"], (32,))

    def test_theorem_consumers(self):
        def c(n, x):
            return self.construct("06-THEOREMS", n, x)

        request = dict(
            axiom=opaque(ref("axiom")),
            experience=theorem(11, 141, 144),
            clauses=("bounded-energy", "controlled-variation", "stationary-law"),
        )
        out = c(1, request)
        self.assertEqual(out["axiom"]["payload"], BINARY)
        self.assertEqual(out["metadata"]["proof_status"], "partial")
        self.reject("MISSING_AXIOM_REFERENCE", lambda: c(1, dict(request, axiom=None)))
        self.reject(
            "INCOMPLETE_CONSERVATION_CLAUSES",
            lambda: c(1, dict(request, clauses=request["clauses"][:-1])),
        )
        for n, specs in (
            (
                2,
                (
                    (27, "trajectory", 109, 111),
                    (28, "identity-wave", 118, 120),
                    (30, "receptivity", 133, 135),
                ),
            ),
            (
                3,
                (
                    (16, "stability-bound", 24, 26),
                    (17, "emergence-probability", 35, 37),
                    (26, "trajectory-convergence", 102, 104),
                    (29, "wave-speed", 122, 124),
                ),
            ),
        ):
            rows = [
                dict(object_id=thid(i), role=role, expression=theorem(i, a, b))
                for i, role, a, b in specs
            ]
            out = c(n, dict(records=rows))
            self.assertEqual(len(out["records"]), len(specs))
            self.assertEqual(out["records"][0]["expression"]["payload"], BINARY)
            self.assertEqual(out, c(n, dict(records=rows)))
            self.reject(
                "MISSING_DYNAMICS_EQUATION" if n == 2 else "MISSING_EQUATION_ROLE",
                lambda: c(n, dict(records=rows[:-1])),
            )
            bad = copy.deepcopy(rows)
            bad[0]["role"] = bad[1]["role"]
            self.reject(
                "UNKNOWN_DYNAMICS_ROLE" if n == 2 else "DUPLICATE_EQUATION_ROLE",
                lambda: c(n, dict(records=bad)),
            )
        request = dict(operator_symbol=theorem(14, 20), condition=theorem(14, 20))
        self.assertEqual(c(4, request)["metadata"]["scientific_status"], "hypothesis_not_verified")
        self.reject("MISSING_OPERATOR_SYMBOL", lambda: c(4, dict(request, operator_symbol=None)))
        self.reject("MISSING_ERGODICITY_CONDITION", lambda: c(4, dict(request, condition=None)))
        self.reject(
            "SOURCE_REFERENCE_MISMATCH", lambda: c(4, dict(request, condition=theorem(15, 21)))
        )
        request = dict(
            transformation=dict(identity="T", value=theorem(5, 54, 55)),
            removals={"Message": dict(identity="R", value=theorem(6, 66, 67))},
        )
        out = c(5, request)
        self.assertEqual(out["metadata"]["scientific_status"], "blocked_local")
        self.assertEqual(
            out["transformation"]["value"]["payload"],
            out["removals"]["Message"]["value"]["payload"],
        )
        self.reject(
            "MISSING_TRANSFORMATION_CLAIM", lambda: c(5, dict(request, transformation=None))
        )
        self.reject(
            "MISSING_REMOVAL_CLAIM_SOURCE",
            lambda: c(
                5, dict(request, removals={"Message": dict(identity="R", value=theorem(15, 21))})
            ),
        )
        self.reject(
            "CLAIM_FAMILY_COLLISION",
            lambda: c(
                5, dict(request, removals={"Message": dict(identity="R", value=theorem(5, 54, 55))})
            ),
        )
        self.reject(
            "CLAIM_FAMILY_COLLISION",
            lambda: c(
                5, dict(request, removals={"Message": dict(identity="T", value=theorem(6, 66, 67))})
            ),
        )
        declarations = [
            dict(
                object_id=thid(obj),
                result_id=f"RESULT-THEOREMS-{idx:03}",
                statement=theorem(obj, a, b),
                proof_status="absent" if proof is None else "partial",
                proof_reference=None if proof is None else f"PROOF-THEOREMS-{proof:03}",
                explicit_quantifier_count=1 if idx in (2, 3) else None,
            )
            for idx, (obj, a, b, proof) in enumerate(
                (
                    (2, 13, 16, 1),
                    (3, 31, 38, 2),
                    (4, 49, 52, 3),
                    (8, 92, 95, 4),
                    (9, 114, 124, None),
                    (10, 129, 136, 5),
                ),
                1,
            )
        ]
        out = c(6, dict(declarations=declarations))
        self.assertEqual(
            tuple(x["proof_status"] for x in out["declarations"]),
            ("partial", "partial", "partial", "partial", "absent", "partial"),
        )
        self.assertEqual(
            tuple(x["explicit_quantifier_count"] for x in out["declarations"]),
            (None, 1, 1, None, None, None),
        )
        self.reject(
            "DUPLICATE_THEOREM_ID",
            lambda: c(6, dict(declarations=declarations + [declarations[0]])),
        )
        bad = copy.deepcopy(declarations)
        bad[0]["proof_status"] = None
        self.reject("MISSING_PROOF_STATUS", lambda: c(6, dict(declarations=bad)))
        request = dict(
            sequence=opaque(ref("sequence")),
            limit=opaque(ref("limit")),
            objects={
                thid(i): theorem(i, a, b)
                for i, a, b in ((1, 1, 5), (12, 18, 18), (13, 19, 19), (15, 21, 21))
            },
            relations=[
                dict(id=f"TLC-SR-THEOREMS-{i:03}", target=thid(j), evidence=opaque(ref("relation")))
                for i, j in ((11, 1), (12, 1), (14, 1))
            ],
            unresolved=(ur(2), ur(3), ur(4)),
        )
        out = c(7, request)
        self.assertEqual(len(out["objects"]), 4)
        self.assertEqual(out["unresolved"], request["unresolved"])
        self.reject("MISSING_COMMUNITY_SEQUENCE", lambda: c(7, dict(request, sequence=None)))
        self.reject("MISSING_LIMIT_STATE", lambda: c(7, dict(request, limit=None)))
        bad = copy.deepcopy(request)
        bad["relations"][0]["target"] = "unknown"
        self.reject("DANGLING_STABILITY_RELATION", lambda: c(7, bad))
        labels = (
            "Message",
            "Principles",
            "Values",
            "Virtues",
            "Capacities",
            "Competencies",
            "Practice",
            "Lived Experience",
        )
        roles = [
            dict(ordinal=i, label=label, role=theorem(i + 17, 80 + i), unresolved_mapping=ur(u))
            for i, (label, u) in enumerate(zip(labels, (1, 5, 7, 8, 9, 10, 11, 12)), 1)
        ]
        out = c(8, dict(roles=list(reversed(roles))))
        self.assertEqual(tuple(x["label"] for x in out["roles"]), labels)
        self.assertEqual(
            tuple(x["unresolved_mapping"] for x in out["roles"]),
            tuple(x["unresolved_mapping"] for x in roles),
        )
        self.reject("MISSING_DIMENSION_ROLE", lambda: c(8, dict(roles=roles[:-1])))
        self.reject("DUPLICATE_SOURCE_ORDINAL", lambda: c(8, dict(roles=roles[:-1] + [roles[0]])))
        bad = copy.deepcopy(roles)
        bad[0]["unresolved_mapping"] = "unknown"
        self.reject("DROPPED_CROSS_DOMAIN_UNRESOLVED", lambda: c(8, dict(roles=bad)))
        request = dict(
            role=dict(
                ordinal=2, label="Principles", role=theorem(19, 82), unresolved_mapping=ur(6)
            ),
            rational_coherence_label=theorem(19, 82),
        )
        self.assertEqual(c(9, request)["rational_coherence_label"]["payload"], BINARY)
        for field, value, code in (
            ("label", "Values", "WRONG_DIMENSION_LABEL"),
            ("ordinal", 3, "WRONG_SOURCE_ORDINAL"),
            ("unresolved_mapping", "unknown", "MISSING_PRINCIPLES_UNRESOLVED"),
        ):
            self.reject(
                code, lambda: c(9, dict(request, role=dict(request["role"], **{field: value})))
            )

    def test_contextual_examination_and_value(self):
        scope = dict(
            feature=feature("21-FAIRNESS", 17),
            snapshot=SNAPSHOT,
            contract_version="1.0.0",
            subject=ref("subject"),
            property=ref("property"),
            rule=ref("rule"),
            domain=ref("domain"),
            occurrence="1",
            revision="r1",
        )
        request = dict(
            scope=scope,
            execution_status="executable",
            mode="evaluate",
            property=opaque(ref("property")),
        )
        calls = []

        def evaluator():
            calls.append(1)
            return False

        def run(**kwargs):
            return tllib.examine_scientific_property(request, **kwargs)

        out = run(evaluator_scope=scope, method=ref("method"), evaluator=evaluator)
        self.assertEqual(out.conclusion, "refuted")
        self.assertEqual(out.evidence["reported_predicate"], False)
        self.assertEqual(calls, [1])
        self.assertEqual(
            run(evaluator_scope=scope, method=ref("method"), evaluator=lambda: True).conclusion,
            "satisfied",
        )
        self.reject("EXAMINATION_MEANS_UNAVAILABLE", lambda: run())
        self.reject(
            "EXAMINATION_EVALUATOR_FAILED",
            lambda: run(evaluator_scope=scope, method=ref("method"), evaluator=lambda: 1),
        )
        self.reject(
            "EXAMINATION_INCOMPATIBLE_SCOPE",
            lambda: run(
                evaluator_scope=dict(scope, revision="r2"),
                method=ref("method"),
                evaluator=evaluator,
            ),
        )
        self.reject(
            "EXAMINATION_INCOMPATIBLE_SCOPE",
            lambda: tllib.examine_scientific_property(
                dict(request, scope=dict(scope, contract_version="2.0.0"))
            ),
        )
        for kind in (
            "witness_found",
            "incomplete_search",
            "sampled_test",
            "finite_exhaustive",
            "supplied_proof",
            "opaque_result",
            "supplied_result",
        ):
            evidence = dict(
                scope=scope,
                kind=kind,
                method=ref("method"),
                content=opaque(ref("evidence")),
                reported_predicate=None,
                observations=(),
                limits=(),
            )
            out = run(evidence=evidence)
            self.assertEqual(out.conclusion, "not_established")
            self.assertEqual(out.evidence["kind"], kind)
            self.assertEqual(out.evidence["content"]["payload"], BINARY)
        structural = dict(
            request,
            scope=dict(scope, feature=feature("06-THEOREMS", 4)),
            execution_status="structural_only",
        )
        self.reject(
            "EXAMINATION_EXECUTION_FORBIDDEN",
            lambda: tllib.examine_scientific_property(
                structural,
                evaluator_scope=structural["scope"],
                method=ref("method"),
                evaluator=evaluator,
            ),
        )
        self.assertEqual(
            tllib.examine_scientific_property(
                dict(structural, mode="inspect"), evaluator=evaluator
            ).conclusion,
            "not_examined",
        )
        self.assertEqual(calls, [1])
        representation = dict(
            space=dict(
                space="space", basis="basis", domain="domain", unit="unit", convention="convention"
            ),
            shape=(),
            scalar_type="bool",
        )
        operation = dict(
            identity="predicate",
            inputs=(),
            parameters=(),
            outputs=(dict(role="result", representation=representation),),
            effect="pure",
        )
        qualified = dict(
            evaluator_scope=scope,
            method=ref("method"),
            evaluator=evaluator,
            expected_operation=operation,
        )
        self.assertEqual(run(**qualified, actual_operation=operation).conclusion, "refuted")
        with self.assertRaises(tllib.TllibError):
            run(**qualified, actual_operation=dict(operation, identity="other"))
        with self.assertRaises(tllib.TllibError):
            run(**qualified, actual_operation=dict(operation, effect="writes"))
        self.assertEqual(calls, [1, 1])
        tensor = dict(representation, shape=(2, 2), scalar_type="float64", axes=("row", "col"))
        declared = dict(operation, inputs=(dict(role="sample", representation=tensor),))
        qualified["expected_operation"] = declared
        self.assertEqual(run(**qualified, actual_operation=declared).conclusion, "refuted")
        for axes in (("col", "row"), (), ("row",), ("row", "")):
            mismatched = dict(tensor, axes=axes)
            actual = dict(declared, inputs=(dict(role="sample", representation=mismatched),))
            with self.assertRaises(tllib.TllibError):
                run(**qualified, actual_operation=actual)
        self.assertEqual(calls, [1, 1, 1])
        identity = dict(quantity=ref("P"), occurrence="1", context=ref("context"), unit=None)
        value = dict(
            identity=identity,
            purpose="scientific_calibration",
            value=None,
            method=ref("method"),
            observations=(),
            limits=(),
        )
        self.assertIsNone(
            tllib.check_scientific_value(value, identity, "scientific_calibration")["value"]
        )
        self.reject(
            "EXAMINATION_INCOMPATIBLE_VALUE",
            lambda: tllib.check_scientific_value(
                value, dict(identity, quantity=ref("R")), "scientific_calibration"
            ),
        )
        self.reject(
            "EXAMINATION_INCOMPATIBLE_VALUE",
            lambda: tllib.check_scientific_value(value, identity, "ml_parameter_learning"),
        )

    def test_resolved_documentary_examination(self):
        scope = dict(
            feature=feature("21-FAIRNESS", 17),
            snapshot=SNAPSHOT,
            contract_version="1.0.0",
            subject=ref("subject", commit="r1"),
            property=ref("property"),
            rule=ref("rule"),
            domain=ref("domain"),
            occurrence="1",
            revision="r1",
        )
        request = dict(
            scope=scope,
            execution_status="executable",
            mode="evaluate",
            property=opaque(scope["property"]),
        )
        operation = dict(identity="predicate", inputs=(), parameters=(), outputs=(), effect="pure")
        resolved = []
        evaluated = []

        def resolver(reference):
            resolved.append(reference)
            return opaque(reference)

        def evaluator(values):
            evaluated.append(values)
            self.assertEqual(values["subject"]["source_reference"], scope["subject"])
            self.assertEqual(values["property"], request["property"])
            return False

        def run(adapter, **kwargs):
            arguments = dict(
                evaluator_scope=scope,
                method=ref("method"),
                evaluator=evaluator,
                expected_operation=operation,
                actual_operation=operation,
                resolver=adapter,
            )
            arguments.update(kwargs)
            return tllib.examine_scientific_property(request, **arguments)

        self.assertEqual(run(resolver).conclusion, "refuted")
        self.assertEqual(len(resolved), 5)
        self.assertEqual(len(evaluated), 1)
        self.reject("REFERENCE_SOURCE_UNAVAILABLE", lambda: run(lambda _: None))
        self.reject(
            "REFERENCE_RESOLUTION_MISMATCH",
            lambda: run(lambda reference: opaque(dict(reference, source_commit="r2"))),
        )

        def failure(_):
            raise RuntimeError("unavailable adapter")

        self.reject("REFERENCE_RESOLVER_FAILED", lambda: run(failure))
        self.reject(
            "EXAMINATION_INCOMPATIBLE_SCOPE",
            lambda: run(lambda reference: opaque(reference, b"different")),
        )
        with self.assertRaises(tllib.TllibError):
            run(resolver, actual_operation=dict(operation, identity="other"))
        request["mode"] = "inspect"
        self.assertEqual(run(resolver).conclusion, "not_examined")
        self.assertEqual(len(resolved), 5)
        self.assertEqual(len(evaluated), 1)

        request["mode"] = "evaluate"
        self.assertEqual(run(resolver, evaluator=lambda _: True).conclusion, "satisfied")
        self.reject("EXAMINATION_EVALUATOR_FAILED", lambda: run(resolver, evaluator=lambda _: 1))
        self.assertEqual(len(resolved), 15)
        self.assertEqual(len(evaluated), 1)


if __name__ == "__main__":
    unittest.main()
