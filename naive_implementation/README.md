# Implémentation expérimentale TL

Prototype Python non normatif, indépendant du moteur C++20 de référence.
Périmètre expérimental P01 à P07 : constitution progressive, Pratiques et ressources, guidage et
apprentissages concurrents, conservation et examen explicite des productions,
collectifs, filiations, relais expérimentaux et continuation aux points sûrs.
La réception des artefacts utilise un cas simple de régression ; ni reconnaissance
scientifique ni communauté active ne sont attestées.

Depuis ce dossier :
```sh
python -m pip install -e '.[test]'
python -m pytest
python examples/foundation.py
python examples/regression_heritage.py
python examples/relay_cascade.py
python -m examples.continuation start experiment_01
python -m examples.continuation resume experiment_01
```

[Plan](docs/IMPLEMENTATION_PLAN.md) | [Conception](docs/TL_conception_experimentale.md) | [Artefacts (E04)](docs/E04_SCOPE.md) | [Relais et cohortes (E05)](docs/E05_SCOPE.md) | [Continuation (E06)](docs/E06_SCOPE.md)


## Reporting et moniteur expérimental

Installation optionnelle : `python -m pip install -e '.[visualization]'`.

```python
from tl_experimental.reporting import snapshot, export_report
export_report(snapshot(session), "reports")
```

Lancer depuis ce dossier :
```sh
streamlit run src/tl_experimental/monitor.py -- reports/report.json
```

Activer le journal avant exécution avec `session.system.observe_to("reports/events.jsonl")`, puis indiquer son chemin dans le moniteur. Utiliser un nouveau fichier après restauration. Le journal est diagnostique, non un mécanisme de récupération. Les temps CPU sont ceux des threads, pas une comptabilité exhaustive. Le JSON est publié atomiquement, pas l'ensemble des CSV.

## Continuité et restitution

`Session.inspect(root)` consulte un checkpoint sans désérialiser son état Python. `Session.load(root, trusted=True)` est réservé aux checkpoints de confiance. En présence de `execution.pending`, la reprise est bloquée. Après arrêt des autres processus et vérification des effets externes, utiliser `Session.reconcile(root, trusted=True, effects_checked=True, note="... ")`. La réconciliation repart du dernier checkpoint publié ; elle ne récupère pas les calculs non sauvegardés. Un verrou OS local non bloquant réserve le répertoire à un seul coordinateur pendant `run`, `save` et `reconcile`. Une instance ayant chargé un checkpoint remplacé doit être rechargée avant toute écriture. Le fichier permanent `coordinator.lock` ne doit pas être supprimé ; sa présence ne signifie pas qu’un processus travaille. Le verrou est libéré à la mort du processus, mais le marqueur d’interruption impose toujours la réconciliation. Les lectures du dernier checkpoint restent possibles.

`Tradition.verify()` inspecte les supports et dépendances déclarées. Les dépendances externes non résolues restent explicites. Les modes `internal` et `reuse` distinguent la disponibilité dans le système source et dans un autre système ; ils ne prouvent pas une filiation scientifique. La sauvegarde sérialise le checkpoint avant toute publication, puis publie le checkpoint (source de reprise) et le manifeste (projection). Le marqueur demeure en cas d’échec de publication ; la réconciliation régénère le manifeste à partir du dernier checkpoint publié. Ce protocole ne constitue pas une transaction multifichier et un lecteur direct du manifeste peut voir une version antérieure en cas de panne.

## Réception

P08 porte sur la qualité technique et les tests fonctionnels. Aucun résultat de benchmark ni bénéfice scientifique n'est revendiqué. Les tests de réception doivent être exécutés avant toute livraison.


## Réception des mécanismes opérants

`python -m examples.operating_heritage` (depuis ce dossier, avec l'extra
`test`) éprouve une régression affine avec un contenu transmis, des objets
produits par l'activité et un descendant apprenant sur des paires synthétiques
héritées. Le contrôle avec une contrainte erronée doit pouvoir dégrader le
résultat. Il s'agit d'une recette fonctionnelle et non d'un benchmark TL.

- `guide` sélectionne les contenus offerts par leurs identifiants dans
  `PracticeRequest.object_ids`. Une Pratique reçoit des copies des objets
  sélectionnés dans `tl_associated_contents`. La vue historique
  `tl_contents` contient seulement les objets sélectionnés ayant fait l'objet
  d'une transmission au Disciple. Le Disciple peut modifier sa sélection.
  Ces clés sont réservées au moteur : ne pas les injecter dans la configuration.
