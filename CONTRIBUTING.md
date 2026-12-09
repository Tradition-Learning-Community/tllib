# Contribuer à tllib

**Tradition Learning Community ASBL** porte et gouverne le projet open source `tllib`, publié sous **Apache-2.0**. Les contributions de personnes externes sont bienvenues dans les domaines scientifique, C++, Python, tooling, documentation et QA, à condition de suivre les frontières d'autorité et les critères de préparation. Voir [LICENSE](LICENSE), [NOTICE](NOTICE) et [GOVERNANCE.md](GOVERNANCE.md).

## Licence et certification des contributions (DCO)

- Les contributions destinées à `tllib` sont proposées sous **Apache-2.0**, sauf accord séparé explicitement approuvé. N'incluez pas d'œuvre de tiers incompatible ou sans autorisation.
- Chacun signe **ses propres commits** au titre du [Developer Certificate of Origin v1.1](DCO) : `git commit -s -m "..." `. Cela ajoute `Signed-off-by: Nom <adresse>` dans le message. Pour un commit déjà créé, `git commit --amend -s` si c'est votre commit ; ne jamais signer au nom d'autrui.
- Le sign-off atteste l'origine et les droits nécessaires : **il ne transfère pas le droit d'auteur à l'ASBL**. L'ASBL gère le projet et ses publications ; chaque personne conserve ses droits sans cession écrite séparée.
- Les noms/adresses figurant dans l'historique Git sont publics ; choisissez une adresse appropriée à cet usage, éventuellement une adresse `noreply` GitHub. Ne fournissez pas de données personnelles inutiles.
- **Pas de CLA ni de cession de droits obligatoire par défaut**. Une éventuelle cession particulière est un acte explicite, non implicite dans la PR.
- Les relecteurs doivent vérifier les sign-offs et notices de licences à la revue. Le contrôle CI DCO de réception M00/M01 vérifie les preuves techniques ; la certification et la revue humaine restent distinctes.


Le [programme de développement V1](docs/v1/ISSUE-PLAN.md) répartit les résultats attendus et les contributions actives. Pour démarrer une contribution, qualifier son périmètre et ses interfaces avec les mainteneurs ; les travaux indépendants peuvent avancer sans attendre la clôture d'un milestone. Le label `status:ready` est réservé aux contributions individuellement qualifiées.

**Choisissez d'abord un [des huit composants de contribution](docs/v1/COMPONENTS-AND-CONTRIBUTION.md)** : Core C++20 (API C++ comprise), Runtime & Providers, Python API & Bindings, Data & Interoperability, Scientific Conformance, Performance & Optimization, Build/CI/Distribution, Developer Experience & Documentation. Ces composants sont des responsabilités dans le même produit, **pas des dépôts séparés**.
Les règles de sélection d'une tâche, les preuves requises et les limites de support sont expliquées dans :
[fondations communes](docs/v1/FOUNDATION-BEFORE-DOMAINS.md),
[gouvernance](docs/v1/READINESS-AND-GOVERNANCE.md), [parcours concrets](docs/v1/CONTRIBUTOR-QUICKSTART.md) et [revue/fusion](docs/v1/REVIEW-AND-MERGE.md).

## Respect et coopération

Contributions publiques courtoises, critiques techniques argumentées, aucune attaque personnelle, respect de la confidentialité des signalements de sécurité. En cas de comportement inapproprié ou de conflit d'intérêts, solliciter une revue indépendante par les mainteneurs désignés par l'ASBL. La discussion scientifique doit rester fondée sur les preuves et la traçabilité.

## Signaler un problème sans contribuer de code

Le formulaire **Défaut logiciel tllib** permet de signaler un bogue autonome dans ce dépôt, sans epic ou issue parent. Pour un problème scientifique normatif, utiliser les formulaires de `tllib-specs`. Une vulnérabilité exploitable est signalée selon [SECURITY.md](SECURITY.md), pas en issue publique.

## Classer les issues

Les issues distinguent **le type** (`type:*`), **le composant technique** (`component:*`), **la surface concernée** (`area:*`) et **la disponibilité prouvée** (`status:ready` / `status:blocked`). Les huit composants sont expliqués dans [le guide](docs/v1/COMPONENTS-AND-CONTRIBUTION.md) ; les [filtres GitHub et règles de classification](docs/v1/ISSUE-CLASSIFICATION.md) permettent de trouver un travail adapté. Les contributions sont définies dans le [programme de développement](docs/v1/ISSUE-PLAN.md). Les labels indiquent les responsabilités techniques, non une implémentation déjà réalisée.

## Avant toute contribution

1. Lire [le contrat produit](docs/v1/PRODUCT-CONTRACT.md), #52 et les ADR.
2. Vérifier le dépôt autoritaire : science dans `tllib-specs`,
   logiciel et API dans `tllib`.
3. Sélectionner une issue réellement autonome et non bloquée ;
   vérifier les interfaces et dépendances applicables.
4. Pour les tâches normatives-consommatrices, utiliser le snapshot
   `tllib-specs` verrouillé et les packages autonomes de `handoff/`.
5. Lire `contract.json`, `acceptance.json`, les contrats partagés ;
   ne jamais inventer formule, valeur, provider ou comportement manquant.

## Parcours

