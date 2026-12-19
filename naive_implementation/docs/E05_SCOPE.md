# E0.5 — Cohortes, filiations, relais et renouvellement

Prototype expérimental, sans implémentation des conditions scientifiques complètes.
Sources : plan expérimental (lot 05), manuscrit développé §§3.14, 3.15, 22.2–22.4 ;
études Cohorte, Génération et Cascade de tllib-specs ; parcours D0 §10.5.
Les contrats des domaines 16, 17 et 29 restent distincts.

## Recrutement, collectifs, filiation

- `system.recruit(master, disciples)` rattache des Disciples nouveaux ou existants,
  utilise les relations du lot 01 et conserve les liens de formation dans le journal.
  Plusieurs Maîtres peuvent former un même Disciple. Les liens historiques restent
  visibles après le départ des participants.
- `set_cohort(name, disciple_ids)` organise un collectif de Disciples, sans nouvelle
  entité. Les membres peuvent évoluer ou se chevaucher ; `relate` reste disponible
  pour les relations entre pairs. `collaborate` effectue un calcul collectif fourni
  sur des réalisations enregistrées de membres distincts, sans déduire leur maîtrise.
- `filiations` et `descendants(actor_id)` permettent d'observer la ramification du
  recrutement (graphe technique de provenance). `set_generation` conserve seulement
  une appartenance proposée explicitement ; ni une promotion, ni une profondeur
  généalogique, ni un numéro de cycle ne définit automatiquement une Génération.
  La reconnaissance des branches scientifiques et le graphe doctrinal restent différés.

## Relais expérimental

`promote_experimentally` vérifie une formation enregistrée, une réalisation
terminée du candidat, des aspirants explicites et une décision fournie comprenant
acceptation et accord du Maître d'origine. Refus et activation sont journalisés.
Ce mécanisme ne calcule ni le seuil scientifique T3, ni la validation communautaire.
Le rôle de Maître s'ajoute à l'identité existante du Disciple : il conserve ses
associations, ses acquis et sa possibilité de travailler. Aucun nouvel acteur,
nouvelle cohorte ou nouvelle génération n'est créé par la promotion seule.
`system.masters` expose les rôles de Maître actifs, `system.is_master` permet
de les vérifier. Un relais peut guider et recruter à travers les API existantes.

## Exécution et transmission

Le callback facultatif `on_completed(system, result, report)` du scheduler
peut retourner de nouveaux `Work` au cours de la même session. Il s'exécute
sur le coordinateur après un cycle réussi ; le nombre de workers et le budget
restent communs. Une fois fournie, la politique peut recruter et lancer un
successeur sans attendre les autres Disciples. Chaque Work peut avoir ses
propres Resources, sinon les ressources communes sont utilisées.
Les changements structurels se font sur le coordinateur ou à un point sûr,
pas arbitrairement depuis les workers.

Le cas de régression réutilise E04 : D1 produit des couples estimés, les soumet,
puis devient relais selon un critère illustratif. D3 reçoit le Message avec
provenance et consomme le contenu intégré via les Resources dans la même
Pratique, alors que D2 n'a pas encore terminé. D1 continue aussi son travail.
Le collectif initial combine des résultats compatibles par une moyenne ordinaire.

```sh
python -m pytest
python examples/relay_cascade.py
```

Tests courts : adhésions évolutives, filiations multiples et conservées,
refus et acceptation explicites, réutilisation effective dans une session
concurrente, collectifs, branches et chaîne de relais sans génération automatique.
Ni le succès ML ni ces tests ne démontrent la qualification scientifique d'un
Maître-relais, d'une Cohorte, d'une Cascade ou d'une Génération.
La restauration des rôles, cohortes et filiations entre processus relève de E06 ;
le journal conserve déjà les faits nécessaires. Pas de nouvelle dépendance.
