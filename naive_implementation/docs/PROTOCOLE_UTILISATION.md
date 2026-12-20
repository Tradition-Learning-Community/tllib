# Protocole général d’utilisation de Tradition Learning

**TLC — Référentiel opérationnel v1.3 — 20 décembre 2026**

Périmètre : utilisation de `tl_experimental` pour constituer, faire fonctionner, évaluer et poursuivre des systèmes TL. Ce document capitalise la campagne exploratoire 001 et enrichit le protocole v1.2. Il ne modifie ni la théorie, ni les contrats, ni le code de la bibliothèque. Il s’applique à toute tâche computationnelle, notamment classification, régression, segmentation, génération, décision et simulation.

## 1. Fondements

Le Maître est une unité de guidance, le Disciple une unité d’apprentissage, la Communauté la troisième entité fondamentale. Un modèle n’est pas un Disciple ; une Cohorte n’est pas une quatrième entité. Les générations expriment la filiation, pas des niveaux synchronisés. La Tradition est un héritage vivant, intégré, évolutif et transmissible, distinct des solutions et artefacts. La Mission peut rester ouverte ; le Maître peut ignorer la solution. Plusieurs solutions individuelles, collectives ou intergénérationnelles peuvent coexister.

Le développeur utilise les classes existantes et fournit les opérations computationnelles, sans reconstruire le moteur ni inventer des conditions scientifiques. Distinguer constitution structurelle, exécution permise, apprentissage constaté et développement de Tradition.

## 2. Constitution

Documenter six responsabilités, non nécessairement séquentielles : Mission et Problème (entrées, sorties, inconnues, exigences) ; inventaire des ressources ; rôles et relations initiaux ; Capacités mobilisables ; conditions scientifiques et limites du prototype ; mise à disposition (identité, version, checkpoint, rapport initial).

Choisir explicitement fondation nouvelle, réutilisation d’une Tradition ou continuation d’un système. Ne pas confondre ces modes avec l’héritage interne. La fondation est minimale et évolutive ; ne pas créer artificiellement tous les objets ou participants.

### 2.1. Maître initial et contenus disponibles

Instancier les classes existantes Mission, Problem, Master, Disciple et TLSystem selon les signatures de la version utilisée. Définir les responsabilités, relations et politiques de guidance des instances, sans assimiler un modèle à un acteur. Examiner systématiquement les huit catégories d'objets du Maître initial et identifier les contenus réellement disponibles, leur provenance, leurs conditions et leurs usages possibles. Cet inventaire n'est pas une obligation de possession : une catégorie peut être absente au départ, y compris les Principes, Capacités ou Expériences vécues. Ne créer aucune instance vide pour compléter une grille. Une activité particulière ne démarre que si ses propres préconditions sont réunies.

| Classe | Contenu initial possible, si disponible |
|---|---|
| Message | Observations, portions de données, informations transmissibles |
| Principle | Relations, propriétés ou connaissances pertinentes déjà établies |
| Value | Orientations évaluatives dont la correspondance est établie |
| Virtue | Dispositions durables dont la correspondance est établie |
| Capacity | Possibilités mobilisables dans un contexte |
| Competence | Maîtrises actualisées et examinées |
| Practice | Moyens configurables, exécutables, réutilisables et transmissibles |
| LivedExperience | Acquis intégrés et supports accessibles issus d'activités antérieures |

Pour les Pratiques disponibles, préciser selon pertinence opérations, algorithmes, modèles, architectures, critères, mécanismes de modification, configurations, organisation des données, contraintes, feedback, ressources et conditions. Distinguer définition réutilisable, instance contextualisée, réalisation et résultat. Le Maître peut disposer de plusieurs Pratiques sans connaître la solution. Les Disciples peuvent les adapter, composer ou en découvrir de nouvelles.

### 2.2. Acquisition progressive et héritage antérieur

