# V1 — Verrouillage du handoff, génération et conformité

Le snapshot scientifique faisant autorité pour les preuves est celui de [`specs.lock.json`](../../specs.lock.json). La migration de `07439babd59c657354e3200ed24c55e2e3eeb72c` vers `8d45656a9384c437bc972e0414735e2b689617c2` relève de #292 ; le dispositif de preuves de #293. Le snapshot retenu a réussi la [certification officielle](https://github.com/Tradition-Learning-Community/tllib-specs/actions/runs/47530975563). Le commit de conception ultérieur `ef3c7b6db8c99046011caa406bbcc9074d2f3ded` conserve le même catalogue et les mêmes packages ; son échec de publication documentaire ne remet pas en cause ce snapshot certifié. Le vérificateur offline, la génération et le rapport se trouvent dans `tools/specs_pipeline.py` ; voir [SPECS-PIPELINE-IMPLEMENTATION.md](SPECS-PIPELINE-IMPLEMENTATION.md). Le snapshot est vérifié en CI contre son checkout Git immuable.

## Frontière d'autorité

`tllib-specs/handoff/` est la seule entrée de la chaîne de
consommation logicielle. La population est lue dynamiquement depuis
`handoff/catalog.json`, pas codée en dur : le snapshot observé contient
36 domaines, 694 TLC-FC et huit contrats partagés, **non pas des maxima
autorisés dans le logiciel**. `registry/`, `maths/` et les chemins de
traçabilité historiques ne sont jamais ouverts par le runtime ou specgen.

Ordre d'autorité des artefacts d'un bundle : contract > acceptance >
contrats partagés référencés > manifest > README > examples >
traceability. Aucune équation ou provider n'est généré.
Le runtime ne lit aucun fichier du dépôt specs.

## Schema implémenté pour specs.lock.json

- `schema_version` du lock tllib ;
- `repository` = `Tradition-Learning-Community/tllib-specs` ;
- `commit` = SHA Git complet, jamais branche flottante ;
- `handoff_catalog_path` = `handoff/catalog.json` ;
- `catalog_sha256` = SHA-256 des **octets du fichier** catalog.json
  du snapshot vérifié (ne pas confondre avec fingerprint interne) ;
- `model_version` et `catalog_schema_version` lus du catalogue ;
- `verification` : version et algorithme de la procédure de validation.

Aucune date volatile dans l'identité ; les dates de production vont
dans le rapport de provenance, pas dans une empreinte déterministe.
Toute mise à jour du lock est PR dédiée, auditable et **jamais**
automatique. Interdire un SHA absent, un chemin non conforme, un hash
incohérent, une version incompatible et un snapshot incomplet.

## Algorithme de vérification visé

1. Lire localement une copie immuable explicitement fournie du handoff.
   Ne pas cloner automatiquement, ne pas suivre symlinks hors racine.
2. Vérifier SHA du commit par provenance Git vérifiable et intégrité
   content-addressed du catalogue (sha256 des octets).
3. Valider schémas, population, versions, empreintes, références et
   dépendances croisées **avec les outils publiés** de tllib-specs
   ou un consommateur équivalent indépendant, jamais exécuter un
   champ de package comme du code.
4. Refuser doublons, paths absolus/`..`, symlink escape, volumes
   excessifs et chemins non prévus. Limits définies et testées par #13.
5. Rapporter une erreur structurée + chemin + ID + provenance ; aucun
   fallback vers `main` ou un autre snapshot.
6. Génération canonique ordonnée, encodage stable, aucune horodatation ;
   deux générations indépendantes = octets identiques ; drift = échec.
7. Un nouvel ID, statut ou contrat est rapporté comme `gap`, jamais
   activé par simple découverte.

## Gate scientifique de release

Chaque TLC-FC du catalogue cible une décision explicite :
`executable` + conformance ; `conditionally_executable` + provider
explicite et preuve ; `structural_only` ou unresolved + représentation
sans fausse exécution ; autre statut publié + refus conforme.
Les cas d'acceptation applicables et comportements interdits sont
testés, avec oracles indépendants lorsque pertinents.
Le rapport associe commit tllib, commit specs, hash catalogue,
versions d'outils, plateforme, IDs, preuves, décisions, limitations.
Une couverture d'inventaire à 100 % ne signifie pas que 100 %
des fonctionnalités calculent un résultat.

La correction normative de TLC-FC-30-EXPANSION-014 a été publiée en amont (tllib-specs#231 clôturée). Le package 1.0.1 expose les quatre opérandes et les acceptances EXP030014-A01–A04 ; #231 réalise ce contrat. La décision de support reste `unimplemented` en l’absence d’implémentation et de preuves. Aucun argument ou règle scientifique ne peut être ajouté localement pour lever cette limite.

## Statut d'implémentation

Le verrou, l'outil offline et le rapport catalogue-complet existent (preuves historiques #254/#255/#241). Les extensions du dispositif sont reçues par #293 et les recettes du programme. Le gate de décision exige une classification explicite pour chaque TLC-FC ; le gate de release refuse toute fonctionnalité non prouvée. La fermeture de ces fondations ne prouve **aucune** nouvelle implémentation scientifique. [Détails et commandes](SPECS-PIPELINE-IMPLEMENTATION.md).
