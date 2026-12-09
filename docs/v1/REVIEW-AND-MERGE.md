# Revue, acceptation et fusion — préparation V1 de tllib

Autorité de gouvernance : **Tradition Learning Community ASBL**, conformément à [GOVERNANCE.md](../../GOVERNANCE.md). Cette procédure concerne les contributions logicielles à `tllib`, sous Apache-2.0 et DCO 1.1. L'autorité scientifique et normative reste exclusivement `tllib-specs`.

## Qui examine quoi

- **Mainteneur habilité par la gouvernance de l'ASBL** : valide le périmètre, la provenance, les preuves, le respect du processus et l'opportunité de fusion. Une approbation d'une personne non autorisée à fusionner n'accorde pas automatiquement ce droit.
- **Relecteur technique adapté à la surface** (C++20/runtime, Python/typing/lifetime, tooling/specs, sécurité/CI, documentation) : examine les interfaces publiées, le modèle mémoire, les erreurs, les versions, les dépendances, la conformité aux ADR et les tests. Une PR touchant une interface commune demande la revue des mainteneurs concernés avant fusion.
- **Revue scientifique quand des TLC-FC sont consommées** : compare les comportements observables, erreurs, préconditions, acceptations positives et négatives à `contract.json`, `acceptance.json` et aux contrats partagés **du SHA verrouillé**. Le relecteur ne peut ni ajouter une obligation normative ni inventer une science absente du handoff. Un blocage est traité dans `tllib-specs` avec blocker logiciel ciblé.
- **Revue de sécurité / compatibilité** : nécessaire lorsqu'une PR modifie les frontières de confiance, la mémoire/lifetime, les providers externes, le packaging, les versions, un format ou un snapshot. Exiger tests de rejet et migration si la compatibilité évolue.

Aucun nombre fixe d'approbations ni identité de CODEOWNER ne sont prétendus configurés automatiquement dans GitHub. Avant la fusion, le mainteneur responsable doit vérifier les règles réellement actives sur `main` ; si une protection est absente ou inaccessible, appliquer ces contrôles **manuellement et le déclarer**, sans prétendre que GitHub les impose.

## Conditions de fusion

1. Issue tllib autoritaire, périmètre circonscrit, dépendances réelles satisfaites. Contribution et parent s'il existe, IDs TLC-FC lorsqu'applicables ; interfaces convenues pour le travail indépendant et raccords réels éprouvés avant intégration.
2. Commits de leurs auteurs signés DCO (`Signed-off-by:`), ou attestation historique nominative revue selon la disposition transitoire ci-dessous ; droits/licences tiers et NOTICE préservés. Les auteurs ne cèdent **pas** leurs copyrights à l'ASBL par cette procédure ; aucun CLA systématique.
3. Snapshot immuable identifié par SHA exact lorsque la PR consomme la science. Tout changement du snapshot fait l'objet du diff offline `specs_sync.py`, de la validation scientifique/compatibilité et d'une PR de lock distincte.
4. Les commandes pertinentes ont été **exécutées** et leurs résultats sont présents dans la PR. Pour C++ : build/CTest, consommateur externe si package ; pour Python : installation/wheel/typing, erreurs/lifetime/parité ; pour tooling : tests négatifs, provenance et déterminisme ; pour domaine : chaque acceptance applicable liée à un test réellement réussi. Pas de `covered` sans preuve.
5. Les checks effectivement déclenchés par les filtres de fichiers sont verts. Une PR docs-only peut n'avoir **aucun** job de compilation ; les mainteneurs relisent les liens/commandes, sans exiger un job absent, sans désactiver une protection, ni considérer « aucun job » comme un succès de compilation.
6. Aucune vulnérabilité sensible, secret, contenu tiers incompatible ou risque majeur non traité ; limites et travaux différés explicites. Les problèmes de sécurité sensibles utilisent [SECURITY.md](../../SECURITY.md).
7. L'approbation technique et, si applicable, scientifique précède la fusion. Une PR bloquée reste ouverte ; ne jamais masquer un échec en désactivant un contrôle requis.

## Après la fusion

- Attendre la confirmation GitHub que la PR est **fusionnée** dans `main` et identifier le commit effectivement fusionné.
- Fermer l'issue avec `completed` et les liens PR/commit seulement si **tous** ses critères sont satisfaits. Une PR documentaire ne clôt pas un travail demandant des tests ou une implémentation.
- Une issue remplacée est fermée `not planned` ou `duplicate` avec justification, sans fermer artificiellement les tâches réelles.
- Requalifier `status:ready` ou `status:blocked` après changement de dépendance. Le contrat corrigé d'EXPANSION-014 est publié en amont ; [#292](https://github.com/Tradition-Learning-Community/tllib/issues/292) a vérifié et adopté le snapshot certifié, et [#231](https://github.com/Tradition-Learning-Community/tllib/issues/231) réalise le contrat adopté. Ne pas rouvrir le blocker normatif historique.
- Les recettes du [programme](ISSUE-PLAN.md) reçoivent les réalisations cumulées ; elles ne qualifient pas automatiquement les contributions restantes. Le gate final [DEFINITION-OF-DONE.md](DEFINITION-OF-DONE.md) reste distinct de la qualification progressive.

## Rôles contributeurs et limites

Une personne peut contribuer uniquement à la documentation, QA et outillage Python sans connaître tout le C++. La sélection de tâche suit [CONTRIBUTOR-QUICKSTART.md](CONTRIBUTOR-QUICKSTART.md). Le label `good first issue` exige un périmètre autonome, des tests et aucune décision scientifique ou architecturale ouverte ; ne pas l'ajouter à un lot complexe pour attirer des contributeurs.

Les restrictions GitHub (protections, status checks requis, règles CODEOWNERS) doivent être **relues via une vue administrateur**. Le contrôle historique par l'intégration a reçu HTTP 403 ; il ne constitue pas une preuve de l'état actuel des protections. Si leur configuration n'est pas accessible, le signaler et appliquer les contrôles manuels prévus.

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
