# Campagne TL002 — V7 : clôture expérimentale
25 décembre 2026 — TLC

## Périmètre et références
Continuation de V6.9, implémentation naïve, packages A 0.2.6 et B 0.2.12.post1 inchangés. [Analyse V6.9](TL002_V69_Analyses.md).
- [Notebook Kaggle V7 et sorties](https://www.kaggle.com/code/gilbra/tl002-v7-gpu/)
- [Notebook Kaggle V6.9](https://www.kaggle.com/code/gilbra/tl002-v69-gpu/)
- Archive source : TL002_V7_Analyse.zip (159 146 838 octets), extraction de 295 fichiers sur 4092, inventaire complet inclus ; poids exclus. Archive non déposée ici.
- Notebook local : TL_Campagne_002_V7 (1).ipynb. Copie Git non encore déposée.
- PDF et liens Google Docs : non encore déposés/vérifiés.

## Protocole et résultats
36 trajectoires : E1 27, E2 9. Quatre passages par stratégie, fenêtre de 24 activités, deux GPU T4. Fondation neuve, E3 et test indépendant non exécutés. Scores de validation uniquement. E2 reprend le dernier niveau V6.9 et ne constitue pas une nouvelle recherche du minimum de données.

| Observations E1 | S0 accuracy % | SI | ST | S0 robustesse % | SI | ST |
|---:|---:|---:|---:|---:|---:|---:|
|1000|83.77|83.23|83.17|69.35|70.95|70.82|
|3000|87.13|85.73|87.70|75.16|79.45|79.76|
|5000|87.73|87.83|88.77|76.77|81.08|82.65|

Gains moyens V6.9→V7 (points) : S0 3.30/3.17/2.70 ; SI 1.77/1.60/2.27 ; ST 0.47/0.30/0.17. E2 accuracy moyenne S0 85.43, SI 83.33, ST 88.03 ; cible 86 % ; résultats inchangés. ST atteint la cible pour trois seeds, sans démonstration de minimalité.

Lectures originales supplémentaires moyennes E1 (S0/SI/ST) : 405000/431815/2573149 ; 1215000/1295383/7286143 ; 2025000/2164061/13616988. CPU secondes : 115.214/146.334/163.682 ; 322.287/410.307/450.563 ; 543.402/689.799/739.573. Pas de coût GPU total établi. Même cardinalité d'observations distinctes E1, identité exacte des ensembles à vérifier.

## Mécanismes et limites
Les analyses conversationnelles antérieures rapportent 288 nouvelles activités ST, 154 MLP, 75 compositions, 43 CNN, 7 KNN, 7 RF, 2 arbres ; 22540 entrées d'époque MLP et 309 CNN en E1. Aucun WRN identifié dans ST. Neuf MLP configurés à 1000 époques, non marqués continued. 13 activités continued=True. Les compositions améliorent leur meilleur constituant dans 60/75 cas, gain moyen rapporté 2.07 points ; ce n'est pas une preuve de supériorité causale de TL.
48 interventions développeur ST : 27 collaborations, 21 mobilisations ; politique opts[0]. Fenêtre uniforme et horizon local fermé limitent l'exploration. Les douze systèmes conservent leur identité, sans nouveaux disciples, générations ou relais ; cohortes 17→35, artefacts 73→85, entrées intégrées 2562→2799. ST reste pending, S0/SI finished hérité. 55 nouvelles activités avec usage déclaré d'artefacts ; 343 témoins Message et 97 Principes, liaison numérique consommée. Les autres objets ne disposent pas de témoins directs dans ce filtre ; absence de preuve, non preuve d'absence. Conditions scientifiques non évaluées. Les résultats détaillés sont repris des analyses précédentes, sans nouveau réaudit de l'archive lors de ce dépôt.

## Positionnement scientifique
Motivation historique : expérience d'ophtalmologue virtuel à Kindu, décalage entre observations disponibles et population d'utilisation. Quatre problèmes fondateurs : surapprentissage, sous-apprentissage, biais, généralisation insuffisante. Ils ne se réduisent pas aux scores ni aux données seules. Question : à observations identiques, notamment limitées ou non représentatives, une autre organisation de l'apprentissage améliore-t-elle la fiabilité et l'efficience au-delà des conditions observées ?
TL n'est pas réductible à un algorithme ou une architecture ; statut stratégie/paradigme laissé ouvert. Six axes : acquisition, transformation, transmission, intégration, héritage, efficience. Aucun bénéfice présumé.
Cadre de travail proposé (non normatif) : évaluation intégrale du cycle de vie de l'apprentissage : I apprentissage, II généralisation, III exploitation des acquis, IV exploitation réelle. Appliquer à S0, SI, ST. Mesurer coûts d'acquisition, entraînement, inférence, maintenance, adaptation et interventions. Surcoût initial ST observé, économie en production hypothétique.
Conserver E1/E2/E3 ; tester indépendamment, construire corpus externe, mesurer biais par sous-population, robustesse, calibration, adaptation et réutilisation. Comptabiliser toutes les ressources informationnelles. Les références externes proches de 97 % sur Fashion-MNIST ne sont pas directement comparables sans protocole identique.
## Clôture
Campagne V7 terminée selon décision utilisateur ; questions scientifiques ouvertes. Aucun changement de théorie, packages ou branche principale. Ce dossier est une synthèse d'archivage, non une qualification exhaustive ni un rapport PDF complet.
