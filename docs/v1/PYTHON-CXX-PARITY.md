# Phase A — Parité structurelle Python et C++ (#258)

Le runtime C++20 conserve les sources de vérité de `FeatureId`, `DomainId`,
`ExecutionStatus` et `Error`. Le module CPython `tllib._native` valide
ces valeurs en appelant exactement les parseurs C++ existants ; `FeatureId`
et `DomainId` sont des façades Python dataclass frozen, comparables/hashables.
`ExecutionStatus` n'exprime **aucune conformité scientifique nouvelle**.

Le mapping C++ `Result<T>` -> Python valeur ou `TllibError` structuré
est centralisé dans `set_error`. Les catégories Python sont
`ValidationError`, `FeatureUnavailableError`, `ProviderRequiredError`,
`ProviderExecutionError`, `IncompatibleSpecsError`, `CancelledError`,
`IndeterminateOutcomeError`. Le code stable (avec contexte, TLC-FC,
provenance et catégorie) est dérivé de `Error.code` et du
`stable_code` explicite : aucun parsing du texte humain.

`tests/parity/manifest.json` porte les cas techniques, y compris
entrées incorrectes, et référence le snapshot **sans prétendre que ses
features sont exécutables**. `tests/parity/identity_cli.cpp` exécute
les parseurs C++ compilés. `tests/python/test_parity.py` compare pour
chaque cas la représentation canonique native, l'API Python et l'oracle
du manifeste. Le test est exécuté en CTest sur un build Python local et
des tests de façade sont également exercés depuis la wheel propre.

Pour ajouter une future fonction de domaine : ajouter un mapping de
symbole à l'ID TLC-FC, ses acceptations, ses résultats et erreurs réels
dans un manifeste analogue, avec un oracle indépendant approuvé ; ne
jamais copier un algorithme scientifique vers Python pour passer la parité.
Pas de parité scientifique inventée pendant cette phase.

Le manifeste machine-readable contient une table `symbols` explicite
(`kind`, symbole C++20 natif, symbole Python public, lien optionnel
TLC-FC) et des `cases` associés. Le harness vérifie l'existence des
symboles Python, la couverture des kinds du manifeste, les codes d'erreurs
et les résultats. La table est extensible aux futures fonctionnalités
uniquement après implémentation réellement testée et acceptation normative.

La provenance est vérifiée avant les cas de parité : snapshot et empreinte du catalogue du manifeste comparés à `specs.lock.json`, puis version, snapshot et empreinte lus depuis la bibliothèque compilée de la wheel et du consommateur C++ lié à `tllib::tllib`. Le nombre de features doit aussi coïncider entre les deux consommateurs. Le consommateur C++ sérialise l'erreur réellement obtenue et la valeur de statut réellement parsée ; l'oracle du manifeste n'est pas utilisé pour générer ses sorties. Aucune nouvelle obligation scientifique n'est déclarée.

La table `surfaces` inventorie tous les exports publics, leurs symboles natifs, propriétaires, entrées, oracles, conditions et tests nommés. Le test d'inventaire rejette les exports manquants, doublons et références de test inexistantes. Il ne prouve pas l'exécution des tests référencés : les rapports CTest et wheel restent nécessaires. `direct_cpp_python` désigne les comparaisons CLI/façade ; `native_adapter` désigne les tests de raccord réel, distincts d'une comparaison canonique indépendante ; `non_normative_helper` identifie les alias de typage. Les fixtures de providers ne sont pas des preuves TLC-FC.
