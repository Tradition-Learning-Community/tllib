"""Optional numerical backends; no automatic scientific qualification."""


def search_symbolic(x, y, *, binary_operators, unary_operators=(),
                    iterations, maxsize, seed=0):
    """General symbolic search via optional PySR; return fitted search object."""
    import numpy as np
    from pysr import PySRRegressor
    x, y = np.asarray(x, dtype=float), np.asarray(y, dtype=float)
    if x.ndim != 2 or y.ndim != 1 or len(x) != len(y) or not len(x):
        raise ValueError("Expected aligned numerical observations")
    if not np.isfinite(x).all() or not np.isfinite(y).all():
        raise ValueError("Expected finite observations")
    if iterations < 1 or maxsize < 1:
        raise ValueError("Positive search bounds required")
    return PySRRegressor(binary_operators=list(binary_operators),
                         unary_operators=list(unary_operators),
                         niterations=iterations, maxsize=maxsize,
                         random_state=seed, deterministic=True,
                         parallelism="serial").fit(x, y)


def constrained_optimize(objective, initial, *, constraints=(), bounds=None,
                         method="SLSQP", options=None):
    """Use explicit mathematical constraints with SciPy; inspect solver result."""
    from scipy.optimize import minimize
    return minimize(objective, initial, constraints=constraints, bounds=bounds,
                    method=method, options=options)


def examine_expression(expression, symbols, x, y):
    """Evaluate a symbolic candidate on supplied independent observations."""
    import numpy as np
    import sympy as sp
    x, y = np.asarray(x, dtype=float), np.asarray(y, dtype=float)
    symbols = tuple(symbols)
    if x.ndim != 2 or x.shape[1] != len(symbols) or y.shape != (len(x),) or not len(x):
        raise ValueError("Expected aligned observations and symbols")
    if not np.isfinite(x).all() or not np.isfinite(y).all():
        raise ValueError("Expected finite observations")
    if not expression.free_symbols.issubset(set(symbols)):
        raise ValueError("Unbound symbols")
    # Only use trusted expressions, as lambdify generates executable code.
    prediction = np.broadcast_to(np.asarray(sp.lambdify(symbols, expression, "numpy")(*x.T)), y.shape)
    if np.iscomplexobj(prediction) or not np.isfinite(prediction).all():
        raise ValueError("Nonfinite or complex prediction")
    return prediction - y
