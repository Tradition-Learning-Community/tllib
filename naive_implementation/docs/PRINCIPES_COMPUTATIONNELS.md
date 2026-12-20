# Principes computationnels — bibliothèque expérimentale

Le Principe est associé au Disciple; son usage dépend de la Pratique et des moyens disponibles. Un modèle informé n'est qu'une réalisation possible. Principle(knowledge, support) conserve son identité. Aucun mécanisme ne qualifie automatiquement une expression.

## Moyens génériques

- principles.py: mobilisation explicite et protocole de candidats.
- investigation.py: statistiques par groupes, dépendances numériques, règles d'arbres, observation de représentations PyTorch, résidus différentiables et recherche polynomiale.
- formal_search.py: recherche symbolique PySR avec opérateurs et bornes explicites, optimisation contrainte SciPy, examen numérique d'expressions SymPy de confiance sur observations distinctes.

Les dépendances investigation et symbolic sont facultatives. PySR requiert Julia et peut nécessiter un téléchargement initial. Les bornes de recherche ne sont pas des limites strictes de temps ou mémoire. Les expressions et règles ne sont pas des Principes qualifiés. Les activations ne sont pas des schèmes identifiés. Les résultats peuvent être utilisés pour régression, classification, dynamique, simulation ou autres travaux après adaptation des données et opérations. Les outils numériques ne prétendent pas couvrir toute représentation ou toute découverte.

Le Disciple choisit les opérations via les mécanismes existants de Pratique et de décision. Les candidats sont déclarés par tl_discoveries, conservés avec supports et examinés avant intégration éventuelle. Les coûts doivent être mesurés dans la réalisation; aucun compteur implicite dans ces fonctions.

Les tests génériques couvrent notamment une relation continue et une optimisation contrainte sans images. Les tests ne sont pas encore exécutés; PySR n'est pas validé. L'orchestration autonome reste à raccorder. La campagne 002 instancie ces moyens dans experiments/campaign_002, jamais dans le moteur générique.

## Production guidée

Un Disciple peut mobiliser un Principe pour produire des observations, des simulations, des expressions ou des artefacts, et pas seulement modifier un modèle. derive_observations fournit une dérivation générique avec identité du parent, Principe et opération. L'admissibilité est explicite et indépendante de la prédiction; False et None n'autorisent pas la production. Ce résultat technique n'est pas un neuvième objet TL. La conservation des artefacts réutilise Tradition et les supports existants. Comptabiliser les parents uniques, variantes produites, présentations, tentatives rejetées et coûts. Ne jamais répartir les variantes d'un même parent entre apprentissage et examen indépendant. Aucune transformation universelle imposée.
