# Campagne 002 — Mission vestimentaire

Décision du 20 décembre 2026. Avant constitution du système et apprentissage TL.

Population : images numériques d'articles d'habillement et accessoires, résolutions et canaux ouverts. X appartient à P si ses configurations de propriétés Phi(X) appartiennent à H, ensemble encore partiellement inconnu. Phi=(G,S,T,A,C) : géométrie (surface, proportions, symétrie), structure (profils spatiaux), topologie (connexions, trous), apparence (intensités, gradients, couleur si disponible), composition (occupation de régions, approximation des parties). Matière et fonction réelles non directement observables ici. Les opérateurs ne sont ni obligatoires pour les modèles ni des objets TL supplémentaires. Une image inconnue n'est pas automatiquement exclue ; Fashion-MNIST ne permet pas de valider le rejet des chiens ou autres objets hors domaine.

Entreprise : déterminer f:P→K, différencier les articles selon leurs propriétés pertinentes. Les catégories peuvent évoluer. Pour une transformation t reconnue comme préservant la catégorie, rechercher f(t(X))=f(X). La couleur peut être une propriété sans être un critère de catégorie ; les transformations photométriques doivent être examinées et ne sont pas toutes admissibles.

Travail actuel : Fashion-MNIST, 28×28 monochrome, dix catégories, 59 000 observations d'apprentissage, 1 000 de validation, 10 000 de test indépendant. Le test reste réservé. Les modèles conventionnels S01–S03 ne sont pas transmis aux Disciples. La mission ne prescrit aucun modèle ni solution.

Les opérateurs spécifiques sont à reprendre du module mission.py de la campagne locale (archive TL_Campagne_002_mission.zip), puis à intégrer à la nouvelle API générique. Les résultats conventionnels ne sont pas modifiés. Aucun système TL constitué ni apprentissage TL réalisé par cette étape.

Voir ../../docs/MISSION_COMPUTATIONNELLE.md. Exemple d'intégration : mission = Mission().define_domain(image_space).define_enterprise(classification_expression).add_property(geometry).add_membership(apparel_membership).add_constraint(color_invariance). Les arguments sont des objets ou fonctions réels ; les noms illustrent les contenus à fournir, pas une API de domaine déjà livrée.
