# V1 — Gouvernance des issues et ouverture aux contributeurs

Statut : **politique de gouvernance des contributions V1**. Le [programme de développement](ISSUE-PLAN.md) identifie les contributions actives ; les protections GitHub et les qualifications individuelles sont vérifiées séparément.
Autorité de gouvernance du projet : **Tradition Learning Community ASBL** (voir `GOVERNANCE.md`). tllib reste autoritaire pour le logiciel, tllib-specs pour les décisions scientifiques. Contributions sous Apache-2.0 avec DCO 1.1, droits des auteurs préservés (voir `LICENSE`, `NOTICE`, `DCO`).
Le document ne prétend pas que les gates techniques ont déjà été exécutés.

Voir également [la classification GitHub des huit composants](ISSUE-CLASSIFICATION.md), qui complète cette politique sans modifier le découpage des issues.

## Taxonomie minimale

Une issue ouverte porte exactement un label de type :
`type:epic`, `type:domain`, `type:tlc-fc`, `type:task`, `type:blocker`.
Une ou plusieurs aires techniques existantes : `area:cpp`, `area:python`, `area:runtime`,
`area:specs`, `area:docs`, `area:ci`, `area:release`.
Une ou plusieurs **responsabilités** : `component:core`, `component:runtime`, `component:python`, `component:interop`, `component:conformance`, `component:performance`, `component:build`, `component:docs`.
Les composants sont attribués selon les responsabilités de la contribution, y compris les surfaces Python et les travaux transversaux.
Au plus un état de travail : `status:blocked` ou `status:ready`. Une issue sans ces labels reste à qualifier ; elle n'est pas bloquée par défaut.
`good first issue` n'est attribué qu'à une tâche autonome et testable.

Des labels sont **des états administratifs**, jamais une preuve de conformité ;
les labels ne doivent pas être créés dans tllib-specs pour des tâches logicielles.
**Milestones :** les jalons du [programme de développement](ISSUE-PLAN.md)
regroupent des résultats fonctionnels vérifiables. Ils ne constituent pas
des barrières administratives au travail parallèle.

## Licence et contribution

L'association détient la responsabilité du projet et de ses publications. Elle n'acquiert pas automatiquement les droits d'auteur de toutes les contributions ; toute cession exige un accord distinct. Le prérequis de publication de la licence est **terminé** : #263, PR #264. `LICENSE`, `NOTICE`, `DCO` et `GOVERNANCE.md` sont intégrés à `main`. Ce préalable juridique est **distinct** des gates de CMake, des labels et de conformité scientifique.

## Contrat d'une issue prête

L'issue `status:ready` satisfait **toutes** ces conditions :
1. elle appartient au dépôt autoritaire et a un périmètre unique et stable ;
2. dépendances applicables terminées ou interfaces contractuellement gelées ;
3. snapshot/identifiants du handoff précisés si la tâche touche la science ;
4. intrants, extrants, erreurs et critères d'acceptation non ambigus ;
5. points de variation et dépendances externes explicités ;
6. tests/preuves reproductibles prévus sans demander au contributeur
   de résoudre une décision d'architecture ou une question normative ;
7. propriétaire/reviewer de décision identifié par la gouvernance du projet ;
8. aucun blocker scientifique ouvert ne concerne la partie exécutable.