L'absence initiale d'un objet n'interdit pas sa découverte, acquisition, examen ou transmission ultérieure. Les premiers Disciples mobilisent les contenus effectivement disponibles ; leurs acquis peuvent enrichir le patrimoine accessible aux suivants. Les relais, cohortes, branches, artefacts et générations apparaissent selon les activités et politiques, sans scénario de filiation imposé ni auteur de solution prédéterminé.

Une Expérience vécue peut apparaître après les premiers apprentissages ou être accessible dès la fondation à partir d'acquis antérieurs d'un autre participant ou d'une source externe. Le transfer learning peut fournir un moyen computationnel de mobilisation de tels acquis (par exemple des représentations ou poids préentraînés), mais un modèle préentraîné ou un transfert de poids n'est pas automatiquement une Expérience vécue ni une Tradition. Documenter origine, nature, contexte, conditions de réutilisation et effet ; ne pas attribuer au Maître une activité qu'il n'a pas réalisée. Distinguer importation d'acquis externes, réutilisation d'une Tradition et transmission interne. Pour la comparaison, donner au témoin un accès équitable aux mêmes acquis externes et distinguer coûts antérieurs et marginaux.

### 2.3. Périmètre réellement implémenté

Ne pas forcer la Communauté, les Valeurs ou les Vertus pour satisfaire une checklist. La Communauté demeure une entité fondamentale ; le prototype fournit des participations déclaratives et examens collectifs explicites, sans qualification scientifique complète. L'exploitation approfondie des Valeurs et Vertus est différée. Employer les mécanismes disponibles lorsqu'ils sont pertinents et justifiés ; déclarer les absences et limites sans simuler une conformité scientifique. Distinguer catégorie absente, contenu disponible mais non mobilisé, mécanisme non implémenté et activité bloquée par une précondition. Ce sont des distinctions de reporting, non de nouveaux états scientifiques.

## 3. Inventaire AAC

Inventorier les possibilités et conditions, sans imposer toutes les classes : C01 ressources (calcul, mémoire, stockage, communication, énergie, temps) ; C02 sources (empiriques, humaines, scientifiques, environnementales, computationnelles, héritées) ; C03 algorithmes ; C04 modèles (modalité, paramétrisation, détermination, composition, dynamique, évolutivité) ; C05 architectures ; C06 mécanismes ; C07 critères ; C08 familles ; C09 méthodes ; C10 paradigmes ; C11 stratégies.

Identifier les réalités manipulées : objets, instances, informations, paramètres, structures, états, schèmes, capacités acquises, comportements, résultats. Identifier problème, finalité, exigences et conditions imposées. Examiner les opérations de sélection, composition, configuration, instanciation, exécution, transformation, évaluation, optimisation, régulation, conservation et transmission. Ces opérations AAC ne sont pas automatiquement des opérations scientifiques TL.

## 4. Comparaison préparée avant exécution

Avec TL : tout le système, tous les participants et activités, de la constitution à la sortie utilisable. Sans TL : apprentissage conventionnel complet et crédible, incluant les méthodes, optimisations, validations et compositions normalement appropriées. Ne pas comparer chaque Disciple à un témoin ni affaiblir celui-ci.

Figer les données disponibles, partitions, arrivées, connaissances externes, matériel, versions, budgets et critères. Protéger le test indépendant et les réponses de référence. Pour les tâches interactives, fixer les scénarios, accès à l’environnement et budgets d’interactions. Prévoir répétitions indépendantes appariées et graines communes ; justifier leur nombre. Comparer à budget égal et, si pertinent, à performance cible égale ; rapporter les échecs et cibles non atteintes. Étudier séparément la réutilisation d’une Tradition préexistante, avec coûts historique et marginal.

## 5. Guidance et diversité

Distribuer des Messages différents, partiellement communs, progressifs et traçables. Prévoir plusieurs rencontres Maître–Disciple, avec informations nouvelles et déjà rencontrées ; les proportions sont propres à la tâche. Diversifier modèles, algorithmes, architectures, mécanismes, critères, configurations et Pratiques selon leur pertinence. Une maîtrise locale peut être acquise sans consulter toutes les données. Prévoir sélection, régulation et continuation selon des politiques explicites ; ne pas programmer manuellement tous les futurs participants. Éviter la diversité purement nominale.

