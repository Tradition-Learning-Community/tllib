# Campagne TL002 — V6.9

**Dossier d’analyse expérimentale | 24 décembre 2026 | Tradition Learning Community**

## Statut et méthode

Cette campagne Fashion-MNIST porte sur une implémentation naïve (`tl_experimental` 0.2.6 et `campaign_002` 0.2.12.post1), et non sur une qualification scientifique complète de tllib. Son objectif est de soumettre les hypothèses de TL à des essais susceptibles de les contredire. Les résultats positifs comme négatifs sont conservés. Une limite du prototype ne réfute pas automatiquement la théorie ; inversement, un succès du prototype ne valide pas automatiquement la théorie. Une réfutation exige une hypothèse testable et une réalisation adéquate de ses conditions.

Les deux analyses antérieures sont conservées ci-dessous, avec corrections de portée et figures reconstruites. Les moyennes E1 et les atteintes de cible E2 ont été recalculées depuis `runs.csv`. Les autres constats détaillés sont repris des analyses fournies, sans réaudit exhaustif des journaux ni vérification des poids. Les scores sont des scores de validation ; le test indépendant est désactivé. Les indicateurs d’admissibilité et de réalisation ne constituent pas une preuve de conformité scientifique.

Les logs indiquent 54 exécutions admissibles (27 E1 et 27 E2), deux Tesla T4 détectées et 31 934 secondes environ de session (8 h 52 min). E0, E3, E4, E5/E6 et le test final n’ont pas été exécutés. Le résumé indique zéro cible E1 atteinte malgré des scores supérieurs à 86 % ; la signification de ce drapeau doit être vérifiée avant interprétation.

## Conséquences pour le développement

- Examiner les règles de recrutement, de continuation et de collaboration au regard du manuscrit et des contrats, sans imposer un nombre de générations.
- Distinguer les compositions numériques disponibles du concept scientifique de composition ; ne pas imposer un ensemble de modèles comme solution finale.
- Renforcer les références S0/SI et vérifier la stagnation de SI dans E2 ; mesurer les ressources et évaluer sur test indépendant.
- Tester les effets des contributions et de leur transmission par des comparaisons contrôlées, sans réduire la Tradition aux artefacts.

Aucune modification de code ni nouvelle expérience n’est réalisée dans ce dossier.

---

# **Analyse scientifique de la campagne TL002 — V6.9**

Nous allons regrouper les 25 sujets précédemment identifiés en grands ensembles, afin de comprendre l'expérimentation dans sa globalité : performances, équité, développement scientifique de TL, rôle des objets fondamentaux, efficacité computationnelle et conclusions.

J'ai commencé à exploiter les fichiers extraits, notamment `runs.csv`, `target_minima.csv`, `tl_audit.csv`, `tl_effects.json`, `tl_observations.json` et les journaux individuels.

**Les premiers résultats révèlent à la fois un avantage intéressant de TL en matière de performance et des limites expérimentales importantes.**

# **1. Performances générales des trois stratégies**

Rappelons les trois stratégies :

- **S0** : apprentissage conventionnel.
- **SI** : apprentissage informé.
- **ST** : Tradition Learning.

## **1.1. Accuracy à quantité d'observations égale — E1**

Les résultats suivants sont les moyennes des trois seeds.



Accuracy de validation. Axe vertical tronqué à 75 % pour rendre les écarts visibles.

| Observations | S0      | SI      | ST          |
| ------------ | ------- | ------- | ----------- |
| 1 000        | 80,47 % | 81,47 % | **82,70 %** |
| 3 000        | 83,97 % | 84,13 % | **87,40 %** |
| 5 000        | 85,03 % | 85,57 % | **88,60 %** |

Le résultat intéressant n'est pas uniquement que ST arrive en tête. Son avantage sur S0 augmente avec le nombre d'observations ; celui sur SI n'est pas monotone.

| Observations | Gain ST/S0   | Gain ST/SI   |
| ------------ | ------------ | ------------ |
| 1 000        | +2,23 points | +1,23 point  |
| 3 000        | +3,43 points | +3,27 points |
| 5 000        | +3,57 points | +3,03 points |

## **1.2. Est-ce un résultat isolé ou reproductible ?**

Voici les résultats individuels des neuf comparaisons appariées.

| Observations | Seed | S0     | SI         | ST         |
| ------------ | ---- | ------ | ---------- | ---------- |
| 1 000        | 0    | 80,5 % | 81,5 %     | **84,2 %** |
| 1 000        | 1    | 80,7 % | **81,6 %** | 81,4 %     |
| 1 000        | 2    | 80,2 % | 81,3 %     | **82,5 %** |
| 3 000        | 0    | 84,8 % | 83,9 %     | **87,6 %** |
| 3 000        | 1    | 83,7 % | 84,0 %     | **87,1 %** |
| 3 000        | 2    | 83,4 % | 84,5 %     | **87,5 %** |
| 5 000        | 0    | 84,9 % | 85,6 %     | **88,9 %** |
| 5 000        | 1    | 85,4 % | 85,2 %     | **87,9 %** |
| 5 000        | 2    | 84,8 % | 85,9 %     | **89,0 %** |

ST supérieur à S0

# **9 / 9**

ST supérieur à SI

# **8 / 9**

L'avantage est donc récurrent dans cette campagne. Il ne dépend pas uniquement d'une seed particulièrement favorable.

Cela ne suffit toutefois pas à exclure les effets du protocole, des moyens d'exploration ou de la sélection des modèles.

## **1.3. F1 macro**

| Observations | S0     | SI     | ST         |
| ------------ | ------ | ------ | ---------- |
| 1 000        | 80,2 % | 81,2 % | **82,6 %** |
| 3 000        | 83,7 % | 84,0 % | **87,4 %** |
| 5 000        | 84,8 % | 85,4 % | **88,5 %** |

Les résultats F1 macro confirment la tendance de l'accuracy. L'amélioration ne semble donc pas provenir uniquement d'une meilleure classification des catégories majoritaires.

## **1.4. Robustesse**





