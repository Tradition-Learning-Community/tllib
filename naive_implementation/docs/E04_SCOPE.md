# E0.4 — Artefacts et héritage (prototype)

Le modèle entraîné reste une ressource computationnelle. Il n'est pas automatiquement un artefact. Une production explicitement choisie à partir d'une réalisation réussie peut être soumise par le Disciple sans promotion préalable. L'attribution utilise les références de réalisation et de Pratique du journal, et les dépendances fournies. L'examen explicite et l'intégration expérimentale restent distincts.

Le cas retenu pour la réception est la régression : à partir de trois observations, un Disciple ajuste une régression existante (scikit-learn), estime des réponses pour de nouvelles entrées, conserve ces couples numériques en NPZ et les soumet à examen. Après examen, retrait du producteur et suppression des fichiers temporaires, un autre Disciple exploite ces couples dans la même Pratique. Les valeurs estimées ne sont pas des observations mesurées. Le test vérifie la circulation et la réutilisation, pas un gain scientifique.

```sh
python -m pytest
python examples/regression_heritage.py
```

Le support de conservation par fichier, avec empreinte et manifeste atomique, reste indépendant du format. Les autres productions (classification, génération, synthèse, etc.) ne sont pas implémentées spécifiquement dans ce lot. Pas de générateur universel, de fusion automatique, de reconnaissance scientifique ni de Livre sacré complet. Une politique d'examen est fournie pour le cas étudié, sans inventer de métrique TL. Le retrait et la libération de références se font à un point sûr, sans collecte automatique. La continuation complète reste différée.
