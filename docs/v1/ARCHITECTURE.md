# Architecture officielle — tllib V1

## Vue générale

<p align="center">
  <img src="../assets/architecture-overview.svg" alt="Architecture produit tllib : snapshot scientifique, moteur C++20, runtime, accès C++ et Python et composants transversaux" width="100%">
</p>

Le snapshot verrouillé alimente la validation et la génération d'artefacts structurels par les outils de `tllib`. Il ne devient pas une dépendance d'exécution. La même implémentation scientifique C++20 est accessible depuis les surfaces C++ et Python ; le runtime organise les capacités et l'exécution.



Le référentiel de réalisation est [implementation/](https://github.com/Tradition-Learning-Community/tllib-specs/tree/ef3c7b6db8c99046011caa406bbcc9074d2f3ded/implementation),
complété par les [études de conception](https://github.com/Tradition-Learning-Community/tllib-specs/tree/ef3c7b6db8c99046011caa406bbcc9074d2f3ded/docs/pre_implementation_design).

La cible native compilée `tllib::tllib` (STATIC, PIC, C++20) complète `tllib::core`. Elle fournit les premiers points d'entrée techniques compilés ; la réalisation scientifique reste progressive.
Les API C++ et Python utilisent ce même moteur. Les interfaces communes,
l'ownership et les dépendances sont établis avant leur utilisation par
les contributions consommatrices.

## Organisation du code

Conserver le socle `tllib::core` (INTERFACE) et ses headers installés. La cible compilée et installable `tllib::tllib` relève de [#287](https://github.com/Tradition-Learning-Community/tllib/issues/287) ; elle contient les points d'entrée natifs et l'état privé effectivement réalisés. L'arborescence ci-dessous distingue les chemins existants et les extensions prévues. Elle ne prescrit ni treize bibliothèques ni 36 répertoires publics.

| Zone | Chemin | Dépendances directes autorisées |
| --- | --- | --- |
| core | `include/tllib/core/` | aucune |
| shared | `include/tllib/shared/contracts.hpp` | core |
| generated | `include/tllib/generated/`, `generated/specs/` | aucune |
| context | `include/tllib/runtime/execution_context.hpp` | core |
| providers | `include/tllib/providers/` | core, context |
| registry | `include/tllib/runtime/registry.hpp` | providers |
| numeric | `src/detail/numeric/` (extension) | core |
| state | `src/detail/state/` | core, shared |
| resources | `src/runtime/resources/` (extension) | core, providers, context |
| domains | `include/tllib/domains/message/`, `src/domains/` (extension) | core, shared, numeric, state |
| codec | `src/detail/codec/` (extension) | core, shared, state |
| system | `include/tllib/system.hpp`, `src/system/` (extensions) | core, shared, generated, context, registry, resources, domains, state, codec |
| bindings | `bindings/python/native/`, `bindings/python/tllib/` | core, context, providers, system |

Les chemins privés sont des zones de réalisation ; les headers et signatures publics sont adoptés avec les consommateurs. Le packaging utilise `pyproject.toml` à la racine ; les tests existants sont sous `tests/`, notamment `tests/consumer/`, `tests/python/`, `tests/parity/`, `tests/specs/`. Ne pas déplacer les fondations livrées pour matérialiser des répertoires vides.

## Frontières d'intégration

- `state` conserve identités, références et révisions ; `system` résout les moyens via `resources`, qui porte accès et propriétaires. Aucun registre de providers ou PyObject dans l'état.
- `numeric` reçoit des valeurs/vues et paramètres ; aucune dépendance aux acteurs, à la situation ou aux providers. `domains` porte les conditions et opérations scientifiques ; les appels externes sont résolus et validés par les ports explicites, pas par un dispatch caché dans les domaines.
- `domains` propose les effets autorisés ; `state` vérifie les invariants techniques et publie les modifications internes cohérentes ; `system` coordonne les révisions, l'examen et les effets externes. Aucun callback sous verrou.
- `system` sélectionne les racines de capture, `state` fournit la projection, `codec` encode/décode sans activation de moyens ; résolution explicite à la restitution.
- La façade C++ et les bindings Python mobilisent les mêmes opérations natives et gardes ; un seul dispatch et aucun second moteur. Le bridge CPython existant et nanobind partagent les moyens selon les garanties éprouvées par #341.

Le graphe des zones est une règle de compilation, pas un graphe de dépendances scientifiques ni un ordre obligatoire des contributions. Les [13 frontières F01–F13](https://github.com/Tradition-Learning-Community/tllib-specs/blob/ef3c7b6db8c99046011caa406bbcc9074d2f3ded/implementation/interfaces/CONTRACTS.md) précisent les passages de données, responsabilités et garanties. Le [moteur et ses zones](https://github.com/Tradition-Learning-Community/tllib-specs/blob/ef3c7b6db8c99046011caa406bbcc9074d2f3ded/implementation/architecture/ENGINE.md) décrit les raccords détaillés ; les [fondations communes](FOUNDATION-BEFORE-DOMAINS.md) attribuent les primitives aux contributions.

## Modèle objet et ownership

- POO dès V1, composition et value objects avant héritage profond.
- types fondamentaux immuables ou invariant-safe.
- polymorphisme uniquement aux points de variation réels.
- RAII partout.
- `std::unique_ptr` par défaut pour ownership dynamique.
- `std::shared_ptr` seulement si le partage de durée de vie est intrinsèque.
- vues non-owning pour buffers et entrées.
- PImpl possible pour surfaces publiques à volatilité/ABI sensible.

## Arrays et calcul numérique

`tllib` ne crée pas un nouvel ndarray généraliste.

Le cœur conserve `ArrayView` CPU rang 1/2, int32/float64, avec validation de l'étendue et de l'accès. Les extensions de rang, dtype, device et ownership sont qualifiées sur les usages réels (#340, #342, #345).

Interopérabilité :
- NumPy/buffer protocol côté Python ;
- DLPack lorsque pertinent ;
- zéro copie lorsque layout et lifetime le permettent ;
- copie explicite sinon.

Les backends numériques sont choisis après inventaire des besoins des 36
domaines. BLAS/LAPACK/FFT/etc. ne sont pas réimplémentés sans raison propre à TL.

## Runtime, registry et providers

Le runtime contient :
- mapping TLC-FC -> statut/version/provenance/implémentation ;
- dispatcher explicite ;
- contrôle de version de specs ;
- résolution explicite des providers ;
- diagnostics structurés.

Aucun scan magique, aucun enregistrement par effet de bord, aucun provider
scientifique implicite, aucun appel réseau caché.

## Résidence native et interactions internes

L'état canonique interne du système TL réside dans le moteur C++20. La façade Python expose des références natives dont la durée de vie est contrôlée, des commandes et des observations ; elle ne maintient pas une seconde représentation faisant autorité. Les ressources externes conservent leur ownership explicite. Les interactions entre Maître, Disciple et Communauté réalisables dans le moteur doivent s'exécuter directement entre composants natifs, sans transit obligatoire par Python. Les providers Python restent des ports explicites, sollicités lorsqu'une capacité ou une ressource l'exige.

L'orchestration native compose les opérations admissibles selon les contrats scientifiques ; la façade doit permettre à la fois la manipulation individuelle et les commandes de granularité appropriée. Ni la résidence native ni le regroupement ne prescrivent de synchronisation des acteurs, cohortes ou générations, et ils ne suppriment aucune observation, évaluation, régulation, condition ou annulation requise. Les primitives privées `Situation`, `SituationView` et `ChangeSet` fournissent déjà la frontière technique de stockage et de publication ; les entités et opérations scientifiques publiques restent à réaliser progressivement. Voir [BENCH03 et les règles de qualification](PERFORMANCE-GUIDANCE.md#bench03--native-residency-and-interaction-granularity).

## Performance et granularité

Privilégier les traitements natifs groupés lorsque les contrats scientifiques et les frontières d'observation le permettent, sans omettre les validations, annulations ou effets requis. Réutiliser les ressources spécialisées et les buffers compatibles. Voir les [enseignements expérimentaux et règles de mesure](PERFORMANCE-GUIDANCE.md) ; aucun gain expérimental ne constitue une garantie scientifique ou de performance globale.

## Stockage, mémoire et publication

Le stockage privé utilise un index AVL persistant à partage structurel pour les instances et leurs révisions. Une publication copie les chemins modifiés, non l'index entier ni tous les historiques. Pour une modification, le coût d'indexation est O(log N + log R), hors validation et contenu de la révision (N instances, R révisions de l'instance) ; la lecture historique devient O(log N + log R). Les vues anciennes partagent les nœuds immuables et conservent leurs révisions. Le nombre de révisions conservées et de snapshots vivants continue à influer sur la mémoire : aucune purge scientifique implicite.

La lecture de snapshot utilise une publication atomique de shared_ptr ; elle ne prend pas le mutex des écrivains (l'implémentation standard n'est pas nécessairement lock-free). Les écrivains restent sérialisés, valident leurs dépendances et publient en une seule fois. Les clés de détection des doublons sont empruntées au ChangeSet pendant l'appel et les allocations temporaires utilisent une ressource PMR locale à repli standard ; aucun pointeur de cette arène ne survit à la publication.

ArrayView reste une vue empruntée : son propriétaire doit garantir la durée de vie, la stabilité et les accès à l'allocation. Les accesseurs element_data et mutable_element_data contrôlent l'index et calculent l'adresse depuis la base de l'allocation, même avec strides négatifs pour la lecture. byte_offset est relatif à cette base, data désigne l'origine logique. Les leases Python restent synchrones, sans rétention de pointeur après PyBuffer_Release. Une future référence Python durable devra conserver un propriétaire natif ou résoudre une identité stable ; aucune adresse brute ni vue empruntée ne doit être conservée sans garantie de durée de vie. Le transport bytes des providers demeure explicite ; les grandes ressources nécessitent leurs propres contrats d'accès, pas une conversion implicite en bytes.

## Erreurs et concurrence

- erreurs attendues : `Result<T>` + erreur structurée ;
- exceptions réservées aux erreurs exceptionnelles/programming failures ;
- aucune exception à travers une future ABI C ;
- pas de donnée globale mutable non protégée ;
- `ExecutionContext` explicite pour cancellation, executor, device et options ;
- pas de thread pool global caché.

## Intégration tllib-specs

`specs.lock.json` épingle un snapshot immuable.
`specgen` lit uniquement le handoff publié, génère seulement des structures et
métadonnées déterministes, et inscrit la provenance du SHA.

La CI régénère ces artefacts et exige zéro diff.

## Python

Python sert à :
- API utilisateur ;
- interop NumPy ;
- providers Python ;
- tooling ;
- tests ;
- prototypes ;
- documentation.

[ADR-004](../adr/ADR-004-python-bindings.md) retient nanobind pour les nouvelles surfaces et conserve les adaptateurs CPython pour les providers et les buffers. Les deux résident dans `tllib._native`, liée à `tllib::tllib`, sans duplication du registre, de l'annulation ni de l'ownership. La compilation C++ sans Python reste indépendante.

## Organisation des auteurs de tllib

Les huit **composants de contribution** (Core C++20 et API C++, Runtime & Providers, Python API & Bindings, Data & Interoperability, Scientific Conformance, Performance & Optimization, Build/CI/Distribution, Developer Experience & Documentation) décrivent les responsabilités humaines au sein des couches ci-dessus ; ils ne créent pas de nouveaux modules normatifs ni de moteurs séparés. Voir [la carte des composants](COMPONENTS-AND-CONTRIBUTION.md).

## CI et release

La CI est progressive :
- PR fast : build/tests impactés ;
- PR native : toolchain/sanitizers ciblés ;
- main : plateformes principales ;
- nightly : matrices larges, fuzz, full conformance, benchmarks ;
- release : artefacts complets et smoke tests installés.

Aucune matrice cartésienne complète n'est exécutée à chaque commit.
