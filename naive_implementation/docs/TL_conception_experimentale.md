# Tradition Learning — Conception du moteur expérimental Python

**TLC · Référence de travail v0.1 · 19 décembre 2026**

## 1. Objet et périmètre

Construire un instrument expérimental commun pour l'article scientifique fondateur, distinct de tllib, sans modifier les dépôts théoriques ou industriels. Python, bibliothèques éprouvées, simplicité d'utilisation, concurrence dès le départ, persistance entre sessions. L'objectif est d'éprouver l'efficacité informationnelle et computationnelle de TL, sans présumer de résultats positifs. TL est une stratégie d'apprentissage (AAC C11), non un modèle, une architecture ou un optimiseur.

Les décisions ci-dessous consolident les échanges et remplacent les propositions antérieures incompatibles : pas de `best_solution`, pas de population fixe, pas de générations synchronisées, pas de condensation obligatoirement compressive, pas de champ horizon indépendant, pas de Tradition reportée après les expériences.

## 2. Mission, Problème et constitution

Mission = (Entreprise, Population). La Population représente la portée de l'entreprise, incluant les situations non observées ; les propriétés recherchées dans l'horizon peuvent être exprimées si utiles, sans champ indépendant. Le dataset est un échantillon, non la population entière. La formalisation explicite de la population est facultative dans cette réalisation lorsque non exploitée. Le Problème porte sur les inconnues et relations à déterminer ; le Maître peut ignorer la solution. Tâches, modèles, algorithmes, critères et configurations sont des moyens des travaux, pas la Mission elle-même. Plusieurs travaux complémentaires peuvent poursuivre le même problème.

Six responsabilités composables : formulation Mission/Problème, inventaire des ressources utiles, constitution des rôles initiaux, association des Capacités, vérification des conditions disponibles, mise à disposition du système. Pas de formulaire exhaustif ni de pipeline imposé. Les mêmes opérations d'ajout servent à la fondation et à l'évolution. Distinguer constitution structurelle, activité exécutable, apprentissage observé et développement de Tradition.

```python
mission = Mission(enterprise, population=None)
system = TLSystem(mission=mission, problem=problem,
                  master=master, disciples=disciples)
system.run()
```

Signatures illustratives, non API existante. Les objets et fonctions du développeur peuvent fournir directement les ressources et les conditions.

## 3. Entités et huit objets

| Type Python | Responsabilité et représentation expérimentale |
|---|---|
| Master | Unité de guidage : sélection, interventions, examen, recrutement, transmission. Peut apprendre de ses Disciples ; pas nécessairement un modèle. |
| Disciple | Unité d'apprentissage autonome, pouvant mobiliser plusieurs modèles et Pratiques. Identité distincte de ses ressources. |
| Community | Entité scientifique reconnue ; participations et examens collectifs expérimentaux désormais réalisés, qualification scientifique différée. Aucun substitut par un scheduler ou une cohorte. |
| Message | Contenu transmis, notamment extrait de dataset (batch de 3, 20 ou autre taille). Source complète distincte du Message. |
| Principle | Relation, propriété ou connaissance susceptible de guider ; expressions, fonctions, contraintes, équations ou supports disponibles. |
| Value | Orientation évaluative ; classe prévue, exploitation approfondie différée. Ni loss ni poids automatiquement. |
| Virtue | Disposition durable ; classe prévue, exploitation approfondie différée. Ni score isolé ni régularisation automatiquement. |
| Capacity | Possibilité mobilisable dans un contexte ; distincte du simple identifiant d'une fonction. |
| Competence | Maîtrise actualisée et examinée ; résultats et manifestations contextualisés. |
| Practice | Moyen configurable, réutilisable et transmissible ; composition des opérations et conditions d'apprentissage. |
| LivedExperience | Acquis intégrés et supports accessibles (poids, représentations, états appris) ; pas un simple journal ni tout checkpoint. |

Instanciation progressive lorsqu'un objet intervient ; pas de huit objets vides par Disciple. Contenu potentiellement implicite, distribué ou non interprétable. Ne pas attribuer arbitrairement une catégorie scientifique à un contenu opaque. Le schème est un terme de travail pour un contenu représentationnel interne acquis/modifié, distinct de ses supports ; pas de neuvième objet ni d'extracteur universel.

## 4. Pratiques : unité réutilisable d'apprentissage

Une Pratique peut englober configuration, algorithme, critère, mécanisme de modification, organisation des données, contraintes, opérations, conditions, feedback et ressources. Aucun champ n'est universellement obligatoire. Elle peut être exploratoire, analytique, interactive, non supervisée ou supervisée. Distinguer définition réutilisable, instance contextualisée, réalisation effective et résultat. Le Cadre pratique rassemble les moyens et conditions accessibles, sans douze champs imposés.