| Observations | S0     | SI         | ST         |
| ------------ | ------ | ---------- | ---------- |
| 1 000        | 67,6 % | **75,7 %** | 73,7 %     |
| 3 000        | 71,0 % | 76,4 %     | **79,1 %** |
| 5 000        | 73,2 % | 79,0 %     | **82,7 %** |

SI reste meilleur que ST à 1 000 observations sur cette mesure. À partir de 3 000 observations, ST prend l'avantage.

Il faudra étudier le rôle des Principes, des transformations et des Pratiques d'investigation dans cette évolution.

Attention : la robustesse mesurée ici correspond aux transformations définies par les évaluateurs de la campagne. Elle ne démontre pas une robustesse universelle.

# **2. Efficacité en données — E2**

L'objectif était d'atteindre une accuracy de validation de 86 %.

S0

0/9

SI

0/9

ST

6/9

Nombre d'exécutions ayant atteint la cible dans E2.

| Observations effectivement utilisées | Seed 0 ST  | Seed 1 ST  | Seed 2 ST  |
| ------------------------------------ | ---------- | ---------- | ---------- |
| 1 000                                | 84,1 %     | 81,4 %     | 82,9 %     |
| 3 000                                | **86,5 %** | **86,6 %** | **87,2 %** |
| 5 000                                | **88,5 %** | **87,4 %** | **88,2 %** |

ST atteint la cible dès 3 000 observations pour les trois seeds.

S0 ne l'atteint pas dans les volumes explorés.

### **Mais une anomalie importante apparaît dans SI**

Dans E2, SI utilise effectivement **1 000 observations originales**, même lorsque le volume autorisé est de 3 000 ou 5 000.

| Volume autorisé | S0 utilisé | SI utilisé | ST utilisé |
| --------------- | ---------- | ---------- | ---------- |
| 1 000           | 1 000      | 1 000      | 1 000      |
| 3 000           | 3 000      | 1 000      | 3 000      |
| 5 000           | 5 000      | 1 000      | 5 000      |

Les scores SI restent d'ailleurs identiques entre ces trois volumes pour chaque seed.

Il faut déterminer si cette stagnation résulte d'une décision légitime de la stratégie SI ou d'un défaut de progression dans son implémentation.

En attendant, nous ne pouvons pas affirmer que TL nécessite moins de données que SI pour atteindre 86 %.

Nous pouvons affirmer que **ST est la seule stratégie ayant atteint cette cible dans les exécutions E2 réalisées**.

# **3. Équité expérimentale et coût des résultats**

C'est ici que nous découvrons la principale faiblesse de notre expérimentation.

## **3.1. Nombre moyen d'entraînements**





| Observations | S0 | SI | ST    |
| ------------ | -- | -- | ----- |
| 1 000        | 6  | 13 | 92,7  |
| 3 000        | 6  | 13 | 224,7 |
| 5 000        | 6  | 13 | 259,7 |

ST a effectué beaucoup plus d'entraînements que les deux autres stratégies.

Cela n'est pas intrinsèquement contraire à Tradition Learning. Une organisation composée de plusieurs Disciples peut naturellement effectuer davantage d'activités.

Mais scientifiquement, il faut déterminer si l'amélioration provient :

- De l'organisation propre à TL.
- Des connaissances et acquis transmis.
- Des différentes Pratiques.
- Du choix de meilleurs modèles.
- Du nombre beaucoup plus important d'explorations.
- D'une combinaison de ces facteurs.

## **3.2. Temps moyen d'exécution par stratégie**

| Observations | S0     | SI         | ST             |
| ------------ | ------ | ---------- | -------------- |
| 1 000        | 6,8 s  | 33,5 s     | 6 min 11 s     |
| 3 000        | 9,6 s  | 54,5 s     | 36 min 7 s     |
| 5 000        | 13,3 s | 1 min 22 s | 1 h 8 min 34 s |

À 5 000 observations, ST consomme environ 310 fois le temps mural de S0 et 50 fois celui de SI.

Il ne s'agit pas uniquement du temps d'entraînement : ces durées comprennent les opérations instrumentées de chaque stratégie.

## **3.3. Lectures des observations originales**

| Observations distinctes | S0     | SI      | ST        |
| ----------------------- | ------ | ------- | --------- |
| 1 000                   | 13 000 | 48 091  | 466 134   |
| 3 000                   | 39 000 | 144 267 | 4 179 406 |
| 5 000                   | 65 000 | 233 785 | 8 035 746 |

Ce sont des lectures cumulées enregistrées par les registres, pas nécessairement des présentations neuronales.

Il faut distinguer deux formes de frugalité :

**Frugalité en données :** obtenir de meilleures performances avec moins d'observations originales distinctes.

**Frugalité computationnelle :** obtenir de meilleures performances avec moins de calcul, de mémoire, de temps ou d'énergie.

Notre campagne présente un signal favorable concernant la première, mais pas concernant la seconde.

# **4. Quels modèles ont effectivement produit les meilleures performances ?**

C'est une découverte majeure.

Familles des modèles sélectionnés — E1, neuf exécutions par stratégie

S0

8

1

SI

8

1

ST

1

8

Random Forest

Composition

MLP

CNN

| Modèle sélectionné | S0 | SI | ST |
| ------------------ | -- | -- | -- |
| Random Forest      | 8  | 8  | 0  |
| Composition        | 1  | 1  | 0  |
| MLP                | 0  | 0  | 1  |
| CNN                | 0  | 0  | 8  |

Alors que les cinq familles de modèles étaient déclarées disponibles, les stratégies n'ont pas convergé vers les mêmes solutions.

S0 et SI sélectionnent principalement Random Forest. ST sélectionne principalement CNN.

Cela montre que les trajectoires d'exploration ont réellement divergé.

Mais cela soulève également une question fondamentale : **pourquoi S0 et SI n'ont-elles pas découvert les configurations CNN performantes que ST a découvertes ?**

Nous devons vérifier si leurs mécanismes d'orientation étaient suffisamment compétitifs ou si leur exploration était trop limitée.

