# Classification des contributions

Les contributions sont accessibles depuis le [programme de développement](ISSUE-PLAN.md) et les [issues ouvertes](https://github.com/Tradition-Learning-Community/tllib/issues?q=is%3Aissue+is%3Aopen). Choisir un composant ou un résultat à livrer, puis vérifier le périmètre, les interfaces et la qualification de la contribution.

## Composants

| Label | Responsabilité |
| --- | --- |
| [`component:core`](https://github.com/Tradition-Learning-Community/tllib/issues?q=is%3Aissue+is%3Aopen+label%3Acomponent%3Acore) | Moteur et API C++ |
| [`component:runtime`](https://github.com/Tradition-Learning-Community/tllib/issues?q=is%3Aissue+is%3Aopen+label%3Acomponent%3Aruntime) | Runtime et providers |
| [`component:python`](https://github.com/Tradition-Learning-Community/tllib/issues?q=is%3Aissue+is%3Aopen+label%3Acomponent%3Apython) | API Python et bindings |
| [`component:interop`](https://github.com/Tradition-Learning-Community/tllib/issues?q=is%3Aissue+is%3Aopen+label%3Acomponent%3Ainterop) | Données et interopérabilité |
| [`component:conformance`](https://github.com/Tradition-Learning-Community/tllib/issues?q=is%3Aissue+is%3Aopen+label%3Acomponent%3Aconformance) | Conformité scientifique |
| [`component:performance`](https://github.com/Tradition-Learning-Community/tllib/issues?q=is%3Aissue+is%3Aopen+label%3Acomponent%3Aperformance) | Performance |
| [`component:build`](https://github.com/Tradition-Learning-Community/tllib/issues?q=is%3Aissue+is%3Aopen+label%3Acomponent%3Abuild) | Build, CI et distribution |
| [`component:docs`](https://github.com/Tradition-Learning-Community/tllib/issues?q=is%3Aissue+is%3Aopen+label%3Acomponent%3Adocs) | Documentation |

Les labels `area:*` identifient les surfaces techniques.
Les labels `type:*` identifient la nature du travail.

[`status:ready`](https://github.com/Tradition-Learning-Community/tllib/issues?q=is%3Aissue+is%3Aopen+label%3Astatus%3Aready) indique une contribution qualifiée. [`status:blocked`](https://github.com/Tradition-Learning-Community/tllib/issues?q=is%3Aissue+is%3Aopen+label%3Astatus%3Ablocked) indique un obstacle identifié. [Les contributions sans ces labels](https://github.com/Tradition-Learning-Community/tllib/issues?q=is%3Aissue+is%3Aopen+-label%3Astatus%3Aready+-label%3Astatus%3Ablocked) restent à qualifier ; elles ne sont pas bloquées par défaut.

Les issues peuvent porter plusieurs composants. Pour Python, la répartition des surfaces figure dans [#291](https://github.com/Tradition-Learning-Community/tllib/issues/291) et dans les contributions fonctionnelles ; les fondations partagées sont attribuées dans [FOUNDATION-BEFORE-DOMAINS.md](FOUNDATION-BEFORE-DOMAINS.md).

Voir les [composants](COMPONENTS-AND-CONTRIBUTION.md)
et les [règles de qualification](READINESS-AND-GOVERNANCE.md).
