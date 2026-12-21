# Campagne 002 — raccordement opérationnel P1–P6 (21 décembre 2026)

## Utilisation

Le dossier de données est celui de l'archive S03, avec son manifest et son NPZ
inchangés. Le moteur générique est tl-experimental 0.1.1. Les adaptateurs
de campagne restent distincts du moteur ; aucune modification de tllib-specs.

Installer la wheel et les dépendances historiques (NumPy, SciPy, scikit-learn,
PyTorch pour MLP/CNN ; psutil si Windows et absence de resource). Python ≥3.10
pour la bibliothèque, selon compatibilité des dépendances natives.

Depuis le dossier qui contient experiments/ et data/ (ou depuis
naive_implementation en passant le chemin du dossier extrait) :

```bash
python -m experiments.campaign_002.campaign --root . --output tl_cpu_01 --sizes 1000 3000 5000 --kinds tree knn forest mlp cnn --cycles 12 --max-runs 4
python -m experiments.campaign_002.campaign --root . --output tl_cpu_01 --resume
python -m experiments.campaign_002.informed --root . --output informed_cpu_01 --sizes 1000 3000 5000 --kinds tree knn forest mlp cnn --cycles 12 --max-runs 4
python -m experiments.campaign_002.informed --root . --output informed_cpu_01 --resume
```

Le notebook de raccordement expose également Plan et ResourceBudget avec
réglages explicites. Les sorties doivent être nouvelles, distinctes de
conventional_s01. La reprise utilise les chemins absolus de la session ;
ne pas déplacer une session entre deux ordinateurs sans migration explicite.
Ne charger que les checkpoints et modèles locaux de confiance. L'intégrité
des productions locales est vérifiée avant composition.

## Raccordements

- P1 : M0, D0, Mission, Message de sélection référencé (révision des données,
  IDs originaux), trois Principes initiaux conditionnels et Pratique.
- P2 : les Classifier, Preprocessing et Ensemble de S03 sont réutilisés,
  avec exécution NumPy/SciPy/scikit-learn/PyTorch. PyTorch est optionnel pour
  les parcours sans réseaux neuronaux. Le dépôt d'apprentissage ne charge
  pas les tableaux de test et refuse final_test().
- P3 : ObjectBinding résout le Message et le Principe utilisés. Les translations
  sont admises uniquement sans perte de premier plan ; toute tentative est
  journalisée avec parent, opération, décalage, issue et temps. Les autres
  Principes sont représentés ou candidats : aucune transformation non examinée
  n'est activée. Couleur réelle, échelle, orientation, éclairage, fond,
  topologie et similitude demandent des protocoles supplémentaires.
- P4 : les activités séquentielles utilisent Work/Session ; la composition
  effective des deux modèles locaux les mieux classés est examinée.
  Les deux ablations (un constituant retiré) sont comparées via les résultats
  individuels déjà mesurés dans le même protocole. Le meilleur individuel
  reste sélectionnable ; aucune supériorité de composition présumée.
- P5 : M0 transmet une observation de sensibilité aux translations ; D0 peut
  la consulter. Les propositions non retenues ne sont pas enregistrées comme
  révisions. Chaque Pratique effectivement choisie possède une lignée.
- P6 : examen de validation, induction de préférences à partir de dominance
  constatée, estimation des conséquences par arbre de régression interne,
  sélection des options inédites. Les orientations restent candidates ; aucun
  poids de préférence initial appris fictivement. Les seuils de capacités et
  compétences sont facultatifs et doivent être explicitement fournis.
  Les performances défavorables restent dans l'histoire. La composition
  n'est pas un exemple d'entraînement de coût nul pour l'expérience.

La constitution commence sans expérience importée ni modèle historique.
L'expérience est attribuée à D0, pas à un modèle ; une nouvelle famille
de modèles peut exploiter ses conséquences apprises. Les artefacts locaux
ne deviennent pas automatiquement une Tradition examinée. Ce parcours ne
réalise pas encore une campagne multigénérationnelle ni l'examen collectif
des contributions ; la vertu n'est pas forcée.

## Comparaison et coûts

Le comparateur informé B dispose des mêmes sélections, transformations,
familles natives, validation, catalogue, induction de préférences et
prédiction de conséquences. Il n'instancie aucun système TL. S03 est conservée
comme référence historique informée (augmentation et continuation), non
comme observations seules. Le parcours B et le parcours C partagent les
mêmes deux transformations de validation. Chaque score transformé utilise
uniquement les images admissibles ; couverture et précision sont rapportées.
La robustesse est le minimum des deux précisions conditionnelles.

Le ledger mesure les opérations, CPU du processus, temps actif, pic RSS,
nombre de fit, lectures et présentations logiques, productions et usages
dérivés, lectures de validation, références sélectionnées et scans de labels.
Les coûts de politique interne sont mesurés séparément. Les temps complets
d'invocation incluent notamment la sauvegarde de Session. Les compteurs
d'accès internes aux estimateurs natifs ne sont pas interceptés. Le budget
est coopératif aux frontières, pas une limite OS ni une garantie de
préemption ; une interruption non réconciliée n'est pas rejouée. Le coût de
composition est marginal, et ses originaux hérités sont comptés par union
des identifiants des constituants.

## Contrôle effectué

Sur Fashion-MNIST réel : plan réduit de 100/200 références, tree/knn/forest
disponibles, 5 activités dont 4 fit et une composition, reprise après deux
activités dans un autre processus, 100 originaux distincts effectivement
utilisés. Les deux stratégies ont sélectionné KNN pixels : précision 64,1 %,
F1 macro 63,47 %, robustesse conditionnelle 51,13 %. La composition donne
58,4 %, soit -5,7 points face au meilleur constituant. Aucun avantage TL
de performance n'est établi par cet essai. Seuils .45/.40 de la sonde
uniquement, pas de seuil scientifique. Voir les journaux de livraison.
Le test officiel 10 000 reste réservé. Les modèles neuronaux, les campagnes
GPU, les répétitions et le benchmark final ne sont pas exécutés ici.