Ce constat renforce la pertinence de notre seconde expérimentation avec WRN, une référence externe plus exigeante.

# **5. Développement du système Tradition Learning**

Au-delà des performances, la campagne présente un intérêt scientifique particulier : nous avons effectivement obtenu des systèmes TL dont la structure évolue.

## **5.1. Participants, Cohortes et générations**

Les chiffres suivants sont issus des audits des trois seeds de chaque volume E1.

Participants

Générations



| Observations | Participants | Cohortes | Générations |
| ------------ | ------------ | -------- | ----------- |
| 1 000        | 8            | 1 à 2    | 4           |
| 3 000        | 18           | 1        | 14          |
| 5 000        | 28           | 2        | 24          |

Nous ne sommes donc plus dans une expérimentation réduite à un Maître et quelques Disciples indépendants.

Toutefois, un point attire mon attention : le nombre de générations est exactement identique entre les trois seeds pour chaque volume.

Cette régularité mérite une investigation. Il faut vérifier si elle résulte des conditions scientifiques, des mécanismes de recrutement ou de la configuration de l'horizon expérimental.

Une succession de 24 générations ne constitue pas, à elle seule, une preuve de développement scientifique de qualité.

## **5.2. Patrimoine et Tradition**

| Observations | Artefacts | Entrées du livre sacré | Entrées de Tradition avec supports | Utilisations d'artefacts |
| ------------ | --------- | ---------------------- | ---------------------------------- | ------------------------ |
| 1 000        | 6         | 108–111                | 12                                 | 21–23                    |
| 3 000        | 6–8       | 243–270                | 32                                 | 45–66                    |
| 5 000        | 8–10      | 300–307                | 52                                 | 64–71                    |

Les compteurs ne montrent pas seulement la production d'artefacts. Ils enregistrent aussi des utilisations ultérieures.

C'est une différence importante avec les premières expérimentations WRN, dans lesquelles certains patrimoines existaient sans être effectivement réutilisés.

Il reste à identifier le contenu transmis, les transformations apportées par les Disciples et la contribution de ces héritages aux performances.

# **6. Analyse des huit objets fondamentaux**

J'ai agrégé les données de `tl_effects.json` sur les 18 exécutions ST des expériences E1 et E2.

## **6.1. Activité scientifique enregistrée**

| Objet            | Instances | Acquisitions | Transmissions | Utilisations |
| ---------------- | --------- | ------------ | ------------- | ------------ |
| Message          | 6 742     | 3 240        | 19 631        | 6 824        |
| Principes        | 216       | 0            | 10 092        | 2 598        |
| Valeurs          | 467       | 467          | 0             | 0            |
| Vertus           | 47        | 47           | 0             | 0            |
| Capacités        | 1 176     | 1 176        | 0             | 0            |
| Compétences      | 984       | 984          | 0             | 0            |
| Pratique         | 2 383     | 0            | 607           | 3 347        |
| Expérience vécue | 4 421     | 4 421        | 0             | 0            |

Ces nombres sont des agrégats des compteurs d'audit, et non des décomptes d'objets globalement uniques.

Un zéro dans une colonne ne signifie pas nécessairement qu'un objet n'a joué aucun rôle. Il signifie que l'audit n'a enregistré aucun événement dans cette catégorie particulière.

## **6.2. Transformations et examens**

| Objet            | Transformations | Examens |
| ---------------- | --------------- | ------- |
| Message          | 252             | 0       |
| Principes        | 0               | 0       |
| Valeurs          | 280             | 0       |
| Vertus           | 0               | 0       |
| Capacités        | 0               | 7 567   |
| Compétences      | 0               | 0       |
| Pratique         | 1 398           | 0       |
| Expérience vécue | 1 056           | 0       |

Les Pratiques, les Messages, les Valeurs et les Expériences vécues présentent des transformations enregistrées.

Les Capacités font l'objet de nombreux examens.

## **6.3. Les objets ont-ils réellement influencé les apprentissages ?**

C'est la question essentielle.

Message

4 224 / 4 448

Principes

1 299 / 1 299

Pratique

0 / 3 347

Compétences

0 / 138

Capacités

0 / 105

Vertus

0 / 18

Expérience vécue

0 / 1

Valeurs

0 / 0

Témoins explicitement marqués operative=true parmi les témoins d'effet enregistrés. Les catégories de témoins ne sont pas toutes équivalentes.

Les Messages et les Principes disposent de nombreux témoins d'effets opérants.

Pour les autres objets, les preuves sont différentes ou insuffisamment instrumentées. Par exemple, une Pratique effectivement réalisée ne reçoit pas nécessairement le même marquage qu'un Principe ayant modifié une opération numérique.

### **Interprétation par objet**

| Objet            | Constat actuel                                                 |
| ---------------- | -------------------------------------------------------------- |
| Message          | Transmission et consommation effective largement enregistrées  |
| Principes        | Nombreux raccordements opérants aux activités                  |
| Valeurs          | Acquisitions et transformations, effets directs à approfondir  |
| Vertus           | Présence constatée, preuves opérantes insuffisantes            |
| Capacités        | Nombreux examens et acquisitions                               |
| Compétences      | Acquisitions et relations enregistrées                         |
| Pratique         | Réalisations, transmissions et transformations nombreuses      |
| Expérience vécue | Acquisitions et transformations, influence ultérieure à tracer |

Il serait donc incorrect de dire que les huit objets ont tous démontré expérimentalement leur contribution à l'amélioration des performances.

Mais il serait également incorrect de réduire notre système à une simple structure déclarative : certains raccordements sont effectivement opérants.

# **7. Les Pratiques et les trajectoires d'apprentissage**

## **7.1. Évolution des activités ST**

| Observations | Activités enregistrées par exécution |
| ------------ | ------------------------------------ |
| 1 000        | 111                                  |
| 3 000        | 232–257                              |
| 5 000        | 268–273                              |

À 5 000 observations, les activités comprennent notamment, selon la seed :