## 6. Objets fondamentaux et effectivité

Respecter les huit identités scientifiques : Message, Principes, Valeurs, Vertus, Capacités, Compétences, Pratique, Expérience vécue. Un Message peut notamment porter une portion de données ; un Principe une relation ou connaissance ; une Capacité une possibilité mobilisable ; une Compétence une maîtrise examinée ; une Pratique une composition opérante ; une Expérience vécue des acquis et supports intégrés. Ne pas réduire Valeurs et Vertus à des hyperparamètres ni inventer leur réalisation scientifique si le prototype ne la permet pas.

Pour chaque objet pertinent, documenter provenance, contenu, conditions, opération qui le mobilise, effet constaté, examen et transmission. Les objets peuvent apparaître, être découverts ou transformés pendant le fonctionnement. Ne pas créer huit métadonnées artificielles autour d’un modèle. Tester l’effectivité par contrôles appropriés, notamment retrait ou substitution contrôlée d’un contenu lorsque pertinent. Produire et exploiter les artefacts dès les premières activités utiles ; vérifier leurs dépendances, intégrité et lecture réelle. Une déclaration d’usage n’est pas une preuve de maîtrise.

### 6.1. Conventions minimales de réalisation computationnelle

Les correspondances ci-dessous reprennent la conception expérimentale et les champs réels de src/tl_experimental/objects.py. Elles sont des conventions d'utilisation, non des définitions scientifiques exhaustives ni des conversions automatiques.

| Objet / classe | Réalisation minimale possible | Champs Python disponibles |
|---|---|---|
| Message | Portion de dataset ou lot d'assets effectivement transmis au Disciple ; observations, textes, images, tenseurs ou autres contenus selon le domaine. La source complète reste distincte du lot. | content, source |
| Principle | Expression mathématique, fonction, relation, propriété, règle ou contrainte susceptible de guider une activité ; l'adaptateur doit effectivement l'interpréter. | knowledge, support |
| Value | Orientation évaluative explicitée lorsque sa correspondance est justifiée ; exploitation approfondie différée. | orientation |
| Virtue | Disposition durable avec éléments probants lorsque disponibles ; exploitation approfondie différée. | disposition, evidence |
| Capacity | Possibilité computationnelle mobilisable dans un contexte, par exemple appliquer une transformation ou utiliser une méthode disponible ; pas simplement un nom de fonction. | possibility, context |
| Competence | Maîtrise manifestée et examinée dans un contexte, par exemple aptitude démontrée à réaliser une tâche ; pas un score isolé. | mastery, examination, context |
| Practice | Définition réutilisable d'une activité, pouvant réunir opérations, modèle, algorithme, critère, optimiseur, méthodes, configuration et conditions. | operations, configuration, conditions, algorithm, criterion, optimizer, model, methods, derived_from |
| LivedExperience | Acquis d'un apprentissage antérieur ou courant, soutenus par exemple par un tenseur ou ensemble de poids appris, des représentations ou états appris accessibles. | acquisitions, supports, context |

Pour un Message de données, utiliser les mécanismes existants de découpage (batches lorsque compatible) et de guidage ; tracer la source, les observations effectivement reçues et les recouvrements. Ne pas imposer un dataset à toute tâche. Pour un Principe, conserver l'expression et son domaine de validité ; vérifier que la Pratique l'exploite réellement, sans imposer une pénalité ou une architecture particulière. Pour une Expérience vécue, identifier l'acquis et ses supports : un tenseur de poids peut en être une réalisation computationnelle minimale lorsque sa provenance et sa signification sont établies ; tout poids ou checkpoint n'est pas automatiquement une Expérience vécue. Le transfer learning est un moyen possible de mobilisation, pas une équivalence scientifique.

Les classes sont structurelles : instancier un objet ne démontre ni sa qualification ni son effet. Utiliser les champs existants, ne pas inventer de paramètres de constructeur. Les contenus restent facultatifs à la fondation et peuvent apparaître progressivement. Les exemples de correspondance ne limitent pas les modalités ou paradigmes. Ne pas forcer les Valeurs, Vertus ou la Communauté au-delà des mécanismes effectivement implémentés.

