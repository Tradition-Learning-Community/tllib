# E0.3 — Périmètre de réception

CI nº 7 réussie : https://github.com/Tradition-Learning-Community/tllib/actions/runs/50542388624 (16 tests prévus).
Complément : adaptateur sklearn fit/predict, deux apprentissages locaux, examen sur observations séparées, adaptation explicite du modèle et erreur native de dimension. Deux tests supplémentaires. La CI de ce complément doit réussir avant réception.

Les seuils du test sont des critères de fixture, non des règles TL. Le modèle appris est retourné en mémoire ; sa conservation native relève du lot 04. Les cycles réentraînent ici un estimateur neuf, sans prétendre reprendre son état. La distribution Ray/Redis, le multi-GPU et les essais matériels réels ne sont pas livrés. Les conditions scientifiques et l'intégration effective de contenus ne sont pas attestées par ces tests.