- 89 à 92 activités mobilisant CNN.
- 100 à 102 activités mobilisant MLP.
- 35 à 39 compositions.
- Des activités mobilisant KNN, Decision Tree et Random Forest.

Ces activités ne correspondent pas toutes à des entraînements indépendants.

Le système ne s'est donc pas contenté d'entraîner un seul modèle. Il a mobilisé plusieurs moyens et configurations.

## **7.2. Configurations des meilleurs CNN**

| Observations | Seed 0         | Seed 1          | Seed 2         |
| ------------ | -------------- | --------------- | -------------- |
| 1 000        | CNN, 5 époques | MLP, 5 époques  | CNN, 5 époques |
| 3 000        | CNN, 4 époques | CNN, 10 époques | CNN, 4 époques |
| 5 000        | CNN, 4 époques | CNN, 5 époques  | CNN, 8 époques |

Tous les CNN sélectionnés utilisent une configuration augmentée et une représentation en pixels.

Le nombre d'époques indiqué est celui de la configuration sélectionnée, pas nécessairement le nombre total d'époques ayant contribué à sa formation.

Cette observation est intéressante pour notre future expérimentation WRN : nous ne devons pas imposer une durée identique à toutes les réalisations des Pratiques.

# **8. Passages développeur**

Les décisions enregistrées côté ST montrent notamment deux formes d'intervention :

| Expérience | Collaboration | Mobilisation |
| ---------- | ------------- | ------------ |
| E1 – 1 000 | 5             | 4            |
| E1 – 3 000 | 3             | 6            |
| E1 – 5 000 | 6             | 3            |
| E2         | 13            | 3            |
| **Total**  | **27**        | **16**       |

Un exemple concret apparaît dans E1, à 1 000 observations, seed 0.

Le premier passage développeur décide d'examiner collectivement des difficultés de classification complémentaires. Il mobilise deux activités antérieures, constitue une Cohorte, crée un Message et désigne un participant pour poursuivre l'investigation.

Ce n'est donc pas simplement un redémarrage de l'entraînement.

Cependant, les décisions sont automatisées dans cette campagne. Nous devons encore examiner leur pertinence, leurs conséquences et les raisons pour lesquelles elles produisent certaines structures de filiation.

# **9. Ce que nous avons appris scientifiquement**

| Hypothèse                                                                   | Résultat actuel |
| --------------------------------------------------------------------------- | --------------- |
| TL peut fonctionner avec plusieurs familles de modèles                      | Observé         |
| TL peut développer plusieurs générations                                    | Observé         |
| Des Cohortes peuvent être constituées                                       | Observé         |
| Les acquis peuvent être transmis et réutilisés                              | Observé         |
| Certains objets peuvent modifier les opérations numériques                  | Observé         |
| TL peut obtenir de meilleures performances à observations originales égales | Observé dans E1 |
| TL peut atteindre une cible avec peu d'observations                         | Observé dans E2 |
| TL améliore systématiquement la robustesse                                  | Non démontré    |
| TL est computationnellement plus économique                                 | Non démontré    |
| Les huit objets contribuent individuellement aux gains                      | Non démontré    |
| TL généralise mieux sur un test indépendant                                 | Non évalué      |
| L'avantage provient spécifiquement de l'organisation TL                     | Reste à isoler  |

# **10. Conséquences pour la suite de nos travaux**

Je ne pense pas que nous devions abandonner cette expérimentation ni recommencer les packages.

Elle nous apporte des résultats utiles et révèle les améliorations nécessaires.

**La priorité scientifique est maintenant de tester les explications concurrentes des gains.** Pour cela, quatre chantiers se dégagent.

## **1**

**Renforcer les stratégies de référence**

Vérifier pourquoi S0 et SI effectuent seulement 6 et 13 entraînements, et pourquoi SI reste à 1 000 observations dans E2.

## **2**

**Disséquer les trajectoires TL**

Reconstituer les activités, les acquisitions, les transmissions, les configurations et les filiations qui conduisent aux meilleurs modèles.

## **3**

**Poursuivre l'expérimentation WRN**

Disposer de moyens computationnels plus performants et observer comment TL les mobilise, sans imposer la stratégie de l'auteur conventionnel.

## **4**

**Établir une preuve expérimentale plus forte**

Évaluation indépendante, comparaison computationnelle, études d'ablation et répétitions permettant d'isoler les contributions propres à TL.

# **11. Bilan de V6.9**

Meilleure accuracy observée

# **89,0 %**

ST, 5 000 observations

Gain moyen ST/S0 à 5 000

# **+3,57 pts**

Première cible de 86 % atteinte

# **3 000**

Observations originales, trois seeds ST

Générations observées

# **24**

Dans les systèmes E1 à 5 000 observations

Nous avons désormais une expérimentation qui montre davantage que la faisabilité informatique de Tradition Learning. Elle présente des trajectoires d'apprentissage différentes, des développements intergénérationnels, des transmissions opérantes et des gains de performance mesurables.

**Mais nous n'avons pas encore démontré que TL est intrinsèquement supérieur aux autres stratégies à ressources computationnelles comparables.**

Cette première analyse groupée repose sur les tableaux expérimentaux, les synthèses individuelles, les audits des objets et les décisions développeur effectivement consultés. Elle ne constitue pas encore une reconstitution exhaustive de chaque activité ni une vérification des poids des modèles exclus de l'archive.

Le prochain approfondissement le plus instructif sera de reconstituer les trajectoires qui ont conduit les systèmes TL aux performances de 88–89 %, afin de comprendre ce qui s'est réellement passé entre le premier Disciple et les dernières générations.

---

# **Analyse approfondie de Tradition Learning — Ce qui s'est réellement passé**

En revenant dans les journaux individuels, j'ai découvert quelque chose de plus intéressant que les scores finaux : **le meilleur modèle n'est pas simplement le produit de la dernière génération. Il résulte d'une combinaison d'exploration, de contributions antérieures, de réutilisation de ressources et de continuation individuelle.**

Mais j'ai également découvert des anomalies dans la dynamique intergénérationnelle qui méritent notre attention.