## 7. Fonctionnement évolutif

Prévoir des coopérations réelles entre Disciples et cohortes : contributions, composition, dépendances, examen collectif. Une cohorte déclarée ne prouve pas une coopération ; une agrégation numérique ne prouve pas une intégration scientifique. Organiser promotion expérimentale, recrutement automatique selon politiques, branches coexistantes et renouvellement. Ne pas imposer une barrière entre générations ni promouvoir exclusivement selon un score. Préserver les contributions locales, collectives et révisées avec provenance. Une révision n’efface pas automatiquement son prédécesseur.

## 8. Départs et ressources

Prévoir le retrait de Disciples et Maîtres-relais après vérification de leurs acquis et dépendances utiles. Réaffecter les travaux et relations nécessaires. Tester la mobilisation d’un acquis d’un participant retiré sans le restaurer. Distinguer retrait logique et libération physique : références Python, caches, modèles, workers, fichiers temporaires, RAM et VRAM. Mesurer avant et après ; ne pas supprimer arbitrairement l’héritage. Le retrait ne garantit pas à lui seul la libération mémoire.

## 9. API existante

Vérifier les signatures dans la version installée et les exemples du dépôt. Repères : TLSystem, recruit, set_cohort, set_community_participants ; batches, guide, Intervention, PracticeRequest ; Work, Session.run et politiques evaluate/regulate/decide ; Tradition.preserve_productions et preserve_collective_productions ; examine, examine_collectively, integrate, mobilize_object ; collaborate_recorded, promote_experimentally, remove_actor ; Session.set_solution, report, save, inspect, load, reconcile ; Tradition.verify.

Les adaptateurs interprètent les contenus associés via tl_associated_contents et déclarent tl_used_objects, tl_discoveries et tl_transformations selon le contrat de la version. Ne pas injecter les clés réservées. Une nouvelle occurrence nécessite une nouvelle requête. Tester une activité minimale, ses productions, son examen, sa conservation et sa restauration avant une campagne. Les politiques et critères appartiennent à l’expérience. Documenter les anomalies de bibliothèque séparément.

## 10. Fonctionnement en plusieurs sessions — règle opérationnelle centrale

**Un système TL n’est pas un appel à run.** Sa durée de vie peut couvrir plusieurs exécutions, arrêts, inspections, interventions et reprises, y compris sur plusieurs jours. Une campagne peut comporter autant de sessions que nécessaire dans ses conditions et budgets. Ne pas confondre session d’exploitation, activité d’apprentissage, génération et campagne.

### 10.1 Cycle de travail

1. Constituer ou restaurer le système au dernier point sûr, vérifier identité, versions, dépendances, travaux en attente et budget.
2. Préparer les travaux et politiques applicables à la session ; fixer les limites de calcul, durée, concurrence et conditions de pause.
3. Exécuter les activités autorisées. Laisser agir les politiques automatiques de guidance, sélection, régulation, examen, coopération, recrutement et retrait lorsque configurées et permises.
4. Atteindre un point sûr, sauvegarder, produire les rapports et inspecter les résultats, erreurs, ressources et acquis.
5. Décider de poursuivre sans changement, corriger, enrichir, suspendre ou clôturer la campagne. Répéter ce cycle autant que nécessaire. La Tradition et l’identité du système sont conservées lors d’une continuation.

### 10.2 Corrections automatiques

Les politiques explicites du système peuvent adapter les Pratiques, sélectionner d’autres contenus, réguler un travail, proposer une révision, recruter ou arrêter des participants selon les conditions prévues. Enregistrer déclencheur, décision, auteur computationnel, entrées, effets et coût. Les transformations scientifiques candidates restent soumises aux examens applicables ; ne pas confondre correction informatique et reconnaissance scientifique.

### 10.3 Interventions manuelles du développeur

