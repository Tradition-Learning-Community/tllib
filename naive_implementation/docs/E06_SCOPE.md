# E0.6 — Sessions, continuation, solution et reporting

Le prototype couvre la continuation du **même système** aux points sûrs entre
réalisations. Une session d'exécution n'est ni une génération ni une nouvelle
Tradition. Références : plan expérimental, §§8–11 de la conception expérimentale,
étude de Tradition et continuité de tllib-specs (distinction des modes développeur).

## Utilisation

```python
session = Session("experiment_01", system, works, resources)
session.run(max_runs=100, max_duration=3600)
# Sauvegarde automatique après l'arrêt des workers.

# Dans un autre processus, consulter sans lancer ni charger de modèle :
report = Session.inspect("experiment_01")

# Reprendre les travaux en attente, depuis le checkpoint local de confiance :
session = Session.load("experiment_01", trusted=True)
session.run(max_runs=100, max_duration=3600)

# Une solution éventuelle n'arrête pas définitivement le système.
session.set_solution(candidate, note="évaluation explicite disponible")
session.save()
session.queue(new_work)
session.run()
```

Un `threading.Event` neuf passé à `run(pause=event)` permet de demander
un arrêt coopératif avec `event.set()`. Les réalisations engagées terminent ;
les travaux encore en file ne commencent pas après la demande. Une limite
de durée est vérifiée avant chaque réalisation, pas au milieu d'un fit.
Les erreurs non récupérées ne sont pas relancées aveuglément.
Les budgets sont propres à la session ; les mesures sont cumulées.

## Ce qui est conservé

- Système, identités, huit objets présents, relations, associations, cohortes,
  appartenances générationnelles proposées, rôles de relais et journal.
- Travaux en attente, Pratiques (mêmes identités), cadres, configurations,
  ressources communes ou locales, politiques importables, résultats antérieurs
  du travail en cours et position de sélection. Une sélection déjà préparée
  mais non exécutée n'est pas rejouée au chargement.
- Dernier résultat réussi par couple (Disciple, Pratique), notamment les modèles
  sérialisables. Les anciennes sorties volumineuses des travaux terminés ne
  sont pas toutes dupliquées dans le rapport ; les productions importantes
  peuvent rester dans la Tradition. Les rapports des travaux encore en attente
  restent disponibles aux politiques jusqu'à leur achèvement.
- Métadonnées de la Tradition et supports natifs adressés par empreinte dans
  `heritage/` par défaut. Une Tradition externe fournie explicitement doit
  rester accessible à son emplacement. Avec la Tradition locale, déplacer
  tout le dossier de l'expérience préserve les références de ses artefacts.
- Solution facultative, résultats numériques légers, erreurs et coûts par
  session et cumulés. Le temps mural des réalisations est une somme (et
  peut donc dépasser la durée écoulée lorsque les workers sont concurrents).
  Le temps écoulé de session est enregistré séparément, hors sauvegarde.
  Les coûts antérieurs à l'utilisation de Session ne sont pas reconstruits.
  Les tracebacks sont inclus dans le rapport si `system.verbose` est vrai.

`checkpoint.bin` est remplacé atomiquement (en-tête JSON, état Python natif,
empreinte d'intégrité). Il contient le rapport consultable sans désérialisation.
Une première sauvegarde est effectuée avant le travail, puis au retour d'une
session. La sauvegarde de la Tradition réutilise son manifeste existant :
le checkpoint conserve sa version de l'état et les supports sont contrôlés
par empreinte lorsqu'ils sont exploités. Un verrou OS local impose un seul coordinateur pendant les opérations de Session.

## Limites et réception

Le mécanisme ne force pas un modèle à apprendre progressivement. Pour poursuivre
le même entraînement, la Pratique doit utiliser les mécanismes natifs du modèle
(ex. `partial_fit`, warm start ou checkpoint natif référencé). L'exemple utilise
SGDRegressor et trois batches, sans réimplémenter l'optimiseur. La politique de
sélection réemploie le modèle précédent et le nombre de cycles effectivement
achevés. Les coefficients, l'intercept, les prédictions et le compteur
d'échantillons doivent égaler une exécution non interrompue après reprise.

Un checkpoint Python est **uniquement pour une source locale de confiance** :
`trusted=True` est obligatoire pour le charger, car pickle peut exécuter du code.
Le hachage vérifie l'intégrité, pas l'authenticité. Les politiques persistantes
doivent être importables (préférer `OperationRef`) et les états sérialisables.
Versions et dépendances doivent être compatibles ; pas de promesse de portabilité
universelle des modèles, notamment entre GPU/CPU. Pour les états non sérialisables,
utiliser un support natif durable et les opérations du modèle pour le restaurer.

Un arrêt brutal / panne peut faire perdre le travail depuis le dernier checkpoint ;
le prototype ne reprend pas au dernier gradient d'une réalisation interrompue.
L'arrêt demandé entre réalisations, lui, ne répète pas les cycles déjà terminés.
Pas de validation scientifique automatique, ni collecte de GPU/mémoire ou
mesure de généralisation déduite des seuls tests.

```sh
python -m pytest
python -m examples.continuation start experiment_01
python -m examples.continuation inspect experiment_01
python -m examples.continuation resume experiment_01
```

Réception : deux processus distincts, résultat et état du modèle identiques
à l'exécution ininterrompue, aucun batch rejoué, pause coopérative, reprise d'un
nouveau Disciple recruté avant épuisement du budget, restauration des rôles
et de l'héritage, intégrité, et continuation après une solution explicite.


Publication : la sérialisation est préparée avant de modifier le manifeste.
Le checkpoint publié est la source de reprise ; le manifeste est ensuite
publié sous le marqueur d'interruption. Si cette projection échoue, la
réconciliation reprend le checkpoint publié et régénère le manifeste.
Une première publication sans checkpoint récupérable exige une investigation
locale, jamais une reprise automatique. Pas de transaction multifichier.

Propriété : `run`, `save` et `reconcile` acquièrent un verrou OS non bloquant
sur le fichier permanent `coordinator.lock` (flock sur POSIX, msvcrt sur Windows).
Le fichier ne doit jamais être supprimé pendant l'utilisation. Le verrou est
libéré par l'OS à la fermeture du processus ; le marqueur persistant reste
distinct et exige toujours la réconciliation. L'empreinte du checkpoint chargé
est comparée sous verrou à celle du checkpoint courant avant toute écriture ;
un coordinateur obsolète doit recharger. La lecture reste possible pendant
une activité. Aucun verrou distribué, ni protection contre les écritures
directes hors de Session, notamment sur une Tradition externe partagée.
