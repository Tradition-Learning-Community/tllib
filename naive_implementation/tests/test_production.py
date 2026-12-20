from tl_experimental import Principle, derive_observations


def test_derivation_provenance_and_admission():
    p = Principle("positive domain")
    rows = list(derive_observations(p, [("source", 2)],
        lambda x: [x+1, -x, 0],
        lambda knowledge, original, candidate: True if candidate > 0 else None,
        operation_name="numeric_variation"))
    assert len(rows) == 1
    assert rows[0].content == 3
    assert rows[0].parent_id == "source"
    assert rows[0].principle_id == p.id
    assert rows[0].id != "source"
