import pathlib
import nbformat as nb
from nbclient import NotebookClient
from nbconvert import HTMLExporter

p = pathlib.Path(__file__).resolve().parent
cells = []


def md(x):
    cells.append(nb.v4.new_markdown_cell(x))


def code(x):
    cells.append(nb.v4.new_code_cell(x))


md("""# TLC · BENCH04 / Living Population
### Éprouver les structures natives de `tllib` avant la réception de M01
**RUN001 · SDK C++20 et wheel ABI3 issus de la même CI**

Un registre computationnel s'enrichit et évolue : les instances sont créées, leurs références et associations sont révisées, des nouveaux participants arrivent et d'anciennes associations sont retirées. Les révisions restent accessibles. Ce scénario teste les primitives publiques de stockage technique, **pas** la constitution d'une Tradition ni une dynamique scientifique de Maîtres et Disciples.

**Question expérimentale.** La croissance de la population, la profondeur des historiques et la granularité des transactions dégradent-elles les coûts de publication, de consultation et de mémoire ?

Le banc utilise `tllib::state::Situation`, `ChangeSet`, `SituationView`, `current`, `historical` et `select_participants`. Il vérifie les contenus, les versions et les refus atomiques. Aucun moteur d'état parallèle n'est substitué à tllib.""")
md("""## 01 · Provenance et reproduction
Les deux ZIP CI sont contrôlés avant extraction ; les paquets internes sont vérifiés par leurs manifestes. Le script compile un consommateur externe avec le SDK installé et installe la wheel dans un répertoire temporaire hors source. Python analyse les observations natives ; l'API publique Python de gestion d'état n'est pas exposée dans cette wheel. La sonde numérique Python ne constitue pas un benchmark de population Python.

Artefacts d'origine : [SDK Linux](https://github.com/Tradition-Learning-Community/tllib/actions/runs/48105188837/artifacts/16187579629) · [Wheel ABI3 Linux](https://github.com/Tradition-Learning-Community/tllib/actions/runs/48105188427/artifacts/16189340081). Les archives originales sont nécessaires pour un nouveau calcul. Les sorties déjà enregistrées sont utilisées par défaut ; elles ne sont pas synthétiques.""")
code("""from pathlib import Path
import json, hashlib, subprocess, sys, statistics as st
import numpy as np
import matplotlib.pyplot as plt
from IPython.display import display, Markdown
ROOT = Path.cwd()
RUN = False  # True : reproduire depuis les deux ZIP, sans écraser RUN001
if RUN:
    subprocess.run([sys.executable, 'run.py', '--sdk-zip', 'M01-linux-sdk.zip',
                    '--wheel-zip', 'M01-linux-abi3.zip', '--output', 'BENCH04-REPRODUCTION.json'], check=True)
    subprocess.run([sys.executable, 'setup_probe.py', '--sdk-zip', 'M01-linux-sdk.zip',
                    '--output', 'BENCH04-SETUP-REPRODUCTION.json'], check=True)
run = json.loads((ROOT/'BENCH04-RUN001.json').read_text())
setup = json.loads((ROOT/'BENCH04-SETUP-RUN001.json').read_text())
for name, record, key in [('living_population.cpp',run,'source_sha256'),('run.py',run,'runner_sha256'),
                          ('setup_probe.cpp',setup,'source_sha256'),('setup_probe.py',setup,'runner_sha256')]:
    assert hashlib.sha256((ROOT/name).read_bytes()).hexdigest() == record[key], name
assert run['complete'] and len(run['raw']) == 80 and len(setup['raw']) == 15
assert all(x['checks']=='passed' for x in run['raw']+setup['raw'])
assert setup['commit']==run['commit']
print('HEAD source :',run['head'],'\\nCommit CI :',run['commit'])
print('Snapshot :',run['sdk']['specs_commit'],'\\nCPU :',run['cpu'])
print('Python :',run['python'],'|',run['compiler'])
print('CPU fixé :',run['pinned_cpu'],'| quota :',run['cpu_quota'],'| limite mémoire :',run['memory_limit'],'octets')
print('Wheel :',run['wheel_probe'])
print('Observations principales :',len(run['raw']),'| diagnostic :',len(setup['raw']))
print('Mutations vérifiées, hors création initiale :',f"{sum(x['writes'] for x in run['raw']):,}")""")
md("""## 02 · Une population qui évolue
Chaque cycle révise 1 % de la population initiale et les associations correspondantes, fait entrer 0,1 % de nouveaux participants et retire autant d'anciennes associations. Les personnes ne sont pas effacées : le contrat de `Situation` ne permet que le retrait d'une association. Quatre zones de travail sont sollicitées tour à tour, sans signification de Cohorte TL.

Deux modalités de publication : **cycle groupé** (un `ChangeSet` pour tout le cycle) et **événement** (une transaction de 2 ou 3 changements connexes). Les jeux d'écriture sont disjoints dans le cycle, les dépendances lues sont stables. Même état final attendu, mais visibilité intermédiaire différente : les deux modalités ne sont pas interchangeables dans tous les usages scientifiques.

Les courbes ci-dessous utilisent les compteurs et numéros de révision enregistrés après vérification native. La vérification exhaustive finale contrôle également les historiques et les associations retirées.""")
code("""raw=run['raw']; summary=run['summary']
plt.rcParams.update({'figure.dpi':130,'axes.spines.top':False,'axes.spines.right':False,'font.size':10})
example=next(x for x in raw if x['n']==10000 and x['epochs']==120 and x['mode']=='batch' and x['retain'])
e=np.arange(1,121)
fig,ax=plt.subplots(1,2,figsize=(12,4.1),layout='constrained')
ax[0].plot(e,example['live_people'],label='Instances présentes',lw=2)
ax[0].plot(e,example['live_links'],label='Associations actives',lw=2)
ax[0].set(xlabel='Cycle',ylabel='Nombre de records',title='Une population en expansion')
ax[0].legend(frameon=False);ax[0].grid(alpha=.2)
for g in range(4):
    ix=np.arange(g,120,4);ax[1].plot(ix+1,np.array(example['observed_revisions'])[ix],'.-',label=f'Zone {g+1}',ms=3)
ax[1].set(xlabel='Cycle',ylabel='Numéro de révision observé',title='Quatre vagues de révisions')
ax[1].legend(frameon=False,ncol=2);ax[1].grid(alpha=.2)
fig.suptitle('LIVING POPULATION  /  120 cycles, 10 000 instances initiales',fontweight='bold')
plt.show()
print('Fin du scénario :',example['live_people'][-1],'instances,',example['live_links'][-1], 'associations actives,',example['retired_links'][-1],'associations retirées.')""")
md("""## 03 · Monter en charge : 1 000 → 100 000 instances
16 configurations, 5 répétitions en processus frais, ordre pseudo-aléatoire déterministe, échauffement des configurations avant les mesures de chaque segment ; un CPU fixé. La série de 12 cycles est complétée par 120 cycles sur 10 000 instances. Les barres d'erreur représentent le minimum et le maximum des 5 valeurs agrégées, non un intervalle de confiance.

La publication chronométrée exclut la préparation du `ChangeSet`. La durée totale du processus inclut cette préparation, la construction initiale, les vérifications et la destruction. Le pic RSS Linux inclut le consommateur de test et son allocateur ; il n'est pas une mesure des seules allocations du moteur.""")
code("""def rows(n,mode,retain,epochs=12):
    return next(x for x in summary if (x['n'],x['mode'],x['retain'],x['epochs'])==(n,mode,retain,epochs))
ns=[1000,10000,100000]
fig,ax=plt.subplots(1,2,figsize=(12,4.4),layout='constrained')
for mode,retain in [('batch',True),('event',True),('batch',False),('event',False)]:
    r=[rows(n,mode,retain) for n in ns];y=np.array([x['us_per_change'] for x in r]);label=('Groupé' if mode=='batch' else 'Événement')+(' / vues conservées' if retain else ' / vues libérées')
    ax[0].errorbar(ns,y,yerr=[y-np.array([x['min_us'] for x in r]),np.array([x['max_us'] for x in r])-y],marker='o',capsize=3,label=label)
ax[0].set(xscale='log',xlabel='Instances initiales (+ autant d’associations)',ylabel='µs / changement publié',title='Coût des mises à jour')
ax[0].grid(alpha=.2);ax[0].legend(frameon=False,fontsize=8)
r=[rows(n,'batch',True) for n in ns]
ax[1].plot(ns,[x['create_ms'] for x in r],'o-',label='Création des instances')
ax[1].plot(ns,[x['link_ms'] for x in r],'s-',label='Création des associations')
ax[1].plot(ns,[x['verify_ms'] for x in r],'^-',label='Vérification finale')
ax[1].set(xscale='log',yscale='log',xlabel='Instances initiales',ylabel='Temps médian (ms)',title='Phases du parcours complet')
ax[1].grid(alpha=.2,which='both');ax[1].legend(frameon=False,fontsize=8)
fig.suptitle('SCALABILITÉ  /  Moteur natif C++ installé',fontweight='bold');plt.show()
lines=['| Population | Groupé, vues conservées (µs) | Événement, vues conservées (µs) | Pic RSS groupé (Mio) |','|---:|---:|---:|---:|']
for n in ns:
    b=rows(n,'batch',True);s=rows(n,'event',True);lines.append(f"| {n:,} | {b['us_per_change']:.3f} | {s['us_per_change']:.3f} | {b['peak_rss_mib']:.2f} |")
display(Markdown('\\n'.join(lines)))""")
md("""## 04 · Le prix de la mémoire historique
Libérer les `SituationView` ne supprime pas les révisions historiques. Conserver chaque vue garde en plus les anciens index immuables accessibles. L'expérience mesure cette différence sous un historique plus profond (120 cycles) ; elle n'établit pas une absence de fuite lors d'une exécution de plusieurs heures.""")
code("""fig,ax=plt.subplots(1,2,figsize=(12,4.2),layout='constrained')
for mode,retain in [('batch',True),('batch',False),('event',True),('event',False)]:
    a=[x for x in raw if x['n']==10000 and x['epochs']==120 and x['mode']==mode and x['retain']==retain]
    rss=np.array([x['epoch_rss_kib'] for x in a])/1024
    latency=np.array([x['epoch_ms'] for x in a])*1000/(a[0]['writes']/120)
    label=('Groupé' if mode=='batch' else 'Événement')+(' / conservées' if retain else ' / libérées')
    ax[0].plot(e,np.median(rss,axis=0),label=label,lw=2)
    ax[1].plot(e,np.median(latency,axis=0),label=label,lw=1.3)
ax[0].set(xlabel='Cycle',ylabel='RSS (Mio)',title='Mémoire résidente au fil du temps')
ax[1].set(xlabel='Cycle',ylabel='µs / changement',title='Coût de publication par cycle')
for a in ax:a.grid(alpha=.2);a.legend(frameon=False,fontsize=8)
fig.suptitle('HISTORIQUES  /  27 600 changements, 120 cycles',fontweight='bold');plt.show()
b=rows(10000,'batch',True,120);r=rows(10000,'batch',False,120)
print(f"RSS final, vues conservées : {b['final_epoch_rss_mib']:.2f} Mio ; vues libérées : {r['final_epoch_rss_mib']:.2f} Mio.")
print(f"Surcoût observé : {b['final_epoch_rss_mib']-r['final_epoch_rss_mib']:.2f} Mio, historiques conservés dans les deux cas.")""")
md("""## 05 · Diagnostic du pic d'initialisation
Le même état final de 100 000 instances et 100 000 associations est constitué en lots de 1 000, 10 000 ou 100 000 records. Les 15 mesures supplémentaires ont une vérification exhaustive des contenus et des identités. Elles isolent le levier de granularité de la construction, sans modifier le moteur.

Les publications intermédiaires changent : fractionner une opération nécessitant une seule publication atomique serait incorrect. La technique est pertinente seulement si ces frontières sont autorisées ou si les étapes se déroulent sur un état privé avant mise à disposition.""")
code("""r=setup['summary']; chunks=[x['chunk'] for x in r]
fig,ax=plt.subplots(1,2,figsize=(11,3.9),layout='constrained')
for i,key in enumerate(['peak_mib','setup_ms']):
    vals=[x[key] for x in r];bars=ax[i].bar([f'{c:,}' for c in chunks],vals)
    ax[i].bar_label(bars,labels=[f'{v:.1f}' for v in vals],padding=3)
    ax[i].set(xlabel='Taille du lot',ylabel=['Pic RSS (Mio)','Durée de construction (ms)'][i],title=['Empreinte mémoire','Temps de construction'][i]);ax[i].set_ylim(0,max(vals)*1.18);ax[i].grid(axis='y',alpha=.2)
fig.suptitle('LEVIER DE CONSTRUCTION  /  Même état final, granularité différente',fontweight='bold');plt.show()
print('Publications pour les trois tailles :',[x['publications'] for x in r])
base=r[-1];best=r[0];mid=r[1]
print(f"Lots de 1 000 : pic RSS réduit de {(1-best['peak_mib']/base['peak_mib'])*100:.1f}%.")
print(f"Lots de 10 000 : pic RSS réduit de {(1-mid['peak_mib']/base['peak_mib'])*100:.1f}% ; temps médian réduit de {(1-mid['setup_ms']/base['setup_ms'])*100:.1f}%.")""")
md("""## 06 · Conclusions d'ingénierie
- **Comportement fonctionnel :** 80/80 observations principales et 15/15 diagnostics réussis. L'oracle vérifie toutes les révisions attendues, les contenus et références des records, les associations retirées, des vues historiques, les conflits atomiques, l'annulation avant publication et le refus de retrait d'une instance.
- **Scalabilité observée :** le coût unitaire augmente avec la population, sans explosion proportionnelle à sa taille. Cela est compatible avec l'index persistant AVL décrit par le code, sans constituer une preuve de complexité asymptotique.
- **Mémoire :** ne pas retenir de vues inutiles ; préserver les historiques contractuels. La construction par lots admissibles réduit le pic mémoire sur cette machine. Ce résultat concerne aussi le coût de préparation du consommateur, et ne prouve pas que le moteur seul est responsable de l'écart.
- **API :** `Situation` est disponible en C++, mais absente de la wheel publique testée. Examiner la feuille de route des bindings avant de qualifier cette absence de défaut M01. Ne pas créer un deuxième état Python.
- **Optimisation suivante :** profiler les allocations et les recherches répétées dans `Situation::apply` avant toute modification de l'index persistant ; mesurer la construction et les mises à jour séparément. Les tailles de lots ne sont pas des seuils normatifs.

**Limites.** Un seul hôte Linux virtualisé et un seul CPU ; pas de mesure de concurrence, ni profil d'allocations du moteur, ni endurance longue, ni comparaison avec un moteur concurrent. La préparation des transactions est incluse dans le temps global, pas dans le temps de publication. Les mesures ont été reprises en trois segments après interruption d'un essai initial ; seuls les résultats complets sauvegardés de RUN001 sont analysés. Pas de prétention à des performances d'apprentissage, à une réception M01 complète ou à une publication V1.""")
notebook = nb.v4.new_notebook(
    cells=cells,
    metadata={
        "kernelspec": {"display_name": "Python 3", "language": "python", "name": "python3"},
        "language_info": {"name": "python"},
    },
)
path = p / "TLC-BENCH04-Living-Population.ipynb"
nb.write(notebook, path)
client = NotebookClient(
    notebook, timeout=120, kernel_name="python3", resources={"metadata": {"path": str(p)}}
)
client.execute()
nb.write(notebook, path)
html, _ = HTMLExporter(template_name="lab").from_notebook_node(notebook)
(p / "TLC-BENCH04-Living-Population.html").write_text(html)
print(
    "Notebook executed:",
    [(c.execution_count, len(c.outputs)) for c in notebook.cells if c.cell_type == "code"],
)