Je prends notamment le système E1 à 5 000 observations, seed 2, qui a atteint 89 % d'accuracy. Il constitue un cas particulièrement riche, avec 273 activités enregistrées, 24 générations et plusieurs contributions réutilisées.

# **1. Revenons à la naissance du système**

## **1.1. Les trois stratégies partent-elles réellement du même niveau ?**

Dans cette exécution, les premiers résultats sont les suivants :

| Modèle initial | S0     | ST     |
| -------------- | ------ | ------ |
| Decision Tree  | 77,7 % | 77,7 % |
| KNN            | 79,6 % | 79,6 % |
| Random Forest  | 83,7 % | 83,7 % |

Les trois résultats initiaux sont exactement identiques.

Cela constitue un point favorable pour notre protocole : le système TL ne commence pas avec des modèles initialement plus performants.

La divergence intervient ensuite dans la manière d'exploiter les moyens disponibles.

## **1.2. Ce que fait la stratégie conventionnelle**

Voici l'intégralité de sa trajectoire enregistrée dans cette exécution.

| Activité | Modèle        | Accuracy   |
| -------- | ------------- | ---------- |
| 1        | Decision Tree | 77,7 %     |
| 2        | KNN           | 79,6 %     |
| 3        | Random Forest | 83,7 %     |
| 4        | Random Forest | 84,4 %     |
| 5        | Random Forest | **84,8 %** |
| 6        | Random Forest | 81,6 %     |
| 7        | Composition   | 82,7 %     |

S0 privilégie rapidement Random Forest, qui domine les modèles initiaux. Elle explore ensuite plusieurs possibilités autour de cette famille et s'arrête.

**Elle n'entraîne aucun MLP ni CNN dans cette exécution.**

Ces modèles étaient disponibles, mais n'ont pas été effectivement explorés.

Ce n'est donc pas une preuve que les CNN conventionnels seraient incapables d'atteindre 89 %. C'est le mécanisme d'exploration de notre stratégie S0 qui n'a pas découvert cette possibilité.

## **1.3. Ce que fait la stratégie informée**



SI explore davantage de possibilités.

Elle mobilise effectivement deux MLP et un CNN. Cependant, les trois entraînements neuronaux sont configurés avec seulement deux époques.

Son CNN atteint déjà 85,2 %, mais il ne fait pas l'objet d'un approfondissement enregistré.

Le meilleur résultat demeure un Random Forest à 85,9 %.

Nous découvrons donc une différence essentielle entre les stratégies : **leur manière de décider quelles pistes méritent d'être approfondies.**

# **2. Comment TL passe de 79,6 % à 89 %**

Voici les records successifs enregistrés dans la liste des activités du système ST.

### **Progression du meilleur résultat disponible**

Records cumulés dans l'ordre des activités enregistrées, qui n'est pas nécessairement l'ordre chronologique strict en présence de parallélisme.

| Activité | Modèle        | Résultat   | Particularité      |
| -------- | ------------- | ---------- | ------------------ |
| 1        | KNN           | 79,6 %     | Pixels             |
| 3        | Random Forest | 83,7 %     | Pixels             |
| 9        | Random Forest | 85,3 %     | Géométrie          |
| 42       | MLP           | 85,4 %     | Continuation       |
| 47       | Random Forest | 85,6 %     | Augmentation       |
| 63       | CNN           | 86,5 %     | Augmentation       |
| 73       | CNN           | 86,9 %     | Continuation       |
| 89       | CNN           | 87,6 %     | Continuation       |
| 128      | CNN           | 88,3 %     | Nouvelle formation |
| 139      | CNN           | **89,0 %** | Continuation       |

La trajectoire montre trois phénomènes distincts :

- L'exploration de représentations différentes, notamment la géométrie.
- Le passage progressif des modèles classiques vers les modèles neuronaux.
- La continuation de certains apprentissages prometteurs.

Ce dernier mécanisme est particulièrement important. Le système ne se contente pas de multiplier les nouveaux modèles : il approfondit aussi certaines formations existantes.

# **3. La découverte la plus intéressante : un modèle médiocre peut produire une contribution utile**

J'ai remonté la provenance de l'artefact utilisé par le CNN sélectionné à 89 %.

Cet artefact porte l'identifiant `cd167da7-a165-4fac-ab74-1227123c88aa`.

Son origine est surprenante : **il provient d'un Decision Tree qui n'a obtenu que 77,6 % d'accuracy.**

Il a été produit par D3, un Disciple de première génération, lors de l'activité 25.

Relations de provenance et de réutilisation retrouvées dans le manifeste du patrimoine et les journaux des activités. Les générations intermédiaires ne sont pas toutes représentées.

Le manifeste indique que cette contribution contient des observations dérivées admises pour l'apprentissage, au format `c002-derived-npz`.

Elle est associée à une activité utilisant les invariances de translation et d'illumination.

### **Étendue de sa réutilisation**

Activités utilisant cet artefact

# **53**

Sur les 273 activités enregistrées

Générations utilisatrices

# **23**

Sur les 24 générations

Cela révèle une distinction fondamentale pour notre théorie.

La qualité d'une contribution n'est pas nécessairement égale à la performance du modèle qui l'a produite.

Un Disciple peut obtenir un résultat relativement faible dans la résolution du Problème, tout en produisant un contenu utile aux activités d'autres Disciples.

Dans notre cas, la contribution issue d'un Decision Tree est réutilisée par des activités neuronales.

**Ce n'est pas un transfert des poids du Decision Tree vers le CNN.** C'est la réutilisation d'un artefact produit au cours d'une activité antérieure.

Cette observation est compatible avec notre conception de la Tradition comme héritage vivant, distinct d'un modèle ou de ses paramètres.

Cependant, il faudrait comparer le même CNN avec et sans cet artefact pour mesurer sa contribution propre aux 89 %.

# **4. Anatomie exacte du meilleur apprentissage**

Deux activités distinctes atteignent 89 % dans ce système. Celle finalement sélectionnée appartient à la génération G21.

