# Phase A — Interopérabilité des buffers Python (#252)

**Décision :** aucune dépendance NumPy obligatoire et aucun DLPack/GPU dans
ce jalon. Les besoins validés par #250 et #253 sont CPU 1D/2D.

`tllib.inspect_buffer(object)` emprunte `Py_buffer` via le protocole buffer
Python **pendant l'appel natif uniquement**. Il valide dtype (`int32`,
`float64` natifs), forme, strides, contiguïté C ou Fortran, alignement
et étendue physique. Le retour `BufferInfo` immuable contient les
métadonnées **sans exposer de pointeur natif** ; aucune vue persistante
n'est retournée. Le `PyBuffer_Release` s'exécute avant le retour.
Un test natif de comparaison d'alias de buffers, sans divulguer d'adresse,
prouve l'inspection sans copie. Il ne constitue pas une promotion
d'ownership. Les tests vérifient les références `memoryview` qui
possèdent légalement leur exporter.

Les vues non contiguës et les dtype non natifs sont **refusés** par code
structuré, jamais copiés silencieusement. L'utilisateur effectue si besoin
une copie explicite, par exemple `numpy.ascontiguousarray` avant l'appel.
Une conversion perdant la mutabilité/shape n'est jamais annoncée zero-copy.
Aucun gestionnaire de device ni runtime tensoriel général n'est ajouté.

Le propriétaire Python doit rester vivant pour tout appel natif qui emprunte
ce buffer ; les futures APIs réutiliseront cette frontière centralisée
plutôt que réécrire des conversions par domaine. DLPack est **reporté**,
car aucune nécessité d'échange de device, capsule ou synchronisation n'est
démontrée par le snapshot actuel. La décision sera réévaluée seulement
après une acceptation TLC-FC demandant effectivement cet échange.

## Copie volontaire vérifiée

Le test `test_buffers.py` part d'une vue NumPy non contiguë refusée,
construit une copie **explicitement** via `numpy.ascontiguousarray`,
prouve l'absence d'aliasing avec `numpy.shares_memory` et le contrôle
natif de pointeurs (sans divulguer d'adresse), puis constate que
`inspect_buffer` emprunte cette nouvelle allocation sans copier
à nouveau. Les valeurs d'entrée sont préservées.

## M01 — Accès à une ressource hôte explicitement liée

Un `ResourceOwner` retient l'objet Python ; réutiliser cette même instance
pour tous les ports aliasant la ressource. Le registre ne retient pas le
propriétaire à sa place. L'inspection ne déclenche pas le callback et ne
consomme pas les flux non rejouables.

```python
import array
import tllib

values = array.array("d", [1.0, 2.0, 3.0])
owner = tllib.ResourceOwner("values", values)

def read_port(feature, operation, payload, correlation, snapshot, metadata):
    # A technical host operation, not a scientific evaluation.
    return "output", payload

registry = tllib.ProviderRegistry([
    tllib.ProviderRegistration(
        "fixture.read", "1.0.0", "fixture.provider", "input", "output",
        "host example", read_port, lambda _: True, lambda _: True,
        binding=tllib.ResourceBinding(owner, read_allowed=True),
    )
])
binding = registry.inspect_resource("fixture.read", "values")
assert binding.available and binding.authorized
info = registry.inspect_resource_buffer("fixture.read", owner)
assert info.shape == (3,) and info.zero_copy
```

`BufferInfo.readonly` décrit le buffer exporté, pas l'autorisation
d'écriture du port. Une inspection ne retourne aucune vue persistante.
Un rang supérieur, un objet opaque ou un device non pris en charge doit
rester dans son backend et être mobilisé par une capacité déclarée
appropriée, ou donner lieu à un refus explicite. Aucun appel implicite
à `__array__` ou `__dlpack__`, ni transfert GPU.
Les mutations externes restent refusées tant que #351 ne qualifie pas
la réconciliation des effets ; les droits locaux et les capacités
scientifiques TL sont distincts.
