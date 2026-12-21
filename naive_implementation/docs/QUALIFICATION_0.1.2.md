# Qualification du moteur expérimental générique — 0.1.2

Périmètre : trois entités, huit objets TL, leur mobilisation et formation,
les pratiques adaptables, leur exécution, l'examen et la continuité. Aucune
modification des scénarios de campagne, du moteur C++ ou de tllib-specs.

## Corrections de raccordement

- Le retrait d'un acteur désactive ses relations, son rôle de relais et ses
  appartenances actives. Les associations à ses acquis restent consultables
  via `historical_associations`. La restauration de la même identité
  retrouve ses contenus, sans recréer relations, cohortes ou rôles.
- Les productions explicitement attribuées à une réalisation peuvent être
  préservées après le départ de l'auteur. Examen et intégration restent
  distincts de la conservation.
- `retain_experience(..., include_failed=True)` peut interpréter des
  réalisations échouées effectivement enregistrées ; une erreur n'est pas
  une production réussie et ne devient pas automatiquement un acquis.
- `examine_as_master` attribue un examen explicite au Maître lié au
  Disciple. `retain_master_experience` ne déduit un candidat d'expérience
  du Maître qu'à partir de ses propres examens enregistrés. La réalisation
  reste attribuée au Disciple. Aucun transfert implicite.
- `Work.failure_decision` permet une reprise autonome explicite après erreur
  (et éventuellement une régulation du Maître), en conservant l'échec, son
  coût et l'identité du Disciple. Une décision d'arrêt du Maître prévaut.
  Les examens restent alignés sur les résultats.
- Le coût d'une réalisation comprend désormais la préparation effective :
  copie des ressources, construction des composants natifs, adaptation des
  objets et exécution des conditions. Un budget épuisé n'exécute pas ces
  opérations. La résolution préalable des références et la vérification
  structurelle ne sont pas des réalisations comptabilisées.
- Les écritures d'identités, associations et acquisitions sont verrouillées
  de manière réentrante. Le rapport expose les associations inactives.

## Vérifications

Les tests génériques `test_practice_integration.py` et
`test_generic_hardening.py` réalisent effectivement des calculs scikit-learn,
mobilisent les huit objets et éprouvent l'induction d'une orientation,
la manifestation répétée d'une capacité, l'expérience prédictive,
l'évolution d'une pratique, l'échec et sa reprise, l'expérience du Maître,
l'examen collectif, le retrait et la restauration, les budgets et la
concurrence. Les seuils et protocoles de ces tests sont des choix de
fixtures, non des règles universelles de TL.

```sh
python -m pip install .[test]
python -m pytest tests --ignore=tests/test_campaign_002.py
```

Les anciens checkpoints de confiance peuvent être ouverts sous réserve de
compatibilité des dépendances. Les associations déjà supprimées avant
cette correction ne peuvent pas être reconstruites automatiquement.

## Frontières

La réalisation et l'attribution technique ne démontrent pas la qualification
scientifique d'un objet. Les interprétations, examens et décisions restent
explicites et contextualisés ; les acquisitions peuvent être incertaines.
`has_finished` vérifie les événements d'une activité, pas l'authenticité
cryptographique du contenu arbitraire d'un résultat natif. Les modèles,
opérateurs et checkpoints restent des ressources de confiance. Aucun
nouvel objet scientifique ni seuil de maturité universel n'est introduit.