J'ai remonté la chaîne de continuation de son modèle.

Activité 134 — G21

**Formation initiale du CNN**

# **88,2 %**

8 époques, 5 000 observations originales, pixels, augmentation, translation et illumination.

Activité 145 — Même Disciple

**Continuation du modèle précédent**

# **89,0 %**

8 époques supplémentaires, même configuration déclarée, même artefact réutilisé.

Le journal de provenance du second modèle référence explicitement le premier comme support.

| Caractéristique                   | Configuration sélectionnée |
| --------------------------------- | -------------------------- |
| Famille                           | CNN                        |
| Observations originales           | 5 000                      |
| Représentation                    | Pixels                     |
| Taille déclarée                   | 32                         |
| Augmentation                      | Activée                    |
| Invariances                       | Translation, illumination  |
| Profil                            | Reference                  |
| PCA                               | Désactivée                 |
| Poids d'apprentissage informé     | 0                          |
| Époques cumulées sur cette chaîne | 16 configurées             |
| Accuracy                          | 89,0 %                     |
| F1 macro                          | 88,96 %                    |
| Robustesse                        | 83,57 %                    |

Cette chaîne nous permet de distinguer deux mécanismes qui étaient auparavant mélangés :

- **L'héritage entre générations**, à travers les contenus et ressources réutilisés.
- **La continuation individuelle**, à travers l'approfondissement du même modèle par le même Disciple.

Les deux interviennent ici, mais ils ne sont pas équivalents.

Il est également remarquable que `informed_weight` soit nul. Le meilleur résultat ne repose donc pas sur une pondération non nulle du mécanisme informé associé à ce paramètre.

# **5. Que faisaient les objets fondamentaux pendant cette activité ?**

J'ai retrouvé les témoins d'effets associés précisément à l'activité sélectionnée.

| Objet            | Trace constatée                                     |
| ---------------- | --------------------------------------------------- |
| Message          | Deux raccordements numériques consommés             |
| Principes        | Un raccordement numérique consommé                  |
| Capacités        | Une décision de mobilisation effectivement réalisée |
| Pratique         | Réalisation terminée                                |
| Valeurs          | Aucun témoin direct pour cette activité             |
| Vertus           | Aucun témoin direct                                 |
| Compétences      | Aucun témoin direct                                 |
| Expérience vécue | Aucun témoin direct                                 |

La trace de mobilisation d'une Capacité est particulièrement instructive.

Le système disposait initialement d'une proposition d'activité différente de celle finalement réalisée.

| Paramètre       | Proposition initiale | Réalisation sélectionnée  |
| --------------- | -------------------- | ------------------------- |
| Modèle          | CNN                  | CNN                       |
| Augmentation    | Non                  | Oui                       |
| Classes ciblées | 2 et 4               | Toutes                    |
| Continuation    | Non                  | Oui                       |
| Époques         | 2                    | 8                         |
| Invariances     | Aucune               | Translation, illumination |

Les classes 2 et 4 correspondent à Pullover et Coat, deux catégories particulièrement proches selon notre étude exploratoire initiale.

Le témoin indique que la décision sélectionnée a effectivement été réalisée (`decision_realized: true`).

En revanche, il est marqué `operative: false` par l'audit. Nous avons donc une preuve de réalisation de la décision, mais pas une preuve instrumentée que la Capacité, prise isolément, a causé l'amélioration numérique.

C'est une piste scientifique plus intéressante qu'un simple comptage des Capacités acquises : nous pouvons commencer à étudier **comment les acquis interviennent dans l'orientation des activités**.

# **6. Qu'est-ce qui a réellement été transmis ?**

Nous pouvons aller au-delà des identifiants des objets. J'ai retrouvé le contenu des trois objets consommés par le meilleur CNN dans les inspections développeur.

## **6.1. Le Principe d'identité**

Le Principe utilisé est `Identity`.

Il contient les familles de transformations suivantes :

| Famille      | Signification computationnelle dans ce cas |
| ------------ | ------------------------------------------ |
| Chromatique  | Variations chromatiques                    |
| Translation  | Déplacements spatiaux                      |
| Échelle      | Variations de dimensions                   |
| Orientation  | Variations d'orientation                   |
| Arrière-plan | Variations du fond                         |
| Illumination | Variations lumineuses                      |

Il s'agit du contenu particulier donné à ce Principe dans la campagne, et non d'une définition générale du Principe d'identité dans TL.

Le meilleur CNN ne mobilise que deux de ces familles : translation et illumination.

## **6.2. Le premier Message**

Il concerne les observations mises à disposition :

```json
{
  "training_size": 5000,
  "focus": []
}
```

Il référence également les dix Messages de classes et l'empreinte du dataset.

Ce Message appartient aux connaissances initialement disponibles et transmises aux participants.

## **6.3. Le deuxième Message**

Celui-ci est beaucoup plus intéressant. Il a été produit au cours d'une activité du système.

Son contenu est une recette de dérivation admise :

```json
{
  "kind": "admitted_derivation_recipe",
  "families": [
    "illumination",
    "translation"
  ],
  "parameters": {
    "illumination": [0.85],
    "translation": [[0, 1], [0, -1]]
  },
  "protocol": "bounded-raster-v1"
}
```

Il référence également l'artefact produit par D3.

Concrètement, le contenu transmis permet de disposer de transformations lumineuses et de translations d'un pixel dans deux directions opposées.

Nous avons donc une chaîne de provenance relativement complète.

**Principe d'identité**

Connaissance initialement disponible

**Réalisation d'une Pratique par D3**

Decision Tree, observations transformées

**Message**

Recette de dérivation admise

**Artefact**

Observations dérivées

**Transmission et réutilisation**

Plusieurs Disciples et générations

**Nouvelle réalisation de Pratique**

CNN, G21, puis continuation individuelle

# **89 %**

Ce que nous observons ici est plus riche qu'une simple transmission de données brutes : il existe aussi un contenu décrivant comment certaines observations peuvent être dérivées et réutilisées.

