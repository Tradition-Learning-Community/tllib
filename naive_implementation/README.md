# Implémentation expérimentale TL

Prototype Python non normatif, indépendant du moteur C++20 de référence.
Lots 01 à 06 : constitution progressive, Pratiques et ressources, guidage et
apprentissages concurrents, conservation et examen explicite des productions,
collectifs, filiations, relais expérimentaux et continuation aux points sûrs.
La réception des artefacts utilise un cas simple de régression ; ni reconnaissance
scientifique ni communauté active ne sont attestées.

Depuis ce dossier :
```sh
python -m pip install -e '.[test]'
python -m pytest
python examples/foundation.py
python examples/regression_heritage.py
python examples/relay_cascade.py
python -m examples.continuation start experiment_01
python -m examples.continuation resume experiment_01
```

[Plan](docs/IMPLEMENTATION_PLAN.md) | [Conception](docs/TL_conception_experimentale.md) | [Artefacts (E04)](docs/E04_SCOPE.md) | [Relais et cohortes (E05)](docs/E05_SCOPE.md) | [Continuation (E06)](docs/E06_SCOPE.md)


## Reporting and experimental monitor

Install optional tools: `pip install -e '.[experiments,visualization]'`.

At a safe point, use `export_report(snapshot(session), "reports")` from
`tl_experimental.reporting`. Launch:
`streamlit run src/tl_experimental/monitor.py -- reports/report.json`.

Before running, enable live events with
`session.system.observe_to("reports/events.jsonl")` and enter that path in
the monitor. Use a new journal path after restoring a checkpoint.
The live journal is diagnostic, not a recovery log. It contains identifiers
and event labels, not complete scientific contents or model states.
The monitor compares explicitly recorded metrics only; comparable protocols
remain the experimenter's responsibility. CPU time is thread CPU time,
not exhaustive accelerator or process accounting. JSON publication is atomic;
the CSV collection is not a transactional snapshot.