```python
practice = Practice(algorithm=algorithm, criterion=criterion,
                    optimizer=optimizer, configuration=config)
```

Conserver les instances utiles, leurs dépendances exécutables, versions, contexte, résultats et provenance, indépendamment du Disciple. Un nouveau Disciple peut réutiliser, adapter ou combiner une Pratique éprouvée sans refaire toute la recherche. Un succès antérieur ne garantit pas le transfert. Les états d'optimiseur et de modèle sont distincts de la définition réutilisable. Les fonctions personnalisées doivent rester résolubles après redémarrage (module/version/configuration ou mécanisme natif approprié) ; ne pas promettre la sérialisation universelle des closures.

## 5. Relations, collectifs et évolution

Six relations entre entités : Maître–Disciple, Maître–plusieurs Disciples, Maître–Maître, Disciple–Disciple, Maître–Communauté, Disciple–Communauté. Les deux dernières disposent désormais de relations dyadiques déclaratives ; leurs transformations scientifiques restent différées. Les 24 relations entité–objet sont réalisées par associations et comportements directs, sans trente classes. Les relations ne sont pas présumées symétriques.

Cohorte : collection Python de Disciples réunis selon une condition, avec un travail collectif effectif. Cross-validation, ensemble, stacking, mutual learning ou coopération peuvent servir ce travail, sans être automatiquement une Cohorte. Génération : filiation, non epoch ni barrière temporelle. Branches et cascades découlent des relations de transmission et de recrutement. Les participants arrivent, partent, échouent, contribuent et peuvent devenir relais. Promotion par critère expérimental fourni (performance, rappel ou autre), sans prétendre satisfaire les conditions scientifiques complètes du relais. Un relais peut recruter de nouveaux Disciples. Aucune taille fixe : 3, 23 ou 5 000 participants cumulés sont possibles selon ressources ; le nombre ne garantit rien.

## 6. Guidage, transmission et régulation

Le Maître automatise les interventions qu'un développeur ferait habituellement, mais laisse travailler les Disciples entre interventions. Cycles locaux de durée variable, comptes rendus indépendants, demandes et événements ; aucun compte rendu obligatoire après quatre itérations. Les Disciples explorent des modèles, critères, mécanismes et configurations différents, ou des sous-problèmes complémentaires.

| Question | Moyens réutilisables |
|---|---|
| Quelles observations ? | Aléatoire, stratification, curriculum, incertitude, hard examples, clustering, replay, simulation, augmentation. |
| Quand transmettre ? | Arrivée, demande, difficulté, stagnation, découverte, nouveau travail, fin de cycle local. |
| Comment exploiter les Principes ? | PINN, contraintes fortes, pénalités, simulation, architecture informée, invariances, règles, post-traitement. |
| Comment observer ? | Métriques, validation indépendante, erreurs, résidus, coûts, données utilisées, acquis accessibles. |
| Comment adapter ? | Recherche aléatoire/grille/bayésienne, Optuna, PBT, scheduler, transfert, distillation. |
| Comment décider ? | Poursuivre, fournir davantage, corriger, réorienter, promouvoir, retirer ou suspendre selon conditions et budgets. |

Évaluation et régulation classiques réutilisées, sans moteur scientifique TL complet : modèle (loss, métriques, optimiseur), Disciple (travaux et Pratiques), Cohorte (travail collectif), Maître (guidage), système (problème initial). Distinguer évaluation du travail IA, qualification scientifique TL et mesure comparative de l'apport TL. Une mauvaise performance n'interdit pas une contribution utile. Pas de seuil scientifique inventé.

## 7. Tradition, artefacts et consolidation

La Tradition est un héritage vivant, intégré, évolutif et transmissible, distinct de la solution, des poids et d'un corpus. Son support informatique doit être opérationnel dès la première transmission intergénérationnelle. Les générations suivantes exploitent les acquis précédents, pas seulement de nouvelles configurations. Les Disciples peuvent découvrir, produire et transmettre même si le Maître ignore la solution.

Les artefacts sont des productions attribuées susceptibles d'être réutilisées comme Discours : données synthétiques, règles, relations, représentations, productions de simulation ou LLM, modèles ou autres supports lorsque leur statut est justifié. Un checkpoint n'est pas automatiquement un artefact. Le corpus organise les références ; le Livre sacré correspond aux artefacts validés et reconnus (reconnaissance scientifique complète différée). Conserver auteurs, dépendances, origine, contexte et résultats d'examen. Distinguer production, conservation, intégration et transmission effective.

