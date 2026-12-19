# Calcul et exceptions E0.3

Sélection automatique par backend déclaré dans la configuration de la Pratique. L'adaptateur utilise le device fourni ; aucun déplacement universel des modèles ou tenseurs. PyTorch CUDA/CPU, TensorFlow GPU/TPU logique/CPU, JAX GPU/TPU/CPU visible. Pas de dépendance lourde obligatoire. La sélection ne garantit pas une capacité mémoire suffisante.

Le scheduler accepte une fabrique d'exécuteur compatible avec les objets partagés en mémoire. Threads par défaut. Processus et distribution nécessitent encore une frontière de sérialisation et un retour explicite des événements et budgets ; Ray et Redis ne sont pas intégrés. Pas de répartition multi-GPU automatique à ce stade.

Les erreurs natives de réalisation conservent type qualifié, message et traceback. Une politique explicite peut proposer une adaptation après échec, sans relance automatique aveugle. Les traces restent en mémoire sauf sauvegarde explicite.
