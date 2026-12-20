# Message — campagne 002

La source Fashion-MNIST est distincte des Messages effectivement transmis. Le Maître peut sélectionner des observations homogènes, diversifiées, contrastées, transformées ou progressives. Ces compositions ne sont pas des types scientifiques supplémentaires.

Les opérateurs facultatifs de selection.py travaillent sur des contenus itérables orientés lignes. Le développeur peut continuer à employer NumPy, PyTorch ou ses propres fonctions. Une ligne de campagne peut contenir (identifiant original, image, catégorie). Ne pas utiliser un couple de tableaux (images, labels) comme collection de lignes. Les dérivations référencent le Message parent; conserver explicitement les identifiants originaux et la provenance des transformations. La sélection ne constitue pas une transmission; utiliser guide et déclarer les objets effectivement mobilisés.

Le Maître peut grouper par catégorie et transmettre successivement des contenus homogènes, puis comparer les observations entre catégories. Les Disciples peuvent rechercher des régularités intra-classe et des différences inter-classes. Une régularité empirique n'est pas automatiquement un Principe; examiner sa portée et ses contre-exemples. La sélection homogène ne garantit pas un gain et doit être comparée aux alternatives.

Ne sélectionner que dans la partition d'apprentissage. Comptabiliser les lectures, transformations, présentations et coûts de sélection; ne pas confondre observations uniques et répétées. Les opérateurs génériques ne réalisent pas eux-mêmes cette instrumentation. La validation et le test indépendant restent séparés. Les tests unitaires ajoutés seront exécutés avant la production du nouveau wheel. Aucun apprentissage effectué à cette étape.