Condensation signifie d'abord réunir et organiser les contenus utiles en un patrimoine accessible, sans perte obligatoire ni fusion des natures. Conservation intégrale, référence, déduplication, transformation, compression ou élimination sont des possibilités distinctes. Distillation, transfert, génération, extraction symbolique, merging compatible et continual learning sont facultatifs. Les données synthétiques enrichissent les sources, mais ne deviennent pas des observations originales indépendantes.

```mermaid
flowchart TD
 A[Maître et ressources initiales] --> B[Disciples concurrents]
 B --> C[Acquis, Pratiques et artefacts]
 C --> D[Examen et consolidation]
 D --> E[Héritage persistant]
 E --> F[Nouveaux Disciples et relais]
 F --> C
 D --> G[Libération des ressources inutiles]
 F --> H[Travail individuel ou collectif sur le Problème]
```

Le diagramme représente des dépendances, non une synchronisation des générations. Avant de retirer un participant, examiner les contenus utiles et vérifier leur accessibilité indépendante. Libérer modèles, optimiseurs, tenseurs et données redondantes lorsque non nécessaires. Garder une trace légère de provenance, sans conserver tous les acteurs actifs. L'héritage peut contenir des Pratiques, Principes, Messages, acquis, Capacités, Compétences et artefacts de natures différentes ; Valeurs et Vertus selon correspondances établies.

## 8. Résolution du Problème initial

Pas de `best_solution` ni de compétition finale de modèles comme finalité. Les travaux peuvent être complémentaires et leurs acquis transmis pendant toute la vie du système. Un Disciple, une Cohorte ou plusieurs participants peuvent produire une solution grâce à l'héritage accumulé. Combinaison, sélection locale, distillation, ensemble, optimisation ou composition symbolique sont des moyens possibles, pas le résultat imposé. La solution peut être incomplète ou absente. L'évaluation porte sur le problème initial, avec validation indépendante ; la Tradition peut continuer après une solution.

```python
result = system.run()
result.solution       # éventuellement absente ou partielle
result.tradition
result.metrics
result.history
```

## 9. Concurrence, ressources et budgets

Pool de workers borné, files d'activités, résultats asynchrones, interventions aux points sûrs. Threads pour coordination et opérations compatibles ; processus pour calcul Python CPU si nécessaire ; bibliothèques natives et CUDA selon disponibilité. Ne pas créer un thread par Disciple. Éviter surallocation CPU/GPU, alias mutables et copies inutiles. Dataset partagé en lecture, modèles mutables isolés sauf coopération explicite, artefacts publiés après stabilisation. Un échec local ne bloque pas les autres. Aucun appel coûteux sous verrou global. Annulation coopérative ; ne pas relancer aveuglément une activité dont l'effet est incertain.

| Option | Défaut proposé |
|---|---|
| target_performance | Aucun objectif numérique inventé |
| promotion_criterion | Explicite ; pas de promotion automatique si absent |
| max_duration | Limite de sécurité configurable, proposition 1 h par session |
| max_generations / max_disciples | Pas de limite scientifique fixe |
| max_observations | Partition d'entraînement disponible |
| max_workers | Selon CPU/mémoire/backend ; GPU prudent, configurable |
| max_training_runs | Non imposé, sous budget de session |
| stop_condition | Plus de travail admissible, budget atteint ou arrêt demandé |

Les valeurs concrètes sont des propositions d'ingénierie, à tester. Comptabiliser observations originales distinctes et accès répétés, synthétiques produites/utilisées, entraînements, temps mural/CPU/GPU, mémoire, production d'artefacts, transmission et consolidation. Compteurs cumulatifs entre sessions et filiations. Épuisement technique ≠ accomplissement de Mission.

## 10. Persistance et sessions d'exécution

Un système TL survit à ses processus Python. Itération, cycle local, session d'exécution et vie du système sont distincts ; génération désigne la filiation. Une session peut s'arrêter, consolider, sauvegarder et libérer ses ressources ; le développeur consulte puis continue ultérieurement. Priorité à la continuation après points sûrs, pas à la reprise exacte au dernier gradient.

```python
system.run(duration="2h")
system.save("experiment_01")
# Autre processus, autre jour
system = TLSystem.load("experiment_01")
system.report()
system.plot()
system.run(duration="3h")
system.save()
```

Quatre usages distincts : consultation sans apprentissage ; continuation du même système ; reprise exacte d'une activité (seulement si état, optimiseur, aléa, position des données et dépendances suffisants) ; réutilisation de l'héritage dans un nouveau système. Sauvegarde automatique aux points sûrs, publication cohérente, contrôle d'intégrité et compatibilité. Les travaux interrompus doivent être signalés, pas présentés comme terminés.