Entre deux sessions, le développeur peut examiner les rapports, corriger un adaptateur ou une configuration, ajuster une politique, fournir une ressource admissible, réparer une erreur, réorganiser des travaux ou décider d’une nouvelle session. Ces interventions ne sont ni interdites ni assimilées à une découverte du Disciple.

Avant intervention : sauvegarder et identifier le checkpoint, le code et les rapports. Documenter raison, modification, auteur, version, conséquences attendues, compatibilité et tests. Après intervention : vérifier les dépendances, tester la correction, enregistrer la nouvelle configuration et reprendre au point sûr. Ne pas modifier directement les checkpoints ni réécrire les résultats historiques. Si une correction rend les anciens résultats non comparables, conserver l’historique et ouvrir une nouvelle série expérimentale ; ne pas mélanger les mesures. Ne jamais injecter les réponses du test ou une solution cachée sous couvert de correction. Appliquer des règles équitables au témoin et comptabiliser les interventions humaines, le temps de développement et les calculs supplémentaires séparément.

### 10.4 Persistance, reprise et incidents

Utiliser les mécanismes natifs : Session.inspect(root) sans désérialisation ; Session.load(root, trusted=True) seulement pour un checkpoint de confiance. Si execution.pending existe, arrêter les autres processus, vérifier les effets externes, puis Session.reconcile(root, trusted=True, effects_checked=True, note=...) selon la procédure du README. La réconciliation repart du dernier checkpoint publié ; elle ne récupère pas les calculs perdus. Ne pas supprimer coordinator.lock ; un seul coordinateur écrit dans un répertoire. Recharger une instance dont le checkpoint a été remplacé. Tradition.verify() vérifie supports et dépendances déclarées, pas la validité scientifique. Ne pas présenter la sauvegarde comme une transaction multifichier. Tracer les échecs, coûts perdus et effets externes.

### 10.5 Notebook et reporting

Le notebook est un poste de travail par étapes, non un script monolithique. Séparer consultation historique, reproduction dans un espace neuf et continuation explicite. Prévoir cellules de préparation, exécution bornée, sauvegarde, inspection, décision manuelle et reprise. Ne pas déclencher automatiquement les sessions suivantes ni écraser une Tradition existante lors de Run All.

À chaque session : rapport natif et expérimental, identité, versions, travaux, population active/cumulée, retraits, filiations, cohortes, contributions, objets conservés/examinés/intégrés/mobilisés, artefacts, solutions, erreurs, budgets et décisions. Utiliser si disponible snapshot(session), export_report et le moniteur documentés dans le README ; activer observe_to avant exécution et utiliser un nouveau journal après restauration. Le journal est diagnostique, pas un mécanisme de récupération. Visualiser évolution des participants, filiation, flux d’héritage, diversité, contributions, performances, coûts, mémoire et stockage. Conserver les rapports par session et un bilan cumulatif.

## 11. Solutions et clôture

Définir avant la campagne les sorties attendues et leurs conditions d’examen. Une sortie peut être un modèle utilisable, une Pratique produisant des modèles, une politique, une construction computationnelle ou plusieurs solutions complémentaires. Identifier l’usage, les dépendances et les limites. Ne pas sélectionner automatiquement le meilleur modèle individuel. Session.set_solution enregistre une proposition ; ne prouve pas la Mission accomplie et n’arrête pas automatiquement le système.

Distinguer fin d’activité, arrêt d’un participant, pause de session, clôture de campagne, solution examinée et Mission accomplie. Conserver plusieurs solutions pertinentes. La clôture d’une campagne ne détruit ni le système ni la Tradition ; permettre continuation et réutilisation.

## 12. Comparaison globale

Mesurer sur le même test indépendant : performance, généralisation, robustesse, observations uniques et accès répétés, sources externes, données générées, interactions, temps mur, CPU/GPU, pic RAM/VRAM, stockage, opérations, essais échoués. Inclure côté TL guidance, coordination, examen, coopération, transmission, conservation et persistance ; côté conventionnel préparation, recherche de configurations, entraînement et validation. Les compteurs natifs ne couvrent pas tous les coûts, notamment coopération et calculs perdus. Instrumenter les deux branches de manière identique ; déclarer les mesures indisponibles.

