# Démarrer une contribution — C++20, Python et outillage

Ce guide rassemble les commandes de travail et de vérification des **fondations techniques** de `tllib`. Le moteur de référence est en C++20 ; la façade Python utilise le même runtime natif. Les contributions scientifiques se poursuivent ; MESSAGE-002 dispose d'une preuve structurelle en C++. Les commandes ci-dessous proviennent des fichiers et workflows du dépôt. La qualification technique documentée au 31 octobre 2026 concerne **Ubuntu 24.04 x86-64, GCC et CPython 3.12** ; les autres plateformes doivent être testées séparément, selon [la matrice cible](PLATFORMS-2027.md).

Choisir d'abord son [composant de contribution](COMPONENTS-AND-CONTRIBUTION.md), puis suivre uniquement les étapes qui concernent le changement proposé. Ce guide ne vaut ni certification scientifique complète ni preuve de release V1.

## Choisir une contribution

Consulter le [programme de développement](ISSUE-PLAN.md),
les [composants](COMPONENTS-AND-CONTRIBUTION.md) et le
[référentiel de réalisation](https://github.com/Tradition-Learning-Community/tllib-specs/tree/ef3c7b6db8c99046011caa406bbcc9074d2f3ded/implementation).

Vérifier les dépendances, les interfaces et les critères de réception
de l'issue choisie. Les contrats du snapshot verrouillé sont consultés
selon les comportements concernés.

## 1. Parcours C++20 — build, tests et consommateur installé

Prérequis : Git, CMake **>=3.27**, un compilateur C++20, et Ninja pour les presets (`CMakePresets.json`). Depuis un clone propre :

```sh
git clone https://github.com/Tradition-Learning-Community/tllib.git
cd tllib
cmake --preset dev
cmake --build --preset dev
ctest --preset dev --output-on-failure
cmake --install build/dev --prefix /tmp/tllib-prefix
cmake -S tests/consumer -B build/consumer -DCMAKE_PREFIX_PATH=/tmp/tllib-prefix
cmake --build build/consumer
ctest --test-dir build/consumer --output-on-failure
```

La CI utilise également la variante sans preset `cmake -S . -B build/native-core -DBUILD_TESTING=ON`, puis build, CTest et consommateur installé. Les headers publics sont sous `include/tllib/`. Les exports CMake sont `tllib::core` (INTERFACE) et `tllib::tllib` (bibliothèque statique C++20 compilée). La CI éprouve les deux consommateurs installés en Debug et Release. Voir [ARCHITECTURE.md](ARCHITECTURE.md), [SHARED-CXX20-FOUNDATION.md](SHARED-CXX20-FOUNDATION.md) et [FOUNDATION-BUILD-SMOKE.md](FOUNDATION-BUILD-SMOKE.md).

Pour du code C++ ou runtime, ajouter des tests CTest et vérifier les erreurs stables, le registry, les providers explicites, le lifetime et la cancellation. Ne pas créer de logique scientifique Python distincte.

## 2. Parcours Python — wheel CMake, édition et typage

**Support prouvé actuel : CPython 3.12 sur Ubuntu 24.04 x86-64**, `requires-python >=3.12,<3.13` (voir `pyproject.toml`). À partir du clone :

```sh
python3.12 -m venv .venv
. .venv/bin/activate
python -m pip install 'scikit-build-core>=0.11,<1' nanobind==2.15.0 build
python -m build --wheel --no-isolation
python -m venv /tmp/tllib-wheel-check
/tmp/tllib-wheel-check/bin/python -m pip install --no-index --no-deps dist/tllib*.whl
(cd /tmp && /tmp/tllib-wheel-check/bin/python -c "import tllib; print(tllib.__version__)")
python -m pip install -e . --no-build-isolation
python -c 'import tllib; print(tllib.ProviderRegistry)'
```

La compilation native CPython peut également être testée par CTest :

```sh
cmake -S . -B build/python-provider -DBUILD_TESTING=ON -DTLLIB_BUILD_PYTHON_PROVIDER_BRIDGE=ON
cmake --build build/python-provider --parallel 2
ctest --test-dir build/python-provider -R 'tllib_python_(provider_bridge|identity_parity)' --output-on-failure
```

La CI de wheel découvre tous les `test_*.py` de `tests/python` dans un environnement propre, avec NumPy et le consommateur C++ de parité. Les nouveaux tests destinés à vérifier l'API installée suivent cette convention. Les fichiers `bindings/python/tllib/__init__.pyi` et `py.typed` décrivent la surface typée ; `tllib._native` maintient la source C++ de vérité. Les wrappers Python ne possèdent pas les TLC-FC. Consulter [PYTHON-WHEEL-PACKAGING.md](PYTHON-WHEEL-PACKAGING.md), [PYTHON-CXX-PARITY.md](PYTHON-CXX-PARITY.md) et [PYTHON-BUFFER-INTEROP.md](PYTHON-BUFFER-INTEROP.md).

### Diagnostic du package installé

`python -m tllib --version` affiche la version du moteur natif ;
`python -m tllib --info` appelle `tllib.show_config()` et affiche sa provenance
ainsi que l'environnement Python courant. En Python, `tllib.get_version()`
et `tllib.__version__` renvoient la version complète, et `tllib.VERSION`
ses trois composantes numériques. Le nombre de fonctionnalités du catalogue
ne représente pas une couverture scientifique.

## 3. Parcours tooling, snapshot et conformité

Un checkout **local, propre et exactement au SHA du lock** de `tllib-specs` doit être fourni ; les outils ne téléchargent ni ne mettent à jour la science. Le checkout dans l'exemple est en lecture seule :

```sh
git clone https://github.com/Tradition-Learning-Community/tllib-specs.git /tmp/tllib-pinned-specs
git -C /tmp/tllib-pinned-specs checkout --detach "$(python3 -c 'import json; print(json.load(open("specs.lock.json"))["commit"])')"
python3 tools/specs_pipeline.py verify --specs /tmp/tllib-pinned-specs
python3 tools/specs_pipeline.py check-generated --specs /tmp/tllib-pinned-specs
cmake -S . -B build/message-acceptance -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build/message-acceptance --target tllib_message_preexistence_test
ctest --test-dir build/message-acceptance -R tllib_message_preexistence_test --output-on-failure --output-junit "$PWD/build/message-acceptance/test-results.xml"
python3 tools/specs_pipeline.py report --specs /tmp/tllib-pinned-specs --output build/specs-report --test-results build/message-acceptance/test-results.xml
python3 -m unittest discover -s tests/specs -p 'test_*.py' -v
python3 tools/compatibility.py
```

Le `release-gate` doit échouer tant que des TLC-FC restent sans preuve conforme au snapshot adopté. Le rapport réel fait foi. La correction amont de `TLC-FC-30-EXPANSION-014` est publiée ; #292 a livré la migration certifiée et #231 porte l'implémentation du calcul. Une réussite du contrôle de catalogue **n'est pas** une conformité scientifique. `generate` et `specs_sync.py` ont une sortie déterministe ; la synchronisation se fait hors ligne, avec lock candidat séparé et revue scientifique/compatibilité, jamais automatiquement. Voir [SPECS-PIPELINE-IMPLEMENTATION.md](SPECS-PIPELINE-IMPLEMENTATION.md), [SPECS-SYNC-MIGRATION.md](SPECS-SYNC-MIGRATION.md) et [CI-OPERATIONS.md](CI-OPERATIONS.md).

## 4. Parcours documentation, QA et sécurité — sans C++ obligatoire

Les corrections de liens, guides, modèles d'issues, tests négatifs **Python pur**, rapports, fixtures de tooling et audits de scripts peuvent être proposées sans compiler de code C++, lorsque l'issue est autonome et testable. Les commandes ciblées existantes sont :

```sh
python3 -m unittest discover -s tests/quality -p 'test_*.py' -v
python3 -m unittest discover -s tests/specs -p 'test_*.py' -v
python3 tools/compatibility.py
python3 tools/quality_check.py --base HEAD^
```

La dernière commande requiert les versions d'outillage documentées dans [QUALITY-LOCAL.md](QUALITY-LOCAL.md), et `HEAD^` n'est utile qu'après un commit. Un changement exclusivement documentaire ne déclenche pas de compilation CMake dans la CI filtrée : vérifiez **manuellement** les liens, ancres, commandes et orthographe ; indiquez explicitement les tests non exécutés. Les bugs logiciels utilisent le [formulaire dédié](https://github.com/Tradition-Learning-Community/tllib/issues/new/choose), sans ticket de domaine artificiel. Les vulnérabilités ne se publient pas en issue publique : [SECURITY.md](../../SECURITY.md).

## 5. PR, revue et clôture

1. Travailler sur une branche dédiée ; un commit par modification logique, avec sign-off personnel DCO : `git commit -s -m "docs: ..."`.
2. Ouvrir une PR vers `main` avec l'issue autonome, le parent et les dépendances ; renseigner le snapshot et les TLC-FC **uniquement si applicables**.
3. Donner les commandes réellement exécutées, résultats, limites et preuves (CTest, install externe, wheel, conformance). Ne jamais déclarer `ready` ou `covered` par simple documentation.
4. Appliquer la revue technique et scientifique appropriée décrite dans [REVIEW-AND-MERGE.md](REVIEW-AND-MERGE.md). Les contrôles CI filtrés ne sont pas remplacés par un statut déclaré manuellement.
5. Fermer une issue seulement lorsque tous ses critères d'acceptation sont satisfaits, en citant PR, commit et contrôles. Une PR partielle ne ferme pas le ticket.

**Périmètre des vérifications documentées (6 décembre 2026, [intégration des fondations](https://github.com/Tradition-Learning-Community/tllib/commit/44b5059a352eb6dbb857dd91447917178d438634))** : GitHub Actions a vérifié la compilation native, le consommateur CMake, la wheel CPython 3.12, la parité structurelle, les tests négatifs de specs, la conformité et la qualité sur Linux. La preuve de MESSAGE-002 est structurelle ; le périmètre ne qualifie ni Windows/macOS ni l'ensemble des TLC-FC. Toute plateforme non testée reste indiquée « non vérifiée ».

## Tests ciblés et travail indépendant

Avant de coder, convenir des entrées, sorties, erreurs et interfaces nécessaires à la contribution. Utiliser les types communs disponibles ; si une frontière manque, la convenir avec son responsable et utiliser un double limité aux tests. Ne pas créer une seconde API ou un moteur scientifique de substitution. Une preuve avec double ne vaut pas réception du raccord réel.

Exemple natif existant, sans Python ni système TL constitué :

```sh
cmake --preset dev -DTLLIB_BUILD_PYTHON_PROVIDER_BRIDGE=OFF
cmake --build --preset dev --target tllib_message_preexistence_test
ctest --preset dev -R '^tllib_message_preexistence_test$' --no-tests=error
```

Exemple Python, après installation de la wheel compatible dans un venv, depuis la racine du clone :

```sh
python -m unittest discover -s tests/python -p 'test_provider_bridge.py' -v
```

Un prototype numérique ou oracle indépendant peut utiliser NumPy dans les tests, sans importer tllib. Le comportement scientifique de référence reste natif ; un provider Python est une ressource explicite, pas un fallback. Les tests de binding utilisent une wheel du commit compatible ou un build local de la seule extension nécessaire. Les outils et tests Python purs n'exigent pas de compilateur.

Chaque PR indique la commande ciblée, les dépendances et les preuves de raccord encore nécessaires. Avant réception, intégrer les tests au CTest ou aux suites Python pertinentes et vérifier les consommateurs réels. Les doubles et prototypes ne sont pas distribués dans la wheel.

## Installation incrémentale

Le workflow [Python wheel smoke](https://github.com/Tradition-Learning-Community/tllib/actions/workflows/python-wheel.yml) publie les wheels testées des PR et de main pour CPython 3.12/Linux x86-64 et, après qualification réussie, Windows x86-64. Télécharger l'artefact du commit souhaité, extraire le ZIP et installer le fichier .whl dans un environnement propre. Aucun compilateur nécessaire pour cette wheel compatible. Sous Windows, depuis un environnement CPython 3.12 activé, installer le fichier `.whl` extrait de l'artefact Windows du commit choisi avec `python -m pip install <chemin-vers-la-wheel>` puis vérifier `python -c "import tllib; print(tllib.native_build_info())"`. Ne pas utiliser `pip install git+...` si l'on veut éviter la compilation locale. Les dépendances éventuelles du runtime MSVC sont distinctes de l'installation de Visual Studio.

Le workflow [Native core C++20](https://github.com/Tradition-Learning-Community/tllib/actions/workflows/native-core.yml) publie également le paquet C++ Release testé, sans Python, sur la même plateforme. Télécharger l'artefact, extraire le ZIP externe d'Actions, vérifier son SHA-256 avec `provenance.json`, puis extraire le paquet dans un préfixe neuf :

```sh
mkdir -p /tmp/tllib-cpp
# Comparer cette empreinte au champ sha256 de provenance.json.
sha256sum tllib-cpp-linux-x86_64.tar.gz
tar -xzf tllib-cpp-linux-x86_64.tar.gz -C /tmp/tllib-cpp
```

Dans le projet consommateur C++ compatible, utiliser `find_package(tllib CONFIG REQUIRED)` et `target_link_libraries(mon_programme PRIVATE tllib::tllib)` ; configurer avec `cmake -S . -B build -DCMAKE_PREFIX_PATH=/tmp/tllib-cpp`, puis compiler. Le consommateur de référence est dans `tests/consumer/` du commit correspondant. Aucun build de tllib ni environnement Python n'est requis pour consommer ce paquet natif ; un compilateur compatible reste nécessaire pour le programme C++.

À chaque réception de milestone, identifier le commit et le snapshot, conserver durablement les deux artefacts testés (la rétention Actions est limitée), leur provenance et les exemples réellement exécutés depuis l'installation. Les exemples suivent les fonctionnalités publiques reçues, sans simuler des fonctionnalités absentes. Voir [packaging](PYTHON-WHEEL-PACKAGING.md). La publication PyPI et la réception scientifique V1 restent distinctes.
