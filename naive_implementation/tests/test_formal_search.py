import pytest
from tl_experimental import constrained_optimize, examine_expression, symbolic_regression


def test_physical_constraint():
    pytest.importorskip("scipy")
    result = constrained_optimize(lambda x: (x[0]-3)**2, [0.],
        constraints=[{"type": "ineq", "fun": lambda x: 1-x[0]}])
    assert result.success
    assert result.x[0] == pytest.approx(1, abs=1e-6)


def test_continuous_relation_on_new_observations():
    np = pytest.importorskip("numpy")
    sp = pytest.importorskip("sympy")
    x = np.linspace(-2, 2, 21).reshape(-1, 1)
    expr, _ = symbolic_regression(x, 3+2*x[:,0]**2, degree=2, terms=1)[0]
    fresh = np.array([[3.], [4.]])
    residual = examine_expression(expr, [sp.Symbol("x0")], fresh, [21., 35.])
    assert np.allclose(residual, 0)
