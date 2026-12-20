from tl_experimental import Message, group_by, select, sort, shuffle, sample, transform, batches

def test_message_selection():
    rows = ((0, "a"), (1, "b"), (2, "a"), (3, "b"))
    m = Message(rows, source="dataset")
    groups = group_by(m, lambda r: r[1])
    assert groups["a"].content == (rows[0], rows[2])
    assert groups["a"].source == m.id
    assert select(m, lambda r: r[1] == "b").content == groups["b"].content
    assert sort(m, lambda r: r[0], reverse=True).content == rows[::-1]
    assert shuffle(m, seed=42).content == shuffle(m, seed=42).content
    assert len(set(sample(m, 3, seed=42).content)) == 3
    assert transform(m, lambda r: (r[0], r[1].upper())).content[0] == (0, "A")
    assert tuple(b.content for b in batches(groups["a"], size=1)) == ((rows[0],), (rows[2],))
    assert m.content == rows
