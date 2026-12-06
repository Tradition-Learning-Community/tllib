# Fondations communes

Le développement suit le [programme de développement](ISSUE-PLAN.md).

Les contributions réutilisent les fondations existantes : identités,
Result/Error, ArrayView, contrats partagés, registry, providers,
ExecutionContext, bindings et outils de conformité.

Les extensions communes sont réalisées et vérifiées par leurs
contributions propriétaires.

Une contribution peut avancer lorsque ses dépendances sont disponibles
ou que les interfaces nécessaires sont stabilisées. La fermeture
administrative d'un milestone n'est pas un préalable au développement.

Les tests indépendants des consommateurs peuvent être préparés en
parallèle. Les doubles de test ne remplacent pas les intégrations réelles.

Les choix communs suivent les [ADR](../adr/) et le
[contrat produit](PRODUCT-CONTRACT.md).

Les critères de qualification figurent dans
[READINESS-AND-GOVERNANCE.md](READINESS-AND-GOVERNANCE.md).
