"""Example adapter for existing sklearn estimators; not a TL learning algorithm."""
def fit_predict(data, config):
    model = config["model"]
    if isinstance(model, type):
        model = model(**config.get("model_parameters", {}))
    model.fit(data["x_train"], data["y_train"])
    predictions = model.predict(data["x_eval"])
    criterion = config.get("criterion")
    return {"model": model, "predictions": predictions.tolist(),
            "score": float(criterion(data["y_eval"], predictions)) if criterion else None}