Fixer avant le test le mode d’exploitation des sorties ; si plusieurs solutions, règle de composition ou portefeuille préétabli. Inclure tout entraînement supplémentaire nécessaire. Un témoin reproduisant la composition découverte par TL est une analyse complémentaire, pas la comparaison principale. Rapporter résultats par répétition, dispersion, différences appariées, incertitude et résultats négatifs. Ne pas généraliser à partir d’une seule campagne.

## 13. Capitalisation de la campagne 001

| Constat | Correction |
|---|---|
| Messages et modèles homogènes | Diversité, recouvrements et arrivées progressives |
| Rencontres uniques | Guidages successifs |
| Artefacts tardifs et redondants | Production précoce et lecture effective |
| Principes et Compétences redondants | Effets distincts et contrôles |
| Coopération tardive | Contributions collectives pertinentes |
| Composition tardive | Création, composition et transmission pendant le fonctionnement |
| Participants permanents | Retraits, renouvellement et mesure mémoire |
| Promotion par seuil RMSE arbitraire | Politique adaptée et explicite |
| Clôture centrée sur validation | Examen au regard de la Mission |
| Comparaison par Disciple | Comparaison globale de bout en bout |
| Risque d’exécution monolithique | Sessions répétées, corrections humaines et automatiques, rapports et reprises |

La campagne 001 a enregistré 94 réalisations, 60 Disciples cumulés, 29 Maîtres-relais, 30 cohortes, 6 générations, 20 artefacts fichiers et 98 intégrations. Elle reste exploratoire ; elle ne démontre ni supériorité générale ni économie de données ou de calcul. Les seuils, médianes et marges empiriques utilisés ne sont pas des règles TL.

## 14. Contrôle et livrables

- [ ] Mission, Problème, sorties et examens définis.
- [ ] Inventaire AAC, conditions scientifiques et version vérifiés.
- [ ] Instances initiales et responsabilités définies ; huit catégories examinées sans instanciation forcée ; Pratiques disponibles décrites ; acquis externes et limites du prototype documentés.
- [ ] Témoin crédible, données et test indépendant préparés.
- [ ] Politiques de guidance, diversité, coopération, promotion, retrait et arrêt configurées.
- [ ] Objets et artefacts opérants, contrôles d’effectivité prévus.
- [ ] Budgets, instrumentation et répétitions définis.
- [ ] Session initiale sauvegardée, reprise et reporting testés.
- [ ] Points d’arrêt, interventions manuelles, corrections automatiques et journal de décisions prévus.
- [ ] À chaque reprise : compatibilité, intégrité, coûts et historique vérifiés.
- [ ] À la clôture : sorties, rapports, résultats bruts, code, environnement, Tradition et checkpoint archivés.

Rangement suggéré : protocol.md, config/, operations/, policies/, data_manifest/, tl_run/, baseline_run/, reports/, experiment.ipynb. Convention non imposée par le moteur.

## Références

- README et docs/TL_conception_experimentale.md, docs/E06_SCOPE.md, exemples continuation, endurance, operating_heritage, inherited_revision, branching_heritage et collective_heritage de cette branche.
- Campagne 001 : TL_Campagne_001.ipynb, protocole et scripts historiques, rapports et closure_results.json (archives expérimentales distinctes).
- Anatomie de l’apprentissage computationnel (AAC).
- Manuscrit Tradition Learning - main.pdf ; https://github.com/Tradition-Learning-Community/tllib-specs ; https://github.com/Tradition-Learning-Community/tllib. Ces autorités ne sont pas remplacées par le présent protocole.

Historique : v1.0, capitalisation initiale ; v1.1, renforcement explicite des sessions, interventions, corrections, reporting et reprise selon le README de la branche. v1.2, constitution explicite mais non exhaustive du Maître initial, acquisition progressive, acquis externes et limites du prototype. v1.3, conventions minimales et champs Python vérifiés dans objects.py. Application intégrale à éprouver lors d’une nouvelle campagne comparative.
