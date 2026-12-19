# Plan d'implémentation de Tradition Learning

Branche : naive-implementation. Paquet : tl_experimental (Python >= 3.10).
Référence : [conception expérimentale v0.1](TL_conception_experimentale.md).
Prototype non normatif, isolé du moteur C++20.

## Organisation cible
src/tl_experimental/ : entities, objects, system, resources, execution, guidance, heritage, persistence, reporting.
tests/ : unit, integration, experimental ; examples/ ; experiments/N01_advection, N02_california_housing, N03_damped_oscillator, N04_image_generation.
Créer les modules selon les besoins, sans infrastructure prématurée.

## Lots et réception
1. Fondations : Mission, Problème, trois entités (Communauté réservée), huit objets distincts, identités, associations, relations, temporalité, constitution progressive, journal initial. Réception : Maître ignorant la solution, ajout progressif, aucun modèle ou paradigme imposé.
2. Pratiques, ressources, budgets et persistance : définition et réalisation distinctes, cadres pratiques, dépendances, états isolés, sauvegarde et comptabilité. Réception : réutilisation d'une Pratique par un autre Disciple dans un autre processus.
3. Apprentissage, guidage et concurrence : workers bornés, activités autonomes, transmission et exploitation, évaluation, régulation, adaptation, erreurs et arrêts. Réception : activités concurrentes, rythmes indépendants, échec isolé.
4. Artefacts, consolidation et Tradition : productions attribuées, examen, conservation, intégration, provenance, exploitation et libération de ressources. Réception : contributions accessibles après retrait du producteur.
5. Cohortes, générations et relais : recrutement, travail collectif, filiation, promotion conditionnelle, branches et cascades, transmission intergénérationnelle. Réception : nouveau Disciple exploitant effectivement les acquis antérieurs sans barrière globale.
6. Continuation, résolution et reporting : sessions, sauvegarde cohérente, consultation sans apprentissage, résolution individuelle ou collective éventuellement absente, continuation après résolution, rapports et coûts cumulés. Réception : arrêt, chargement et continuation dans des processus distincts.

## Outils
Python standard, NumPy, SciPy, SymPy, scikit-learn, PyTorch, Optuna, concurrent.futures, multiprocessing, JSON, SQLite, formats natifs, psutil, Pandas, Matplotlib, NetworkX, pytest selon les besoins. Dépendances lourdes facultatives.

## Expériences
Après un petit test intégré : N01 advection (régression avec loi), N02 California Housing (régression sans loi fournie), N03 oscillateur amorti (génération avec loi), N04 MNIST/Fashion-MNIST (génération sans loi fournie).
Comparer A conventionnel, B informé sans TL, C TL, avec partitions indépendantes, budgets comparables, graines et répétitions. Mesurer performance, généralisation, observations originales, coûts individuels et cumulés, apport de l'héritage. Aucun gain présumé.

## Discipline
Implémenter, écrire et exécuter les tests, exécuter un exemple, corriger, documenter et committer, puis valider le lot. Pas de nouvelle théorie inventée, pas de refonte générale, pas de conformité scientifique déduite des seuls tests logiciels.
Le système peut évoluer après résolution ; les générations ne sont pas synchronisées.