- Un adaptateur interprète explicitement le contenu utile à son domaine.
  Il peut retourner `tl_used_objects` (liste/tuple des IDs sélectionnés
  effectivement utilisés) et `tl_discoveries` (liste/tuple d'objets
  fondamentaux candidats issus de l'activité). Le moteur valide les déclarations
  et journalise l'usage déclaré, sans déduire une maîtrise scientifique.
- `Tradition.preserve_discoveries(system, result)` conserve les découvertes
  enregistrées d'une activité terminée et attribue leur provenance sans
  ressaisir les objets. Examen, intégration et mise à disposition restent
  explicites. Le successeur sélectionne les contenus intégrés comme les autres
  objets associés ; le moteur ne transforme pas implicitement les contenus
  en données ou paramètres.
- Une requête déjà démarrée ne peut pas être réexécutée avec le même ID ;
  créer une nouvelle requête pour une nouvelle occurrence. Les cycles du
  planificateur le font déjà. Les anciens checkpoints contenant une
  configuration guidée avec le champ `tl_contents` doivent être recréés
  avec les IDs des contenus associés plutôt que rejoués sans contrôle.

## Révision et enrichissement des contenus

`python -m examples.inherited_revision` éprouve une filiation D1 → D2 → D3.
D1 n'observe qu'une partie du domaine ; D2 compare des hypothèses
candidates avec de nouvelles observations et une validation séparée.
La sélection ne consulte pas les réponses du jeu de test final.
D3 reçoit seulement les contenus intégrés, sans les données originales
d'entraînement de D1 ou D2. Ce scénario synthétique est une recette
fonctionnelle, pas une mesure d'un avantage scientifique.

Une opération peut retourner `tl_transformations` : liste ou tuple de
couples `(previous_id, successor_object)`. Le prédécesseur doit avoir été
sélectionné et déclaré utilisé, le successeur doit conserver son type
fondamental et avoir une nouvelle identité. Les découvertes et
transformations sont validées ensemble avant leur enregistrement.
L'objet initial reste accessible et n'est pas modifié : reconnaître une
correction ou choisir un contenu révisé appartient à l'examen et à la
politique explicite, pas au moteur.

`Tradition.preserve_productions(system, result)` conserve les découvertes
et les transformations d'une activité terminée. Les contributions
transformées portent `derived_from` ; les références transitives sont
consultables dans `dependencies` et `verify`. Un prédécesseur non conservé
dans la Tradition demeure une dépendance externe non résolue. La méthode
`preserve_discoveries` conserve seulement les découvertes comme auparavant.
Les révisions refusées demeurent consultables mais ne sont pas mobilisables
par l'héritage intégré. La sélection d'une révision n'annule pas
automatiquement l'intégration d'une ancienne contribution.

## Branches concurrentes et examens contextualisés

`python -m examples.branching_heritage` éprouve deux Apprentissages locaux
concurrents sur des parties disjointes d'une réponse synthétique. Les
contributions de directions différentes sont examinées dans les deux
contextes, conservées et transmises à des descendants séparés. Un
descendant commun peut exploiter les deux contributions selon une
politique de composition explicitement fournie par l'application. Les
tests vérifient également qu'un descendant peut démarrer pendant le
travail d'une autre branche et qu'un échec local ne l'arrête pas.

Les méthodes `Tradition.examine`, `integrate`, `mobilize_object`,
`object`, `resolve` et `value` acceptent un argument optionnel
`scope` (chaîne non vide, ou `None` pour l'ancien mode sans contexte).
Les décisions d'examen et intégrations des contextes restent distinctes.
`integrated` est l'inventaire global des références intégrées au moins
dans un contexte, tandis que `integrated_in(scope)` indique celles
intégrées spécifiquement dans ce contexte. La consultation ou mobilisation
avec `integrated_only=True` vérifie ce contexte ; il n'y a pas de repli
implicite vers un autre contexte, ni vers l'intégration sans contexte.

Le contexte est un libellé computationnel fourni par l'application, non
une entité ou un état scientifique TL ni un contrôle d'accès aux objets
du système. Un nouvel examen ne retire pas automatiquement une
intégration précédemment publiée. L'application conserve la responsabilité
de la sélection des contenus et de l'évaluation. Le rapport expose les
contextes d'intégration, décisions d'examen et mobilisations ; le format
du manifeste reste lisible pour les contributions existantes sans contexte.

Ce scénario est une recette fonctionnelle, non un benchmark scientifique.

## Coopération et participation communautaire

`python -m examples.collective_heritage` vérifie deux Cohortes qui se
chevauchent (AB et BC), avec une véritable régression par combinaison de
résumés QR locaux. Les calculs sont ceux de l'application, comparés à un
ajustement ordinaire sur les données réunies ; aucune équation TL ajoutée.

- `system.collaborate_recorded(cohort, results, combine)` conserve
  l'identité technique de l'activité, les auteurs, les activités locales
  et l'appartenance au moment du calcul. Le callback peut déclarer des
  candidats `tl_discoveries` : le lot est vérifié avant enregistrement.
  `collaborate` reste compatible et retourne seulement la sortie.
  Les échecs sont enregistrés et propagés. Ces callbacks synchrones
  ne sont pas comptabilisés comme entraînements du budget des Pratiques.
- `Tradition.preserve_collective_productions(system, result)` attribue les
  candidats collectifs à partir de la provenance enregistrée, y compris
  après le départ d'un auteur. Ce n'est pas une reconnaissance.
- `system.set_community_participants(community, participants)` déclare
  des Maîtres et Disciples actifs connus. Les relations dyadiques
  Communauté–Maître/Disciple sont déclaratives et dirigées. Une
  participation déclarée n'est pas une admission scientifique ; une
  Cohorte n'est pas une Communauté.
- `Tradition.examine_collectively(system, ref, community, reviewers, decide,
  scope=...)` execute les protocoles explicites de participants distincts,
  conserve chaque avis et ses observations, puis appelle la politique
  fournie. Aucun vote, poids, seuil ou quorum scientifique par défaut.
  Une erreur de revue ou de décision conserve les résultats disponibles
  sans décision collective publiable. Une Community ne peut pas remplacer
  ce processus par un appel individuel à `examine`.
- `integrate(..., examination_id=record["id"])` vérifie que l'examen
  sélectionné est bien le dernier du contexte et qu'il a accepté la
  contribution. Les décisions refusées ou incomplètes restent visibles.

Les participations, activités collectives, auteurs, avis et décisions
figurent dans les checkpoints, manifestes et rapports aux points sûrs.
Les résultats de l'exemple distinguent contribution locale, désaccord
global et intégration contextualisée. Ce prototype ne réalise pas tous
les axiomes, conditions, dynamiques et reconnaissances scientifiques
de la Communauté et de la Cohorte (voir COLLECTIVES et EXAMINATION).

### Recette globale d’endurance

Depuis ce répertoire, avec les dépendances numériques installées :

```bash
python -m examples.endurance run /tmp/tl-endurance-unique 42 100
python -m pytest -q tests/test_endurance.py
```

Le premier argument numérique est la graine et le second le nombre de cycles
par participant concerné. Utiliser un répertoire neuf. Une même session enchaîne
des activités concurrentes, deux cohortes chevauchantes, des examens collectifs
localisés (dont refus et examen incomplet), une révision, des branches et une
transmission à D3 sans observations originales, des départs, une pause drainante,
des quotas, un échec applicatif et un arrêt forcé d’un processus actif. La reprise
nécessite la vérification explicite du marqueur externe du scénario. Le test
compare les prédictions à une exécution continue de même graine, vérifie les
occurrences, coûts et provenances, et produit le rapport JSON/CSV. La politique
d’examen compare au modèle constant local ; les erreurs de la révision et de
l’héritage sont également retournées, sans garantie de gain. Les coûts ne
comprennent pas les calculs perdus ni toute la coopération hors des réalisations.
Ce scénario ne valide pas les équations TL ni la résistance à une panne électrique. Les tests de propriété vérifient séparément le refus d’un deuxième coordinateur et la reprise après sa mort. Il ne s’agit pas d’un moteur distribué : seules les opérations de Session sur le même répertoire local sont protégées, pas les écritures externes ni le partage direct d’une Tradition entre répertoires.

### Pratiques : mobilisation, composition, évolution et exploitation

- `ObjectBinding(object_id, OperationRef(...))` permet à une opération
  contextuelle explicite de contribuer à la configuration effective d'une
  Pratique à partir d'un objet associé au Disciple. Fournir les identifiants
  sélectionnés et les bindings à `PracticeRequest` ou `run_practice`.
  L'adaptateur reçoit l'objet, les ressources et la configuration en lecture
  seule au premier niveau ; il retourne un dictionnaire de modifications ou
  `None` si inapplicable. Chaque application est tracée. La consommation par
  l'opération finale reste déclarée par `tl_used_objects`. Ne pas déduire une
  acquisition ou une maîtrise d'une application technique. Les conditions
  dépendant des bindings sont contrôlées après leur application.
- `PracticeSequence((request_a, request_b), adapt=policy)` compose des
  réalisations d'un même Disciple. `run_sequence` ou `sequence.work()`
  emprunte l'ordonnanceur existant ; `adapt(system, target, result, examination)`
  peut réviser l'étape suivante selon le résultat précédent. `without(i)`
  retire explicitement un constituant sans modifier la composition originale.
  Chaque étape a son budget, sa provenance et ses conditions ; un échec
  interrompt la séquence. Plusieurs séquences de Disciples distincts peuvent
  être soumises au même `run_works`.
- `revise_request` permet de modifier une configuration locale, ou de créer
  une définition dérivée et associée au Disciple. `practice_lineage` retrace
  les définitions conservées ; `guide` utilise la même provenance. Un
  changement de sélection remet à jour les bindings correspondants.
- `observe_result` (ou `run_practice(..., evaluate=...)`) exécute un
  examen explicite, conservé dans le système. `system.observations_for(...) `
  filtre les observations par participant, Pratique, activité ou objet ;
  elles peuvent alimenter `Work.decide`, `Work.select` ou une adaptation de
  séquence. Un résultat défavorable n'est pas automatiquement éliminé.
  Aucun score scientifique ni seuil universel n'est introduit.

Test d'intégration numérique et de reprise (dépendances de test installées) :

```bash
PYTHONPATH=src:tests python -m unittest discover -s tests -p test_practice_integration.py -v
```