Une contribution peut contenir plusieurs ensembles autonomes de comportements. Qualifier les ensembles au fur et à mesure avec le mainteneur et Scientific Conformance (C05) ; fournir les entrées, résultats, erreurs, acceptances exactes et interfaces nécessaires. Un blocage est limité au comportement concerné ; la réception de l'issue exige tous ses ensembles et leurs raccords. Ne pas modifier l'attribution des TLC-FC pour contourner un blocage. Pour EXPANSION-014, [#292](https://github.com/Tradition-Learning-Community/tllib/issues/292) a livré l'adoption du snapshot corrigé ; [#231](https://github.com/Tradition-Learning-Community/tllib/issues/231) porte son implémentation.

## Format d'une issue de contribution

- Autorité, contribution du programme, composant responsable et appuis ; interfaces nécessaires au travail et raccords à éprouver (liens GitHub).
- Référence de conception épinglée si pertinente ; snapshot scientifique effectivement verrouillé, SHA complet et version du handoff pour les preuves normatives.
- Identifiants TLC-FC et contrats partagés exacts, si pertinents.
- Obligations observables : comportements requis et interdits.
- Surfaces : C++ / Python / fournisseur / documentation.
- Preuves : commande et rapport d'acceptation / tests / comparaison.
- Risques : tolérances, déterminisme, précision, mémoire, sécurité.
- État : ready/blocked et raison ; critères de fermeture vérifiables.

## Qualification et travail parallèle

Les fondations communes et leurs consommateurs figurent dans [FOUNDATION-BEFORE-DOMAINS.md](FOUNDATION-BEFORE-DOMAINS.md) ; le programme et chaque issue portent les dépendances actuelles. Les interfaces stabilisées permettent le développement et les tests indépendants avant l'intégration sur les fournisseurs réels. La réception d'un milestone ne constitue pas une barrière administrative à un autre travail.

Les preuves de préparation anciennes restent consultables dans [l'audit de phase C](PHASE-C-AUDIT-2026-10-31.md) et le [registre archivé](PREPARATION-STATUS.md). Elles ne fixent plus le graphe des contributions actives.

## Règles de clôture

Les issues purement décisionnelles peuvent se fermer après adoption de
l'ADR, références croisées et disparition des décisions ouvertes.
Les issues comportant du build, des tests, de l'export CMake, un spike,
des wheels, des scripts ou de la CI **restent ouvertes** jusqu'à preuve
exécutable réelle. Ne jamais cocher un test sur la seule foi d'une politique.
Ne jamais reclasser en `ready` en masse les contributions
avant vérification de toutes leurs dépendances.

## PR et discipline

PR focalisée, sans implémentation scientifique ajoutée en opportuniste ;
preuve du SHA specs et de la population ciblée si applicable.
Changements normatifs scientifiques exclusivement dans tllib-specs avec
revue scientifique et republication. Les décisions techniques sont
versionnées par ADR et revue d'architecture, pas inventées dans une PR
de domaine.

## Historique de l'audit (31 octobre 2026 — ne pas utiliser comme statut courant)

Ce paragraphe reproduit l'état **historique** de la phase C, avant clôture de #261 et avant la taxonomie des huit composants. Au début de la phase C, l'audit GitHub a recensé 225 issues ouvertes : 36 epics domaine, 178 lots, cinq epics techniques/produit, cinq tâches transversales et un blocker scientifique. La clôture justifiée des quatre epics de préparation #234, #236, #240 et #242 ramène ensuite le backlog à 221 issues ouvertes ; l'epic produit #52 reste ouvert. Toutes ont un type et au moins une aire ; **aucun** lot n'a reçu `status:ready` sans revue de sa mini-matrice. Seuls #231 et #177 portent `status:blocked` (blocage scientifique limité à TLC-FC-30-EXPANSION-014). Les milestones n'étaient pas appliqués lors de cet audit. **Cette affirmation est historique : #261 a ensuite été clôturée sans rendre les jalons obligatoires.** Voir [audit détaillé](PHASE-C-AUDIT-2026-10-31.md), [parcours contributeurs](CONTRIBUTOR-QUICKSTART.md) et [revue/fusion](REVIEW-AND-MERGE.md).

**Décision de triage :** la fermeture d'une fondation commune ne constitue pas, à elle seule, une preuve que les entrées/sorties, acceptations et providers de chaque TLC-FC sont prêts. Documenter les critères ciblés de chaque contribution avant toute application de `status:ready`. Les issues sans statut restent à qualifier, pas bloquées par défaut.


## Application actuelle

Le [programme de développement](ISSUE-PLAN.md) définit les contributions
actives et leurs responsabilités.

Les labels `status:ready` et `status:blocked` sont attribués
individuellement. Une issue sans statut reste à qualifier.

La qualification porte sur les interfaces, les dépendances, les
comportements attendus et les preuves applicables.