En revanche, les transformations elles-mêmes sont classiques et préexistantes. Nous ne pouvons pas prétendre que le système a inventé la translation ou découvert indépendamment le Principe d'identité.

L'intérêt potentiel réside dans leur organisation, leur admission, leur transmission et leur mobilisation ultérieure.

# **7. Les générations : une découverte accompagnée d'une anomalie**

J'ai calculé la meilleure performance obtenue par chaque génération du système étudié.



## **7.1. La progression n'est pas monotone**

Une génération ultérieure n'est pas nécessairement meilleure que la précédente.

G2 atteint 88,3 %, G3 seulement 86,4 %, et G5 descend à 85,6 %. G20 et G21 atteignent ensuite 89 %.

Ce comportement n'est pas en soi une anomalie scientifique. Une génération peut explorer de nouvelles possibilités sans immédiatement améliorer la performance globale.

De plus, les générations représentent une filiation et non des niveaux synchronisés d'entraînement. Le graphique ne doit donc pas être interprété comme une courbe temporelle classique.

## **7.2. La première génération était déjà très performante**

Ce constat est encore plus important lorsqu'on examine les trois seeds à 5 000 observations.

| Seed    | Meilleur résultat G1 | Meilleur résultat global | Génération sélectionnée | Gain     |
| ------- | -------------------- | ------------------------ | ----------------------- | -------- |
| 0       | 87,9 %               | 88,9 %                   | G12                     | +1,0 pt  |
| 1       | 87,5 %               | 87,9 %                   | G11                     | +0,4 pt  |
| 2       | 88,2 %               | 89,0 %                   | G21                     | +0,8 pt  |
| Moyenne | 87,87 %              | 88,60 %                  | —                       | +0,73 pt |

Cela change notre interprétation initiale.

L'avantage de TL sur S0 n'est pas entièrement attribuable aux générations successives. Une part importante existe déjà dans les activités des Disciples de première génération.

Les générations ultérieures améliorent encore le meilleur résultat disponible, mais dans une proportion plus faible.

Attention cependant : ces performances de G1 sont calculées sur l'ensemble de la vie du système. Certains Disciples initiaux poursuivent leurs activités alors que des générations ultérieures existent déjà. Ce tableau ne mesure donc pas l'effet causal isolé de l'héritage intergénérationnel.

## **7.3. Régularité du recrutement dans le prototype naïf**

Dans le système étudié, les trois Disciples initiaux appartiennent à G1. Ensuite, chaque génération supplémentaire ne contient qu'un seul nouveau Disciple.

La branche descendante provient de D2.

Structure simplifiée de la branche de recrutement, sans représentation des relations de collaboration.

Le recrutement est une réalisation expérimentale simplifiée, non une validation des conditions scientifiques de TL. Nous devons examiner les décisions de recrutement et les alternatives disponibles.

La plupart des générations intermédiaires réalisent exactement dix activités. Les trois seeds à 5 000 observations aboutissent toutes à 24 générations.

Cette régularité suggère que les paramètres d'organisation et les mécanismes automatiques de recrutement jouent un rôle important.

Le risque est que le système reproduise une succession de nouveaux Disciples là où une continuation, une collaboration ou une nouvelle orientation d'un Disciple existant aurait été suffisante.

Cette hypothèse concerne le prototype naïf. Elle doit être vérifiée dans le code et confrontée aux contrats scientifiques avant toute conclusion sur TL.

# **8. Le patrimoine est-il aussi riche que ses compteurs le suggèrent ?**

Une autre découverte importante concerne les artefacts.

Le système étudié déclare dix artefacts dans son patrimoine. J'ai comparé leurs empreintes numériques.

Artefacts déclarés

# **10**

Contenus binaires distincts

# **3**

Occurrences supplémentaires

# **7**

| Empreinte du contenu | Nombre d'artefacts |
| -------------------- | ------------------ |
| `9b56c2154d…`        | 5                  |
| `4ebb751778…`        | 4                  |
| `fde6f7e096…`        | 1                  |

Cela signifie que plusieurs contributions référencent des contenus binaires identiques.

Ce n'est pas nécessairement une erreur : deux contributions peuvent avoir des provenances, des auteurs et des circonstances différentes tout en portant sur un même contenu.

Mais il ne faut pas confondre :

- Le nombre de contributions.
- Le nombre d'artefacts enregistrés.
- La diversité réelle des contenus.
- L'enrichissement scientifique de la Tradition.

Cette distinction pourrait également nous permettre d'améliorer l'efficacité du stockage et de la réutilisation, sans perdre les provenances scientifiques.

## **8.1. Répétition des configurations**

Sur les 273 activités enregistrées, j'ai identifié 241 configurations `Trial` distinctes.

Certaines configurations MLP, CNN et KNN apparaissent trois fois.

Cela ne prouve pas que les apprentissages correspondants sont identiques : les participants, acquis, artefacts, états initiaux et conditions d'exécution peuvent différer.

Mais nous disposons désormais d'un moyen de rechercher les répétitions computationnelles inutiles.

# **9. La collaboration et la composition ont-elles été utiles ?**

Dans le système étudié, 36 compositions ont fait l'objet d'un examen.

# **33 / 36**

compositions meilleures que leur meilleur constituant individuel

Par exemple, une composition réunissant un KNN à 79,6 % et un Decision Tree à 77,7 % atteint 79,9 %.

La composition peut donc améliorer localement les performances des modèles mobilisés.

La meilleure composition numérique examinée dans cette exécution atteint 82,7 %. Ce résultat caractérise les réalisations de composition du prototype, pas la composition au sens général de TL.

Elle ne constitue pas le modèle sélectionné. La théorie ne prescrit pas que la solution finale soit un ensemble de modèles ; une composition de prédicteurs et la validation croisée sont par ailleurs deux techniques distinctes.

Ce résultat est instructif : une possibilité peut être utile dans certaines circonstances sans être globalement optimale. Le système doit pouvoir la mobiliser ou l'écarter selon le contexte.

