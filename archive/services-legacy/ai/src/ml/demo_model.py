"""
Pre-trained scikit-learn demo model (Iris classifier).

At module import time, trains a RandomForestClassifier on the iris dataset
and serialises the model to `demo_classifier.pkl` inside MODEL_DIR if the
file does not already exist.
"""

from __future__ import annotations

import logging
from pathlib import Path

import joblib
import numpy as np
from sklearn.datasets import load_iris
from sklearn.ensemble import RandomForestClassifier
from sklearn.model_selection import train_test_split

from src.config import settings

logger = logging.getLogger(__name__)

MODEL_NAME = "iris_classifier"
MODEL_FILE = "demo_classifier.pkl"

# Iris feature names used for documentation / tag mapping hints
IRIS_FEATURE_NAMES = [
    "sepal_length",
    "sepal_width",
    "petal_length",
    "petal_width",
]
IRIS_TARGET_NAMES = ["setosa", "versicolor", "virginica"]


def _train_and_save(model_path: Path) -> RandomForestClassifier:
    """Train a simple RandomForest on the iris dataset and persist."""
    logger.info("Training demo iris classifier …")
    data = load_iris()
    X_train, X_test, y_train, y_test = train_test_split(
        data.data, data.target, test_size=0.2, random_state=42
    )

    clf = RandomForestClassifier(
        n_estimators=50, max_depth=4, random_state=42
    )
    clf.fit(X_train, y_train)

    score = clf.score(X_test, y_test)
    logger.info(
        "Demo model trained — test accuracy: %.3f  (saving to %s)",
        score,
        model_path,
    )

    model_path.parent.mkdir(parents=True, exist_ok=True)
    joblib.dump(clf, model_path)
    return clf


def load_or_train() -> RandomForestClassifier:
    """Return the demo classifier, training & saving it if necessary."""
    model_dir = Path(settings.model_dir)
    model_path = model_dir / MODEL_FILE

    if model_path.exists():
        logger.info("Loading pre-trained demo model from %s", model_path)
        return joblib.load(model_path)

    return _train_and_save(model_path)


# Module-level singleton — trained once on first import
demo_model: RandomForestClassifier = load_or_train()
