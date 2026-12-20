"""Generic investigation means; results are evidence, not qualified Principles."""
from dataclasses import dataclass


def describe_groups(x, y):
    import numpy as np
    x, y = np.asarray(x, dtype=float), np.asarray(y)
    if x.ndim != 2 or y.ndim != 1 or len(x) != len(y) or not len(x) or not np.isfinite(x).all():
        raise ValueError("Expected finite aligned feature matrix and labels")
    return {k: (len(v), v.mean(0), v.var(0))
            for k in np.unique(y) for v in [x[y == k]]}


def rank_associations(x, y):
    import numpy as np
    from scipy.stats import spearmanr
    x, y = np.asarray(x, dtype=float), np.asarray(y, dtype=float)
    if x.ndim != 2 or y.ndim != 1 or len(x) != len(y) or len(x) < 2:
        raise ValueError("Expected aligned numerical observations")
    return tuple(spearmanr(col, y) for col in x.T)


@dataclass(frozen=True)
class TreeRule:
    conditions: tuple
    prediction: object

    def applies(self, row):
        return all(row[i] <= t if left else row[i] > t
                   for i, t, left in self.conditions)


def extract_rules(x, y, **parameters):
    from sklearn.tree import DecisionTreeClassifier
    model = DecisionTreeClassifier(**parameters).fit(x, y)
    tree = model.tree_
    rules = []
    def visit(node, path):
        left, right = tree.children_left[node], tree.children_right[node]
        if left == right:
            rules.append(TreeRule(path, model.classes_[tree.value[node][0].argmax()]))
        else:
            i, t = int(tree.feature[node]), float(tree.threshold[node])
            visit(left, path + ((i, t, True),))
            visit(right, path + ((i, t, False),))
    visit(0, ())
    return tuple(rules)


def capture_representation(model, layer, inputs):
    """Capture one explicit torch module output; restore training flags."""
    import torch
    if not any(m is layer for m in model.modules()):
        raise ValueError("Layer must belong to model")
    outputs = []
    def capture(module, args, output):
        if not isinstance(output, torch.Tensor):
            raise TypeError("Expected tensor layer output")
        outputs.append(output.detach().cpu().clone())
    flags = [(m, m.training) for m in model.modules()]
    hook = layer.register_forward_hook(capture)
    try:
        model.eval()
        with torch.no_grad():
            model(inputs)
    finally:
        hook.remove()
        for module, flag in flags:
            module.training = flag
    return tuple(outputs)


def informed_loss(base_loss, residuals, weights):
    """Combine explicitly chosen differentiable residuals, no implicit weights."""
    import torch
    residuals, weights = tuple(residuals), tuple(weights)
    if len(residuals) != len(weights):
        raise ValueError("One weight per residual required")
    result = base_loss
    for residual, weight in zip(residuals, weights):
        if not isinstance(residual, torch.Tensor) or not residual.numel():
            raise ValueError("Expected nonempty tensor residual")
        if not 0 <= float(weight) < float("inf"):
            raise ValueError("Expected finite nonnegative weight")
        result = result + weight * residual.square().mean()
    return result


def symbolic_regression(x, y, *, degree, terms):
    """Bounded polynomial structure search using sklearn and SymPy.

    Return candidate expressions and training residuals, not laws.
    Search is greedy, with a caller-supplied degree and term budget.
    """
    import numpy as np
    import sympy as sp
    from sklearn.preprocessing import PolynomialFeatures
    x, y = np.asarray(x, dtype=float), np.asarray(y, dtype=float)
    if x.ndim != 2 or y.ndim != 1 or len(x) != len(y) or not len(x) or not np.isfinite(x).all() or not np.isfinite(y).all():
        raise ValueError("Expected finite aligned numerical observations")
    if degree < 1 or terms < 1:
        raise ValueError("Positive search bounds required")
    features = PolynomialFeatures(degree=degree, include_bias=False)
    a = features.fit_transform(x)
    symbols = sp.symbols("x0:" + str(x.shape[1]))
    selected, results = [], []
    for _ in range(min(terms, a.shape[1])):
        best = None
        for j in range(a.shape[1]):
            if j in selected:
                continue
            ids = selected + [j]
            design = np.column_stack((np.ones(len(x)), a[:, ids]))
            coef = np.linalg.lstsq(design, y, rcond=None)[0]
            mse = float(np.mean((design @ coef - y)**2))
            if best is None or mse < best[0]:
                best = (mse, j, coef)
        mse, j, coef = best
        selected.append(j)
        expr = sp.Float(coef[0])
        for c, idx in zip(coef[1:], selected):
            expr += sp.Float(c) * sp.prod(s**int(p) for s, p in zip(symbols, features.powers_[idx]))
        results.append((expr, mse))
    return tuple(results)
