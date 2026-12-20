# Valeurs computationnelles — implémentation expérimentale

Sources : tllib-specs/docs/pre_implementation_design/conception/objects/VALEUR_INDIVIDUELLE_FORMALISATION_COMPUTATIONNELLE.md, etudes_appartenance_et_realisation/objects/VALEUR.md et implementation/mechanisms/EXAMINATION.md.

Value conserve son identité. OrderedOrientation représente une application évaluative et son ordre, éventuellement incomplet. Une préférence observée ou un modèle de préférence ne prouve pas une intégration axiologique.

preference_learning.py fournit une induction logistique sur différences de caractéristiques de situations explicitement comparées. Les préférences strictes doivent être justifiées par des expériences et une source; aucune préférence n'est inférée de la seule accuracy. Le développeur fournit coordonnées, contexte et régularisation. Les coefficients sont appris, pas imposés. La révision produit une nouvelle Value candidate avec historique, sans modifier la précédente. L'examen utilise des identifiants distincts; leur indépendance réelle reste à établir. Les conflits sont préservés par comparaison individuelle ou ensemble non dominé. Aucun arbitrage universel.

Les méthodes symboliques existantes peuvent être mobilisées lorsque des appréciations numériques justifiées sont disponibles. Ne pas fabriquer ces cibles. Les résultats sont des candidats à déclarer par tl_discoveries et à examiner. LocalDecision permet une mobilisation explicite; l'attribution scientifique et l'autonomie effective restent à éprouver. La transmission ne garantit pas l'intériorisation. Les tests écrits ne sont pas encore exécutés.

## Formation à partir des conséquences

consequence_learning.py construit des comparaisons à partir de conséquences observées, avec un examen contextuel explicite, puis induit une orientation candidate. Aucun auto-étiquetage par la préférence apprise. Sans comparaison stricte, aucune proposition. Le nombre de paires est quadratique; limiter l'historique dans la Pratique et mesurer le coût. fit_consequence_model clone un estimateur sklearn fourni pour prédire des conséquences; prédiction et observation restent distinctes. Ce modèle interne peut être indépendant du modèle de Mission. NumPy, SciPy, SymPy, sklearn, PyTorch, transfert et modèles du monde sont des moyens réutilisables si justifiés; ne pas réimplémenter les outils établis. Aucun World Model complexe imposé. L'ancrage évaluatif fourni ne constitue pas une émergence axiologique sans présupposés. Tests non exécutés.

## Raccordement aux activités

OrientationActivity.observe utilise les activités achevées, les observations du système et register_acquisition/transform_acquisition. DevelopingDecision enveloppe Work.decide. Historique borné explicitement, contexte et acteur isolés, anciennes orientations conservées. Les callbacks persistants doivent être importables. Les candidats associés ne sont pas des Valeurs qualifiées; la politique de décision doit choisir explicitement les orientations pertinentes et ne pas compter toutes les révisions comme des orientations indépendantes. Coût de l'induction dans le callback non encore imputé au budget de Practice; tests non exécutés. Le test unitaire utilise un double de système, pas une reprise Session réelle.
