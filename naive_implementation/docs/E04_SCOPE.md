# E0.4 — Artefacts et héritage (prototype)

Le modèle entraîné reste une ressource computationnelle. Il n'est pas automatiquement un artefact. Une production explicitement choisie à partir d'une réalisation réussie peut être soumise par le Disciple sans promotion préalable. L'attribution utilise les références de réalisation et de Pratique du journal, et les dépendances fournies. L'examen explicite et l'intégration expérimentale restent distincts.

Le cas retenu pour la réception est la régression : à partir de trois observations, un Disciple ajuste une régression existante (scikit-learn), estime des réponses pour de nouvelles entrées, conserve ces couples numériques en NPZ et les soumet à examen. Après examen, retrait du producteur et suppression des fichiers temporaires, un autre Disciple exploite ces couples dans la même Pratique. Les valeurs estimées ne sont pas des observations mesurées. Le test vérifie la circulation et la réutilisation, pas un gain scientifique.

```sh
python -m pytest
python examples/regression_heritage.py
```

Le support de conservation par fichier, avec empreinte et manifeste atomique, reste indépendant du format. Les autres productions (classification, génération, synthèse, etc.) ne sont pas implémentées spécifiquement dans ce lot. Pas de générateur universel, de fusion automatique, de reconnaissance scientifique ni de Livre sacré complet. Une politique d'examen est fournie pour le cas étudié, sans inventer de métrique TL. Le retrait et la libération de références se font à un point sûr, sans collecte automatique. La continuation complète reste différée.

## Représentation commune des productions

Une seule référence d'Artefact rassemble le contenu (ou son support natif),
son format, l'auteur, la réalisation et la Pratique, les dépendances et,
facultativement, la destination ou le sens d'utilisation (`purpose`).
L'examen porte sur cette référence précise. Il ne constitue pas une
nouvelle qualification scientifique.

Trois exemples non exhaustifs dans la régression :

- Sélection : conserver les couples réellement sélectionnés avec leurs indices
  d'origine et la référence de la source. Les données restent disponibles après
  retrait de la source temporaire. Une sélection par indices seuls exigerait une
  source durable et versionnée ; cette optimisation est laissée pour plus tard.
- Contrainte ou relation : conserver un contenu structuré, par exemple
  une relation de monotonie, avec `preserve_value` / `value` (codec existant).
  Le Maître peut le présenter comme Principe si approprié, et la Pratique
  compatible utilise ses moyens habituels (ex. régression à coefficient positif).
  Aucun moteur universel d'interprétation des contraintes n'est introduit.
- Production nouvelle : conserver les couples estimés ou synthétiques dans leur
  format natif, distincts des observations originales.

Les Artefacts peuvent être sources d'autres Artefacts : inscrire les
identifiants des productions antérieures dans les dépendances. Les autres
références de source restent déclaratives dans ce prototype. Les fichiers ne
sont pas automatiquement combinés, et le format ne détermine pas le sens
scientifique. Le test de sélection et contrainte démontre leur réutilisation
effective avec les mêmes mécanismes de guidage et de Pratique que le lot E03.
