<p align="center">
  <img src="docs/assets/tllib-banner.svg" alt="tllib : moteur scientifique C++20, runtime et interfaces C++ et Python" width="100%">
</p>

# tllib

**Tradition Learning Library** est la bibliothèque scientifique open source de [Tradition Learning Community ASBL](GOVERNANCE.md). Son architecture repose sur un moteur de référence **C++20**, accessible par une API C++ publique et une API Python construite sur le même moteur.

[![Licence Apache-2.0](https://img.shields.io/badge/Licence-Apache--2.0-2563EB)](LICENSE)
[![Noyau C++20](https://img.shields.io/badge/Noyau-C%2B%2B20-234D70)](docs/v1/ARCHITECTURE.md)
[![Interface Python](https://img.shields.io/badge/Interface-Python-16856D)](docs/v1/CONTRIBUTOR-QUICKSTART.md)
[![Développement V1](https://img.shields.io/badge/Projet-V1%20en%20d%C3%A9veloppement-D38A35)](docs/v1/DEFINITION-OF-DONE.md)

> [!IMPORTANT]
> **V1 en développement.** Les fondations natives, le runtime, les providers, l'intégration Python et les outils de conformité sont en place. Les fonctionnalités scientifiques des 36 domaines restent à réaliser et à valider. **Aucune release scientifique V1 n'est annoncée.**
>
> Les builds de qualification existants ne constituent pas une preuve de conformité du catalogue complet.

## Utiliser ou construire tllib

<table>
  <tr>
    <td width="50%" valign="top">
      <h3>◈ Utiliser la bibliothèque</h3>
      <p>Intégrer Tradition Learning dans un logiciel C++ ou Python, à travers les interfaces publiques. L'utilisateur n'a pas à maintenir le moteur scientifique.</p>
      <p><a href="docs/v1/PRODUCT-CONTRACT.md">Contrat produit</a> · <a href="docs/v1/CONTRIBUTOR-QUICKSTART.md">Environnement actuel</a></p>
    </td>
    <td width="50%" valign="top">
      <h3>◆ Contribuer au projet</h3>
      <p>Développer des fonctionnalités, des bindings, des tests, de l'outillage, des optimisations ou de la documentation. Chaque travail possède son périmètre et ses critères de vérification.</p>
      <p><a href="docs/v1/COMPONENTS-AND-CONTRIBUTION.md">Choisir un composant</a> · <a href="CONTRIBUTING.md">Contribuer</a></p>
    </td>
  </tr>
</table>

## Huit composants pour développer un seul produit

Le travail est réparti par responsabilité technique, non par nationalité, niveau d'expérience ou maîtrise simultanée de plusieurs langages.

<table>
  <tr>
    <td width="50%" valign="top"><strong>01 · ⚙️ Core C++20</strong><br>Calcul scientifique, types fondamentaux et <strong>API C++ publique</strong>.</td>
    <td width="50%" valign="top"><strong>02 · 🧭 Runtime &amp; Providers</strong><br>Registry, dispatch, contextes d'exécution et providers explicites.</td>
  </tr>
  <tr>
    <td valign="top"><strong>03 · 🐍 Python API &amp; Bindings</strong><br>Façade Python, bindings natifs, typage et parité.</td>
    <td valign="top"><strong>04 · 🔢 Data &amp; Interoperability</strong><br>ArrayView, buffers, échange mémoire et interopérabilité NumPy.</td>
  </tr>
  <tr>
    <td valign="top"><strong>05 · 🔬 Scientific Conformance</strong><br>Contrats verrouillés, tests d'acceptation et traçabilité.</td>
    <td valign="top"><strong>06 · ⚡ Performance &amp; Optimization</strong><br>Benchmarks, profilage et optimisations mesurées.</td>
  </tr>
  <tr>
    <td valign="top"><strong>07 · 📦 Build, CI &amp; Distribution</strong><br>CMake, pipelines, wheels et publication des versions.</td>
    <td valign="top"><strong>08 · 📚 Developer Experience &amp; Documentation</strong><br>Documentation des API, exemples et parcours de contribution.</td>
  </tr>
</table>

Un développeur Python peut intervenir sur l'API, les tests ou les outils sans écrire les algorithmes C++. Un développeur C++ peut contribuer au noyau sans prendre en charge la façade Python. Les changements qui traversent plusieurs composants font l'objet d'une revue commune.

**[Périmètres, dossiers, compétences et parcours →](docs/v1/COMPONENTS-AND-CONTRIBUTION.md)**

## Une architecture commune

<p align="center">
  <img src="docs/assets/architecture-overview.svg" alt="Architecture de tllib : spécifications verrouillées, noyau C++20, runtime, interfaces C++ et Python et composants transversaux" width="100%">
</p>

Le code scientifique de référence réside en **C++20**. L'interface Python l'expose ; elle n'en crée pas une seconde implémentation. Le runtime coordonne l'exécution et les providers, sans découverte implicite de capacités.

[Architecture détaillée](docs/v1/ARCHITECTURE.md) · [Décisions techniques](docs/adr/) · [Interopérabilité numérique](docs/v1/ARRAYS-NUMERICS-CONTRACT.md)

## Le travail à réaliser

[Programme de développement](docs/v1/ISSUE-PLAN.md) · [Contributions](https://github.com/Tradition-Learning-Community/tllib/issues) · [Milestones](https://github.com/Tradition-Learning-Community/tllib/milestones)

Les contributions sont organisées par responsabilités techniques et résultats fonctionnels. Elles peuvent avancer en parallèle lorsque leurs dépendances le permettent.

L'issue #52 coordonne la V1. Les issues #10, #11 et #12 portent respectivement la documentation, la distribution et la performance.

## Contribuer

1. **Choisir une porte d'entrée.** [Parcours par compétence](docs/v1/COMPONENTS-AND-CONTRIBUTION.md) : C++, Python, conformité, QA, optimisation, infrastructure ou documentation.
2. **Prendre une issue précise.** Clarifier sa portée, ses dépendances et ses preuves attendues. Le label `status:ready` est attribué à une tâche effectivement qualifiée, pas à tout le backlog.
3. **Développer et tester.** Suivre le [quickstart C++/Python/outillage](docs/v1/CONTRIBUTOR-QUICKSTART.md) pour les commandes applicables.
4. **Ouvrir une pull request.** Référencer l'issue, présenter les tests réellement exécutés et signer ses commits selon le [DCO](DCO).

Une case d'acceptation n'est cochée qu'après production de la preuve correspondante. Une tâche n'est fermée que lorsque son périmètre est terminé.

## Tester les versions de développement

Les artefacts testés des contributions et de `main` sont disponibles dans GitHub Actions : [paquet C++ natif](https://github.com/Tradition-Learning-Community/tllib/actions/workflows/native-core.yml) et [wheel Python](https://github.com/Tradition-Learning-Community/tllib/actions/workflows/python-wheel.yml) pour Linux x86-64 (CPython 3.12 pour Python). Chaque artefact identifie le commit, la version et le snapshot ; il ne vaut pas réception scientifique. Les tests locaux ciblés et l'installation propre sont décrits dans le [quickstart](docs/v1/CONTRIBUTOR-QUICKSTART.md#tests-ciblés-et-travail-indépendant). Les versions v0.x livrent progressivement le produit vers V1 ; les recettes de milestones vérifient le périmètre cumulé, sans bloquer les contributions indépendantes.

## Contrats et gouvernance

Le dépôt `tllib-specs` constitue l'autorité scientifique et normative. `tllib` consomme le snapshot publié, épinglé dans [`specs.lock.json`](specs.lock.json), sans inventer de formule ou de comportement manquant. Le référentiel de réalisation est [implementation/](https://github.com/Tradition-Learning-Community/tllib-specs/tree/ef3c7b6db8c99046011caa406bbcc9074d2f3ded/implementation), complété par les [études de conception](https://github.com/Tradition-Learning-Community/tllib-specs/tree/ef3c7b6db8c99046011caa406bbcc9074d2f3ded/docs/pre_implementation_design).

[Licence Apache-2.0](LICENSE) · [Contributions](CONTRIBUTING.md) · [Gouvernance](GOVERNANCE.md) · [DCO](DCO) · [Sécurité](SECURITY.md) · [Critères de release V1](docs/v1/DEFINITION-OF-DONE.md)

## Artefacts et expérimentations

Le code et les bancs de qualification exécutés par la CI restent ici. Les notebooks indépendants, les observations brutes et les archives techniques datées sont centralisés dans [tllib-artifacts](https://github.com/Tradition-Learning-Community/tllib-artifacts) (dépôt privé TLC). Consulter le [catalogue des benchmarks](https://github.com/Tradition-Learning-Community/tllib-artifacts/blob/main/benchmarks/README.md) et les manifestes [M00](https://github.com/Tradition-Learning-Community/tllib-artifacts/blob/main/milestones/M00/README.md) / [M01](https://github.com/Tradition-Learning-Community/tllib-artifacts/blob/main/milestones/M01/README.md). L'accès à ce dépôt n'est pas requis pour construire, tester ou utiliser tllib.