```mermaid
flowchart LR
 A[Session 1] --> B[Consolidation et sauvegarde]
 B --> C[Arrêt et consultation]
 C --> D[Chargement du même système]
 D --> E[Session 2]
 E --> F[Héritage enrichi]
 F --> C
```

## 11. Reporting et organisation des fichiers

```text
experiment_01/
  system/          # mission, problème, identités, relations, travaux en attente
  heritage/        # pratiques, principes, messages, acquis, artefacts, corpus
  executions/
    session_001/   # événements, métriques, ressources, transmissions, figures
    session_002/
  manifest.json    # versions, références et dépendances
```

Journalisation dès les premiers lots : événements horodatés, identifiants, filiations, interventions, configurations, évaluations, erreurs, productions, provenance, coûts et décisions. CSV/Parquet pour mesures, JSON/JSONL ou SQLite pour état et événements, formats natifs pour modèles, PNG/SVG pour graphiques, GraphML pour graphes. Écriture concurrente par file et writer unique ; états volumineux selon politique de conservation. Rapports consultables sans entraînement : performance selon observations originales et calcul, progression locale, transmissions, promotions, contributions, évolution des sources, coûts cumulés. Pas de résultats fictifs présentés comme mesures.

## 12. Inventaire des classes et composants

| Composant | Statut proposé |
|---|---|
| Mission, Problem, TLSystem | Classes de fondation et orchestration |
| Master, Disciple | Classes actives |
| Community | Type scientifique avec participation et examen collectif expérimentaux ; qualification différée |
| Message, Principle, Value, Virtue, Capacity, Competence, Practice, LivedExperience | Huit classes ; instanciation progressive |
| Cohort | Collection contextualisée avec travail commun |
| Tradition, Artifact | Supports de l'héritage et des productions, non objets fondamentaux supplémentaires |
| Budget, RunResult | Structures techniques simples |
| Corpus / Livre sacré | Collection de références et statut de reconnaissance ; classe dédiée seulement si utile |
| Generation, Branch, Cascade | Relations et vues de filiation ; pas de classe obligatoire |
| Guidance, Evaluation, Regulation, Consolidation | Fonctions/politiques composables ; pas de classe obligatoire |
| Resources, persistence, reporting, executor | Modules techniques ; réutiliser les bibliothèques |

Identité, temporalité, contexte, mémoire, finalité, réflexivité et culture sont transversaux ; culture approfondie différée. Rites, phases détaillées, maturation et reconnaissance complète différés. Robustesse et équité : mesures selon protocole, sans bénéfice présumé.

## 13. Organisation du code et réemploi

Proposition de paquet `tl_experimental` (nom non validé) : `entities.py`, `objects.py`, `system.py`, `resources.py`, `execution.py`, `guidance.py`, `heritage.py`, `persistence.py`, `reporting.py`, `tests/`, `experiments/`, `pyproject.toml`. Fusionner les modules si plus simple. Pas de C++/bindings, providers génériques, DSL ou infrastructure industrielle imposée. Python standard, NumPy/SciPy, SymPy, scikit-learn, PyTorch, Optuna/joblib si utiles, Pandas/PyArrow, Matplotlib, NetworkX, psutil, pytest. Pas de réimplémentation des noyaux numériques. Les dépendances lourdes restent facultatives selon expérience.

## 14. Programme de développement et réception

| Lot | Livraison | Test discriminant |
|---|---|---|
| 01 | Fondements, entités, huit objets, Mission/Problème | Constitution minimale, identité distincte du modèle, objets non forcés |
| 02 | Pratiques, ressources, budgets, journalisation et persistance initiale | Pratique sauvegardée et réutilisée dans un autre processus ; accès partagé sûr |
| 03 | Concurrence, apprentissage, transmission, guidage, évaluation | Deux activités réellement concurrentes, rythmes indépendants, adaptation locale, échec isolé |
| 04 | Artefacts, consolidation, Tradition | Contributions accessibles après retrait du producteur, natures et provenance préservées |
| 05 | Relais, cohortes, filiations, renouvellement | Nouveau Disciple exploite effectivement héritage et Pratique ; branches sans barrière globale |
| 06 | Sessions, continuation, résolution et reporting | Arrêt/rechargement/continuation dans processus distinct ; coûts cumulés ; solution absente permise |

Tests unitaires à chaque lot et test intégré sur petit problème avant les quatre expériences. Tester aussi budget concurrent sans dépassement évitable, dépendance manquante, sauvegarde interrompue, partition de test inaccessible au guidage, absence de promotion sans critère, libération effective de ressources, consultation sans apprentissage. Ne pas confondre tests logiciels et conformité scientifique complète.