# **10. Où sont passées les ressources computationnelles ?**

Pour cette seule exécution ST à 5 000 observations, seed 2, le registre indique :

| Ressource                            | Quantité  |
| ------------------------------------ | --------- |
| Observations originales distinctes   | 5 000     |
| Lectures originales cumulées         | 8 274 457 |
| Observations dérivées générées       | 96 628    |
| Utilisations d'observations dérivées | 3 679 308 |
| Lectures de validation               | 1 162 707 |
| Lectures d'artefacts                 | 897 986   |
| Entraînements                        | 262       |
| Activités évaluées enregistrées      | 273       |
| Opérations de session terminées      | 298       |
| Stockage comptabilisé                | 806 Mo    |

Les 96 628 observations dérivées générées donnent lieu à environ 38 fois plus d'utilisations cumulées.

Cela montre l'importance de la réutilisation, mais aussi le volume de calcul engagé à partir d'un petit ensemble d'observations originales.

Le journal indique également quatre threads de formation et 258 paires d'entraînements dont les durées se chevauchent. Un parallélisme existe donc effectivement, mais nous ne disposons pas de mesures permettant d'attribuer précisément les calculs aux deux GPU.

**Une question scientifique importante apparaît : TL peut-il substituer une partie du coût d'acquisition des données par un travail computationnel organisé autour des connaissances et des acquis ?**

C'est une hypothèse intéressante pour l'IA frugale, notamment lorsque l'acquisition de nouvelles observations est plus coûteuse que leur exploitation computationnelle.

Notre expérimentation actuelle ne permet pas encore de déterminer le bilan économique ou énergétique de cette substitution.

# **11. Ce que cela nous apprend sur les huit objets fondamentaux**

Après cette investigation, je distinguerais trois niveaux de preuves.

| Objet            | Ce que nous avons constaté                                          | Ce qui reste à comprendre                  |
| ---------------- | ------------------------------------------------------------------- | ------------------------------------------ |
| Message          | Contenus initiaux et recettes produites, transmis et consommés      | Contribution propre aux gains              |
| Principes        | Identité raccordée aux transformations                              | Effet des autres Principes                 |
| Valeurs          | Acquisitions et transformations enregistrées                        | Influence sur les décisions                |
| Vertus           | Acquisitions enregistrées                                           | Manifestation effective dans les activités |
| Capacités        | Mobilisation associée à une modification de l'activité sélectionnée | Conditions et effets propres               |
| Compétences      | Acquisitions enregistrées                                           | Rôle dans l'autonomie et les réalisations  |
| Pratique         | Réalisations effectives, configurations et continuations            | Contribution respective des neuf Pratiques |
| Expérience vécue | Acquisitions et transformations enregistrées                        | Exploitation ultérieure dans les décisions |

Nous ne devons pas chercher à attribuer artificiellement une fraction des 89 % à chacun des huit objets.

Il faut comprendre leurs fonctions respectives, leurs relations et les mécanismes par lesquels ils participent au développement du Disciple et de la Tradition.

# **12. Les découvertes à retenir pour la prochaine expérimentation**

| Découverte                                                    | Conséquence                                                              |
| ------------------------------------------------------------- | ------------------------------------------------------------------------ |
| Un modèle peu performant peut produire une contribution utile | Ne pas éliminer les acquis uniquement selon l'accuracy du modèle         |
| Une contribution traverse différentes familles de modèles     | Permettre cette réutilisation avec WRN                                   |
| La continuation individuelle améliore certains résultats      | Ne pas réinitialiser systématiquement les apprentissages                 |
| G1 obtient déjà des performances élevées                      | Ne pas multiplier artificiellement les générations                       |
| Les contenus du patrimoine peuvent être redondants            | Identifier les contenus équivalents tout en conservant leurs provenances |
| Les compositions ne sont pas toujours optimales               | Les mobiliser selon le contexte                                          |
| S0 explore insuffisamment les CNN                             | Renforcer la référence expérimentale                                     |
| TL effectue beaucoup de calculs                               | Étudier l'efficacité de l'orientation et de la réutilisation             |

# **13. La véritable portée scientifique de cette campagne**

Je retiens particulièrement quatre phénomènes effectivement observés.

**Premièrement, la dissociation entre performance individuelle et réutilisation d'une contribution.** Un Disciple dont le modèle atteint 77,6 % peut produire un artefact réutilisé dans un apprentissage atteignant 89 %.

**Deuxièmement, la transmission entre moyens computationnels hétérogènes.** Le patrimoine peut soutenir des activités utilisant des familles de modèles différentes.

**Troisièmement, la coexistence de plusieurs formes de développement.** L'exploration individuelle, la continuation, la collaboration et l'héritage intergénérationnel interviennent dans un même système.

**Quatrièmement, l'exploitation intensive d'un ensemble limité d'observations originales.** Les 5 000 observations alimentent un ensemble beaucoup plus vaste d'activités, de transformations et de réutilisations.

Ces phénomènes constituent des pistes expérimentales sérieuses pour Tradition Learning. Ils ne sont pas encore une démonstration de sa supériorité intrinsèque, ni de la nouveauté de chacun des mécanismes computationnels pris isolément.

Cette analyse approfondie repose sur la lecture effective des fichiers `summary.json`, `developer_reviews.json`, `plan.json`, `runs.csv` et du manifeste du patrimoine. J'ai choisi le système E1 à 5 000 observations, seed 2, comme étude de cas détaillée, avec une vérification complémentaire des trois seeds pour les performances intergénérationnelles.

Les fichiers binaires exclus de l'archive n'ont pas été examinés, aucun nouvel entraînement n'a été réalisé et aucune modification n'a été apportée aux packages.

**Nous avons maintenant une meilleure idée de ce que nous devons chercher dans TL : non seulement la meilleure solution, mais aussi la manière dont des contenus utiles apparaissent, circulent, se combinent et contribuent à des apprentissages ultérieurs.**

## Référence de l'exécution

Notebook Kaggle : https://www.kaggle.com/code/gilbra/tl002-v69-gpu/
