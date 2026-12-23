# Corpus de domaine réutilisables et constitution des systèmes TL

Date : 23 décembre 2026. Statut : orientation de conception expérimentale validée ; non normative pour tllib-specs.

## 1. Finalité

Préparer des connaissances et des moyens computationnels propres à un domaine indépendamment d'un jeu d'observations cible, afin de faciliter la constitution de systèmes Tradition Learning (TL) pour plusieurs problèmes. La réduction des besoins en observations, l'amélioration des performances et les coûts associés restent à mesurer.

Un corpus préparé n'est pas une Tradition. Il fournit des contenus susceptibles de guider la constitution et les activités d'un système TL. La Tradition se développe selon les mécanismes scientifiques de TL ; elle ne se confond ni avec un catalogue, ni avec un modèle préentraîné, ni avec un ensemble d'annotations.

## 2. Organisation du travail

- Étudier le domaine : connaissances humaines, ressources existantes, relations, propriétés, contraintes, possibilités, méthodes de calcul et limites.
- Constituer un système : Mission et Problème, ressources, Maître, Disciples, Communauté, Capacités et contenus initiaux pertinents des huit objets fondamentaux, selon les conditions scientifiques.
- Faire fonctionner le système sur les observations du problème cible : transmission, transformation, exploration, examens, régulation, contributions et développement de la Tradition.

Cette organisation n'est pas une succession obligatoire de phases scientifiques. Des Disciples peuvent être constitués avant la disponibilité d'un dataset cible. L'étude préalable peut elle-même être menée par un système TL et comporter un apprentissage sur d'autres ressources. Les activités d'étude, de découverte et d'enrichissement se poursuivent aussi pendant l'apprentissage cible.

## 3. Les huit objets fondamentaux

L'étude doit alimenter, selon leurs définitions scientifiques respectives, les Messages, Principes, Valeurs, Vertus, Capacités, Compétences, Pratiques et Expériences vécues. Elle ne doit pas imposer que tous soient initialement renseignés.

Une publication scientifique préalable ou une intelligibilité humaine du contenu ne constitue pas une exigence universelle. Un contenu peut être computationnel, distribué ou difficile à interpréter humainement. Son appartenance à un objet TL dépend néanmoins des conditions scientifiques correspondantes ; sa mobilisation effective exige les moyens computationnels appropriés. Une représentation interne n'est pas automatiquement un Principe, un algorithme disponible n'est pas automatiquement une Compétence, et une Expérience vécue ne peut être fabriquée sans activité effectivement vécue.

Les Principes peuvent ouvrir des possibilités, imposer des contraintes, orienter des activités, soutenir des examens et des découvertes. Ils ne se réduisent pas à des transformations de données ou à des pénalités. Réutiliser les méthodes existantes d'apprentissage informé, notamment PIML et SciML, lorsque pertinentes, sans leur attribuer automatiquement une signification scientifique TL.

## 4. Première application : domaine vestimentaire

DeepFashion2 est retenu comme ressource d'étude (https://github.com/switchablenorms/DeepFashion2). Étudier les objets vestimentaires indépendamment de leur représentation Fashion-MNIST : anatomie et fonction, constitution et assemblage, géométrie et topologie, relations entre parties, matières et déformations, identité et différenciation, construction et générativité, représentation et observabilité.

Les connaissances préparées peuvent servir à la classification, à la segmentation, à la reconnaissance de parties, à la génération ou à la conception. Les propriétés effectivement observables à 28 × 28 pixels et leur utilité doivent être examinées pour Fashion-MNIST. Les familles de Principes envisagées restent des candidats à étudier, pas des lois universelles validées. Ne pas supposer que l'absence d'un détail visible implique son absence physique.

L'étude de DeepFashion2 n'implique pas automatiquement l'entraînement sur ses images. Toute utilisation de données externes, de modèles préentraînés ou de connaissances supplémentaires doit être documentée, avec provenance, droits d'utilisation et coût, pour éviter les fuites et les comparaisons trompeuses.

## 5. Responsabilités expérimentales

A (tl_experimental) : mécanismes génériques réutilisables, notamment apprentissage conventionnel et informé, moyens numériques et fonctionnement TL, sans dépendance au domaine vestimentaire.

B (campagne) : Mission, Problème, ressources et contenus propres au domaine, raccordement aux mécanismes génériques.

C (notebook) : préparation commune des observations cibles, configuration et orchestration des stratégies distinctes.

D (expérimentation) : mesurer performances, robustesse, observations nécessaires, coûts de préparation et d'exécution, et effets des acquis réutilisables. Ne pas forcer la supériorité de TL ni fabriquer des ressemblances ou des différences entre stratégies. Le réemploi d'un corpus ne se confond pas nécessairement avec le transfer learning, mais peut le combiner avec d'autres méthodes.

## 6. Perspective pour TLC

Tradition Learning Community pourrait proposer aux startups, petites entreprises et autres organisations des études de domaine, corpus structurés, représentations, annotations, opérateurs, contraintes et ressources réutilisables pour faciliter leurs apprentissages avec peu de données propres. L'activité de préparation de données et d'annotations constitue une analogie économique, non une identité technique avec TL.

Ces prestations pourraient mutualiser le coût d'étude entre plusieurs applications. Elles doivent respecter les licences, la confidentialité, la provenance, les limites de validité et les conditions d'usage. Leur valeur économique et leur efficacité doivent être démontrées par des pilotes ; aucun gain ni marché n'est considéré acquis.

Distinguer la fourniture d'un corpus initial, la réutilisation d'une Tradition déjà développée et la continuation d'un système TL existant.

## 7. Suite immédiate

Poursuivre l'étude des Principes du domaine vestimentaire, puis des sept autres objets fondamentaux, avant toute nouvelle implémentation. Ne pas modifier les contrats scientifiques ni la bibliothèque industrielle sur la seule base de cette orientation.
