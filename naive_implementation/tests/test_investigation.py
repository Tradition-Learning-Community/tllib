import pytest
from tl_experimental import (describe_groups, rank_associations, extract_rules,
    capture_representation, informed_loss, symbolic_regression)


def test_numerical():
    np = pytest.importorskip("numpy")
    pytest.importorskip("scipy")
    x = np.arange(8.).reshape(-1, 1)
    y = x[:, 0] >= 4
    assert describe_groups(x, y)[True][0] == 4
    assert rank_associations(x, x[:, 0])[0].statistic == pytest.approx(1)
    rules = extract_rules(x, y, max_depth=1, random_state=0)
    for row, label in zip(x, y):
        assert [r.prediction for r in rules if r.applies(row)] == [label]


def test_symbolic():
    np = pytest.importorskip("numpy")
    sp = pytest.importorskip("sympy")
    x = np.linspace(-2, 2, 21).reshape(-1, 1)
    y = 2*x[:, 0]**2 + 3
    expr, mse = symbolic_regression(x, y, degree=2, terms=1)[0]
    assert mse < 1e-20
    assert float(expr.subs(sp.Symbol("x0"), 3)) == pytest.approx(21)


def test_torch():
    torch = pytest.importorskip("torch")
    model = torch.nn.Sequential(torch.nn.Linear(2, 3), torch.nn.ReLU())
    x = torch.ones(4, 2)
    assert capture_representation(model, model[0], x)[0].shape == (4, 3)
    assert model.training
    z = torch.tensor([2.], requires_grad=True)
    loss = informed_loss(z.sum()*0, [z], [0.5])
    loss.backward()
    assert z.grad.item() == pytest.approx(2)
