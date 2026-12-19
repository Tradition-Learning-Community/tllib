# E0.3 — Réception technique

CI nº 8 réussie sur dc2b80a6d2d79c6c7c4e7d958ec71e9385dec842 : Python 3.10 et 3.12, 18 tests prévus.
https://github.com/Tradition-Learning-Community/tllib/actions/runs/50542882656

Périmètre minimal reçu : cycles locaux concurrents, guidage explicite, offre de contenus, adaptation, évaluation/régulation, isolation des échecs, apprentissage sklearn et diagnostics natifs. Sélection matérielle testée par simulation. API publique raccordée dans le complément de réception.

Les tests utilisent quelques observations, sans téléchargement de datasets ni entraînement lourd. Les seuils de fixture ne sont pas des règles TL. Les modèles restent en mémoire ; leur conservation relève du lot 04. Distribution Ray/Redis, multi-GPU, reprise exacte et essais sur accélérateurs réels non livrés. Le scheduler conserve un travail actif par Disciple. Pas de qualification scientifique implicite ni de preuve de bénéfice TL.