Voir la [carte des composants, responsabilités et dépendances](docs/v1/COMPONENTS-AND-CONTRIBUTION.md). Un contributeur Python peut travailler sur la façade, les stubs, l'interopérabilité, les tests, la conformité et les outils sans développer le Core C++ ; un contributeur C++ peut travailler sur le moteur et les tests natifs sans maintenir l'API Python. Les tâches qui touchent plusieurs surfaces prévoient une revue croisée.

- **C++** : core, données, runtime, providers, domaines, performance ;
  références : [build](docs/v1/DEPENDENCIES-BUILD-POLICY.md),
  [concurrence](docs/v1/CONCURRENCY-PYTHON-API.md).
- **Python/bindings** : API et typing, NumPy/DLPack, erreurs, parité ;
  [contrat Python](docs/v1/PYTHON-PUBLIC-API-CONTRACT.md) et [concurrence](docs/v1/CONCURRENCY-PYTHON-API.md).
- **Tooling Python** : snapshot/specgen/conformance/migration ;
  [contrat specs](docs/v1/SPECS-LOCK-AND-CONFORMANCE.md).
- **Documentation, QA et sécurité** : tests, preuves, audit,
  [qualité](docs/v1/SECURITY-QUALITY-COMPATIBILITY.md).
- **Recherche scientifique** : seulement dans `tllib-specs` par
  décision normative revue, pas en modifiant un contrat localement.

## Pull requests

Une PR, une issue autonome. Préciser :
- issue et dépendances ; périmètre exact/TLC-FC ;
- SHA complet du snapshot de specs si applicable ;
- obligations d'acceptation (y compris négatives) et changements ;
- commandes de tests **réellement exécutées**, résultats et limites ;
- analyse ownership, concurrence, précision, compatibilité et sécurité
  selon le changement ;
- preuve de parité C++/Python lorsqu'applicable ;
- blockers scientifiques renvoyés vers `tllib-specs`.

Une PR de domaine ne peut introduire ni politique d'architecture locale,
ni tolérance numérique arbitraire, ni fallback provider, ni moteur
scientifique Python alternatif.

## Exécuter les tests et installer les fondations

Les commandes de clone, build C++20, consommateur CMake installé, wheel Python native, typing, tests de parité, tooling/specgen et contrôle de conformité sont regroupées dans le [guide des parcours contributeurs](docs/v1/CONTRIBUTOR-QUICKSTART.md) ; les règles de [revue et fusion](docs/v1/REVIEW-AND-MERGE.md) sont communes.

**Environnement qualifié actuellement** : Ubuntu 24.04 x86-64, C++20 et CPython 3.12. CMake >= 3.27 ; le preset `dev` requiert Ninja. Le paquet Python `tllib` (version de préparation `0.1.0`) est installable depuis une wheel CMake locale et par installation editable ; il ne s'agit **pas** d'une release scientifique V1 ni d'une wheel distribuée sur PyPI. Les autres plateformes ne sont pas présumées supportées.

La CI de fondation effectue effectivement build C++/CTest, consommateur CMake externe, module CPython et parité structurelle, wheel/install propre, tests négatifs des specs, qualité et sanitizers sur les chemins modifiés. L'outil `tools/specs_pipeline.py` exige un checkout `tllib-specs` **exactement verrouillé** ; la conformité scientifique n'est pas acquise. Le rapport de conformité au commit et au snapshot utilisés fait foi ; la correction amont d'EXPANSION-014 attend son adoption par #292, puis son implémentation par #231. Les tests doivent être adaptés au changement ; les PR uniquement documentaires ne prétendent pas avoir exécuté CMake.

Les contributions restent à **qualifier individuellement** via `status:ready` : aucune décision d'architecture générale ne doit être laissée aux contributeurs. Les contributions documentation/QA/tooling peuvent être proposées sans travail C++ pour des tâches suffisamment autonomes et testables.

Pour signaler un problème logiciel indépendant, utiliser le formulaire **Défaut logiciel tllib**. Les questions normatives relèvent uniquement de `tllib-specs`.

## Disposition transitoire historique M00/M01 (issue #376)

La certification DCO 1.1 demeure obligatoire. Pour préserver les candidats
qualifiés et les auteurs historiques, la gouvernance peut recevoir, après
revue explicite, une attestation nominative rétrospective limitée aux 16
commits M00 et 133 commits M01 dépourvus de sign-off, dans les deux
intervalles immuables identifiés par `tools/historical_dco.py`.

Le signataire Gilbert BEMWIZ certifie personnellement chaque SHA recensé
selon DCO 1.1 sous Apache-2.0, sans cession de droits ni réattribution.
Les manifestes `governance/dco/m00.json` et `m01.json` sont introduits dans
des commits DCO de ce signataire. La CI contrôle leur liste exacte,
l'identité historique, le commit introducteur et l'absence de modification
du registre. La présence technique d'une attestation ne prouve pas les
droits matériels : la revue habilitée doit vérifier la déclaration et les
licences avant fusion. Aucune extension automatique à d'autres commits.
Les nouveaux commits exigent toujours le sign-off de leur propre auteur.
Le contrôle DCO porte sur le vrai intervalle base/head de la PR et non
sur le commit de fusion synthétique GitHub ; la qualification scientifique
reste attachée au commit effectivement testé. Aucun changement de science,
de seuil, de licence ou de protection GitHub.
