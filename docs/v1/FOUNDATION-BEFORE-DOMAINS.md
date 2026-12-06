# Fondations communes

Le développement suit le [programme de développement](ISSUE-PLAN.md).

Les contributions réutilisent les fondations existantes : identités,
Result/Error, ArrayView, contrats partagés, registry, providers,
ExecutionContext, bindings et outils de conformité.

Les extensions communes sont réalisées et vérifiées par leurs
contributions propriétaires.

## Responsabilités des primitives communes

La répartition des 41 primitives suit [ORGANISATION.md](https://github.com/Tradition-Learning-Community/tllib-specs/blob/ef3c7b6db8c99046011caa406bbcc9074d2f3ded/implementation/ORGANISATION.md#correspondances-de-réalisation) et les contrats de réalisation des fondations et mécanismes. Le propriétaire fournit l'interface commune et ses tests ; les consommateurs réalisent les comportements propres à leurs contrats.

| Primitives | Interface | Propriétaire | Consommateurs et raccords principaux |
| --- | --- | --- | --- |
| PC01–04 | Identité, résolution, révision, association | [#288](https://github.com/Tradition-Learning-Community/tllib/issues/288) | #289, #294, #298, #346, #348 |
| PC05 | Composition, collection, vue commune | [#342](https://github.com/Tradition-Learning-Community/tllib/issues/342) | #288, #289, #343, #309, #311 |
| PC06 | Résultat, disponibilité, erreur | [#340](https://github.com/Tradition-Learning-Community/tllib/issues/340) | Toutes les surfaces natives et Python |
| PC07 | Repères, intervalles, précédence | [#342](https://github.com/Tradition-Learning-Community/tllib/issues/342) | #288, #346, #311, #312, #350 |
| PC08 | Supports numériques et représentations | [#342](https://github.com/Tradition-Learning-Community/tllib/issues/342) | #340 : garanties des vues ; #345 : adaptation |
| PC09–11 | Compatibilité, expression, contrat d'opération invocable | [#342](https://github.com/Tradition-Learning-Community/tllib/issues/342) | #289, #343, #344, #295, #296, #350 |
| PC12–16 | Composition pure, algèbre, réduction, distances, statistiques | [#343](https://github.com/Tradition-Learning-Community/tllib/issues/343) | Calculs locaux, #309, #311, #350 |
| PC17–18 | Graphes et calcul spectral | [#309](https://github.com/Tradition-Learning-Community/tllib/issues/309) | #308, #310, #324, #326 |
| PC19–20 | Dérivation, intégration et évolution de modèle | [#350](https://github.com/Tradition-Learning-Community/tllib/issues/350) | #311, #312, #316 |
| PC21–22 | Histoires et opérations sur noyaux | [#311](https://github.com/Tradition-Learning-Community/tllib/issues/311) | #301, #348, #314, #329 |
| PC23–25 | Accès, capacités opératoires, propriétaires et alias | [#289](https://github.com/Tradition-Learning-Community/tllib/issues/289) | #294, #302, #345, #352, #353 |
| PC26 | Adaptation des représentations hôtes | [#345](https://github.com/Tradition-Learning-Community/tllib/issues/345) | #294, #302, #319, #352 |
| PC27 | Invocation externe | [#289](https://github.com/Tradition-Learning-Community/tllib/issues/289) | #341 : registre/token partagé ; #351 : réconciliation |
| PC28 | Occurrence et contexte d'activité | [#346](https://github.com/Tradition-Learning-Community/tllib/issues/346) | #302, #311, #352 |
| PC29 | Examen de conditions et propriétés | [#344](https://github.com/Tradition-Learning-Community/tllib/issues/344) | #347, #318, #352 et examens scientifiques |
| PC30 | Observation et contribution attribuées | [#346](https://github.com/Tradition-Learning-Community/tllib/issues/346) | #301, #347, #352, #323 |
| PC31, PC33 | Sollicitation et conduite | [#352](https://github.com/Tradition-Learning-Community/tllib/issues/352) | #302, #315, #320–#322, #356 |
| PC32 | Décision contextualisée | [#347](https://github.com/Tradition-Learning-Community/tllib/issues/347) | #290, #315, #320, #323 |
| PC34 | Publication locale cohérente | [#290](https://github.com/Tradition-Learning-Community/tllib/issues/290) | #294, #348, #351, #352 |
| PC35 | Réconciliation des effets externes | [#351](https://github.com/Tradition-Learning-Community/tllib/issues/351) | #302, #352, #329, #355, #356 |
| PC36 | Recherche et optimisation contraintes | [#318](https://github.com/Tradition-Learning-Community/tllib/issues/318) | Opérations de recherche et sélection compatibles |
| PC37 | Isolation des situations | [#353](https://github.com/Tradition-Learning-Community/tllib/issues/353) | #307, #322, #355, #338 |
| PC38 | Validité et réemploi de résultats | [#349](https://github.com/Tradition-Learning-Community/tllib/issues/349) | #311, #329, #352 |
| PC39–41 | Capture, encodage, dépendances portables | [#329](https://github.com/Tradition-Learning-Community/tllib/issues/329) | #355, #356, #357 : usages de restitution |

PC07 est livré comme moyen commun dans #342 : #312 traite les échelles et les expressions scientifiques du domaine Temporalité, sans être un préalable à l'accès historique ni à l'intégration numérique. PC11 est défini dans #342 ; #289 mobilise les opérations externes et #343 les compositions pures. Un contrat de représentation n'impose ni appel externe ni nouvelle implémentation du runtime.

Les raccords ci-dessus désignent les interfaces consommées, pas des dépendances à la totalité du travail de chaque issue. Les signatures et tests de frontière sont convenus avec les consommateurs avant l'intégration.

Une contribution peut avancer lorsque ses dépendances sont disponibles
ou que les interfaces nécessaires sont stabilisées. La fermeture
administrative d'un milestone n'est pas un préalable au développement.

Les tests indépendants des consommateurs peuvent être préparés en
parallèle. Les doubles de test ne remplacent pas les intégrations réelles.

Les choix communs suivent les [ADR](../adr/) et le
[contrat produit](PRODUCT-CONTRACT.md).

Les critères de qualification figurent dans
[READINESS-AND-GOVERNANCE.md](READINESS-AND-GOVERNANCE.md).