## 15. Campagne expérimentale

N01 : advection, régression avec loi explicite. N02 : California Housing, régression sans loi explicite fournie. N03 : oscillateur amorti, génération avec loi explicite. N04 : MNIST/Fashion-MNIST, génération sans loi explicite fournie. Un moteur commun, pas quatre versions de TL. Comparer conventionnel, apprentissage informé sans TL et TL, avec mêmes possibilités pertinentes de recherche, parallélisme, simulation, transfert et distillation. Partitions indépendantes, budgets comparables, graines et répétitions, comptabilité complète des coûts de formation de l'héritage et de son exploitation. Ablations proposées : sans héritage, sans réutilisation des Pratiques, sans artefacts, selon faisabilité. Mesurer performance, généralisation, observations originales, coût individuel et cumulatif, effet de transmission, stockage. Une économie d'un facteur dix est une hypothèse, non un résultat. Aucun résultat expérimental établi à ce stade.

## 16. Référencement et limites

Autorité théorique : *Tradition Learning - main.pdf* (manuscrit du projet). Références de conception et réalisation déjà consultées par sections au cours des échanges : dépôt [tllib-specs](https://github.com/Tradition-Learning-Community/tllib-specs), notamment :

- [Fondements : Mission, entités, huit objets et Tradition](https://github.com/Tradition-Learning-Community/tllib-specs/blob/main/docs/pre_implementation_design/fondements/MISSION_ENTITES_HUIT_OBJETS_ET_TRADITION.md) ; [Schèmes](https://github.com/Tradition-Learning-Community/tllib-specs/blob/main/docs/pre_implementation_design/fondements/SCHEMES_NOTES_DE_TRAVAIL.md).
- [Conception générale](https://github.com/Tradition-Learning-Community/tllib-specs/tree/main/docs/pre_implementation_design/conception) ; [Études de réalisation](https://github.com/Tradition-Learning-Community/tllib-specs/tree/main/docs/pre_implementation_design/etudes_appartenance_et_realisation).
- [Pratique et Expérience vécue](https://github.com/Tradition-Learning-Community/tllib-specs/blob/main/docs/pre_implementation_design/conception/objects/PRATIQUE_ET_EXPERIENCE_VECUE_FORMALISATION_COMPUTATIONNELLE.md) ; [Pratique](https://github.com/Tradition-Learning-Community/tllib-specs/blob/main/docs/pre_implementation_design/etudes_appartenance_et_realisation/objects/PRATIQUE.md).
- [Constitution](https://github.com/Tradition-Learning-Community/tllib-specs/blob/main/implementation/system/CONSTITUTION.md) ; [Modèle](https://github.com/Tradition-Learning-Community/tllib-specs/blob/main/implementation/foundations/MODEL.md) ; [Ressources](https://github.com/Tradition-Learning-Community/tllib-specs/blob/main/implementation/foundations/RESOURCES.md).
- [Transmission](https://github.com/Tradition-Learning-Community/tllib-specs/blob/main/implementation/system/TRANSMISSION.md) ; [Collectifs](https://github.com/Tradition-Learning-Community/tllib-specs/blob/main/implementation/system/COLLECTIVES.md) ; [Opérations](https://github.com/Tradition-Learning-Community/tllib-specs/blob/main/implementation/system/OPERATIONS.md).
- [Activités](https://github.com/Tradition-Learning-Community/tllib-specs/blob/main/implementation/mechanisms/ACTIVITIES.md) ; [Examen](https://github.com/Tradition-Learning-Community/tllib-specs/blob/main/implementation/mechanisms/EXAMINATION.md) ; [Recherche](https://github.com/Tradition-Learning-Community/tllib-specs/blob/main/implementation/mechanisms/SEARCH.md).
- [Tradition et continuité](https://github.com/Tradition-Learning-Community/tllib-specs/blob/main/implementation/system/TRADITION.md) ; [Expérimentation](https://github.com/Tradition-Learning-Community/tllib-specs/blob/main/implementation/verification/EXPERIMENTATION.md).

Les liens pointent vers main, susceptible d'évoluer. Cette consolidation n'est pas une revue exhaustive du manuscrit ou des contrats. Les décisions de périmètre proviennent des échanges ; signatures, découpage, formats et valeurs techniques restent proposés. Les politiques de sélection/intégration des acquis, les critères de promotion et la résolution du problème doivent être concrétisés par des fonctions et tests. Aucun dépôt ni manuscrit n'est modifié par ce document.

