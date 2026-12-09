# Phase A — Package Python natif local (#257)

Ce dépôt contient un seul cœur C++20, utilisé à travers `tllib._native`.
Le pont provider CPython existant est conservé, sans nouvel algorithme scientifique.
Les nouvelles surfaces utilisent nanobind 2.15.0 dans la même extension que le pont CPython ; voir [ADR-004](../adr/ADR-004-python-bindings.md). Le développement de référence reste CPython 3.12 ; la distribution cible CPython 3.11 à 3.14 (versions ordinaires, non free-threaded).

Depuis la racine, avec un environnement Python CPython et un CMake >=3.27 :
```sh
python -m pip install 'scikit-build-core>=0.11,<1' 'nanobind==2.15.0' build
python -m build --wheel --no-isolation
python -m venv /tmp/tllib-clean
/tmp/tllib-clean/bin/pip install --no-index --no-deps dist/tllib*.whl
(cd /tmp && /tmp/tllib-clean/bin/python -c 'import tllib; print(tllib.native_build_info())')
python -m pip install -e . --no-build-isolation
```

`pyproject.toml` est à la racine car il pilote le projet CMake complet.
L'extension compilée et les stubs `.pyi`/`py.typed` sont installés par
CMake et non importés par hasard depuis `bindings/python`. Les wheels
sont normalement liées à la version CPython/plateforme construite. La variante expérimentale abi3 utilise la même source, avec une compilation limitée à l'ABI 3.12.
Le numéro `0.1.0` est un numéro de préparation SemVer 0.x, **pas** une
garantie de stabilité ABI ni une publication V1 scientifique.
Le build C++ autonome continue de fonctionner avec l'option Python OFF.
Aucun téléchargement réseau n'est déclenché par le build CMake ordinaire.

## Artefacts de développement et réception incrémentale

Le workflow Python wheel smoke construit, installe et teste une wheel spécifique par version CPython 3.11, 3.12, 3.13, 3.14 sur Ubuntu 24.04 et Windows x86-64. Chaque variante est distribuable uniquement après réussite de ses tests. Sur les PR et main, après succès, il publie le fichier .whl, le journal des tests et provenance.json (commit, snapshot, hash catalogue, version, plateforme, SHA-256 de la wheel). Le workflow peut également être déclenché manuellement sur main. Les artefacts Actions sont conservés 90 jours ; ils ne constituent pas une release publique durable. La wheel est testée hors arbre source avec la suite Python découverte et le consommateur C++ de parité réel. La version attendue est lue dans `pyproject.toml` et la provenance scientifique vérifiée contre `specs.lock.json`. Le workflow natif publie le paquet CMake Release, avec licence/NOTICE, SHA-256 et provenance, après extraction et test du consommateur dans un nouveau préfixe. Le commit de provenance d'une PR peut être son commit de fusion de test ; ne pas le confondre avec le HEAD de main. Voir [installation incrémentale](CONTRIBUTOR-QUICKSTART.md#installation-incrémentale).

Pour chaque milestone reçu (#330–#339), archiver durablement les artefacts du commit reçu et leurs preuves, sous une référence de livraison unique (milestone + commit), sans réétiqueter une wheel existante. Réutiliser la version produit déclarée ; ne pas confondre le numéro du milestone avec une version SemVer ou une preuve scientifique. Fournir un exemple exécutable pour chaque nouvelle surface publique reçue et les commandes d'installation C++/Python compatibles. Ne publier sur PyPI que sur décision explicite. Chaque plateforme exige ses propres builds et tests avant annonce de support. Une wheel Windows précompilée compatible ne nécessite ni Visual Studio Build Tools ni CMake chez l'utilisateur Python ; le runtime VC++ requis doit être disponible. Ne pas mélanger headers et binaires C++ de commits différents : aucune stabilité ABI pré-V1.

## Variante ABI stable (expérimentale)

Depuis CPython 3.12, avec les mêmes outils de construction :

```sh
python -m build --wheel --no-isolation -Cwheel.py-api=cp312 -Ccmake.define.TLLIB_PYTHON_STABLE_ABI=ON
```

La CI contrôle le tag, les symboles ABI et installe exactement la même wheel sous 3.12, 3.13 et 3.14. Aucun artefact stable ABI n'est publié en cas d'échec de ces contrôles. Cette voie expérimentale ne bloque pas les wheels spécifiques. Ne pas mélanger les répertoires dist de deux builds. Le choix de distribution finale dépendra des mesures et de la compatibilité réelle ; pas de publication PyPI implicite.

## Licences tierces effectivement distribuées

Le code propre à tllib reste Apache-2.0. La wheel native incorpore le cœur statique de nanobind et robin-map : elle déclare l'expression SPDX composée `Apache-2.0 AND BSD-3-Clause AND MIT` et contient les textes intégraux des deux licences tierces (en plus de LICENSE/NOTICE). Le package C++ autonome, qui n'incorpore pas le binder, reste Apache-2.0. La CI vérifie les champs License-File et les octets des textes effectivement contenus dans la wheel, pas seulement leur présence dans le dépôt.

| Composant | Version / provenance | Licence / rôle |
| --- | --- | --- |
| nanobind | 2.15.0, [commit amont a479830](https://github.com/wjakob/nanobind/tree/a47983000e9dda68177fc1fd426f7147d785c2c0) | BSD-3-Clause, code lié statiquement dans la wheel |
| robin-map | [commit du sous-module 4ec1bf1](https://github.com/Tessil/robin-map/tree/4ec1bf19c6a96125ea22062f38c2cf5b958e448e) de nanobind 2.15.0 | MIT, headers utilisés par nanobind |

Les notices locales sont reprises sans modification depuis les sources amont épinglées. Cette vérification ciblée ne constitue pas un audit juridique complet ni un SBOM exhaustif ; les autres dépendances de build, de test et de plateforme restent à suivre conformément à la politique de dépendances.
