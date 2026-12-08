#!/usr/bin/env python3
"""Build and execute the permanent M01 comparison notebooks from verified evidence."""

from __future__ import annotations

import argparse
from pathlib import Path

import nbformat as nb
from nbclient import NotebookClient

NAMES = {
    "04": "TLC-BENCH04-Living-Population",
    "05": "TLC-BENCH05-Numerical-Dynamics",
    "06": "TLC-BENCH06-Intelligent-Runtime",
}

INTRO = {
    "04": """# TLC / BENCH04 — Living Population
**Qualification expérimentale M01 · RUN003 · Structures d'état natives**

Des instances, associations et révisions évoluent dans une Situation. Les ChangeSet groupés
ou événementiels conservent leurs frontières de publication; les vues retenues restent
consultables. Aucune dynamique scientifique de Maître ou de Disciple n'est déduite.
Les deux SDK sont installés hors source. 16 scénarios, 5 répétitions, contrôles d'identité,
de révision et de refus; 15 diagnostics supplémentaires de construction par version.
Le test de wheel ne constitue pas une API Python de Situation.
""",
    "05": """# TLC / BENCH05 — Numerical Dynamics
**Qualification expérimentale M01 · RUN003 · Calcul local et interfaces**

Neuf opérations locales par enregistrement, profils de douze coordonnées, cinq chemins
d'exécution et trois tailles. Les mêmes entrées déterministes sont utilisées. Les
comparateurs directs et NumPy ne reproduisent pas tous les contrats de tllib.
Les erreurs, valeurs non finies, magnitudes extrêmes et signatures explicites sont
vérifiées. Les allocations ordinaires sont instrumentées séparément de la durée.
Ce benchmark ne mesure pas la qualité d'un apprentissage scientifique.
""",
    "06": """# TLC / BENCH06 — Intelligent Runtime
**Qualification expérimentale M01 · RUN003 · Ports, ressources et concurrence**

Providers de fixture echo et SHA-256, configuration attestée, accès explicite aux
ressources, contrôle de contention, examen opaque et refus. Les appels directs,
non liés et liés n'offrent pas les mêmes garanties. La charge mixte contient 3 030
actions par cycle, dont 30 refus, et vérifie les sorties. Les 100 cycles d'endurance
sont une observation bornée et ne prouvent pas l'absence de fuite.
""",
}

COMMON = """%matplotlib inline
import json, csv, statistics as st
from pathlib import Path
import numpy as np
import matplotlib.pyplot as plt
from IPython.display import Markdown, display

D = Path.cwd()
def load(name):
    return json.loads((D / name).read_text())
def read_csv(name):
    with (D / name).open() as f:
        return list(csv.reader(f))
a, b = load('baseline.json'), load('results.json')
plt.rcParams.update({'figure.dpi': 135, 'axes.spines.top': False,
                     'axes.spines.right': False, 'font.size': 10})
colors = ['#6482A0', '#24877E']
labels = ['Référence', 'Candidat']
def pair_bar(ax, cats, old, new, ylabel, title, log=False):
    x = np.arange(len(cats))
    for i, values in enumerate((old, new)):
        ax.bar(x + (i - .5) * .36, values, .34, label=labels[i], color=colors[i])
    ax.set_xticks(x, cats)
    ax.set_ylabel(ylabel); ax.set_title(title, loc='left', fontweight='bold')
    if log: ax.set_yscale('log')
    ax.legend(frameon=False); ax.grid(axis='y', alpha=.16)
def report(rows, headers):
    text = '| ' + ' | '.join(headers) + ' |\\n|' + '|'.join(['---']*len(headers)) + '|\\n'
    text += '\\n'.join('| ' + ' | '.join(map(str, row)) + ' |' for row in rows)
    display(Markdown(text))
def measure(values):
    return st.median(values), min(values), max(values)
def fmt(values):
    m, lo, hi = measure(values)
    return f'{m:.3f} [{lo:.3f} ; {hi:.3f}]'
def ratio(old, new):
    return f'{100*(new/old-1):+.1f} %' if old else '—'
for label, r in zip(labels, (a,b)):
    p = r.get('provenance',r)
    print(label, p.get('run_id'), p.get('date_utc'), p.get('head',p.get('source')),
          p.get('commit',p.get('ci')))
    print(p['sdk_zip_sha256'], p['wheel_zip_sha256'])
    print(p['platform'], p['compiler'])
    assert p['sdk']['specs_commit'] == p['wheel']['specs_commit']
    assert p['sdk']['catalog_sha256'] == p['wheel']['catalog_sha256']
"""

CELLS = {
    "04": [
        (
            "md",
            "## 1. Contrôles et passage à l'échelle\nLes médianes sont accompagnées de leurs extrema observés, pas d'intervalles de confiance.",
        ),
        (
            "code",
            """for r in (a,b):
    assert r['complete'] and len(r['raw']) == 80
    assert all(x['checks']=='passed' for x in r['raw'])
    print(r['run_id'], len(r['raw']), 'observations; Situation Python:', r['wheel_probe']['situation_exported'])
def series(r,n,mode,retain,epochs):
    return [x for x in r['raw'] if (x['n'],x['mode'],x['retain'],x['epochs'])==(n,mode,retain,epochs)]
def per_change(rows):
    return [sum(x['epoch_ms'])*1000/x['writes'] for x in rows]
ns=[1000,10000,100000]; rows=[]
fig,ax=plt.subplots(1,2,figsize=(11,4),layout='constrained')
for r,c,label in zip((a,b),colors,labels):
    for mode,style in [('batch','-'),('event','--')]:
        data=[per_change(series(r,n,mode,True,12)) for n in ns]
        m=np.array([st.median(v) for v in data])
        ax[0].errorbar(ns,m,yerr=[m-np.array([min(v) for v in data]),np.array([max(v) for v in data])-m],
                       label=label+' / '+mode,color=c,linestyle=style,marker='o',capsize=3)
ax[0].set(xscale='log',xlabel='Instances',ylabel='µs / changement',title='Coût de publication')
ax[0].legend(frameon=False,fontsize=8)
for n in ns:
    for mode in ('batch','event'):
        old,new=[series(r,n,mode,True,12) for r in (a,b)]
        rows.append([n,mode,fmt(per_change(old)),fmt(per_change(new)),ratio(st.median(per_change(old)),st.median(per_change(new)))])
pair_bar(ax[1],['1k','10k','100k'],*[ [st.median(x['create_ms'] for x in series(r,n,'batch',True,12)) for n in ns] for r in (a,b)],'ms','Création initiale',True)
plt.show()
report(rows,['Instances','Mode','Avant (µs)','Après (µs)','Variation'])""",
        ),
        (
            "md",
            "## 2. Construction et mémoire\nLe diagnostic par lots ne change pas la sémantique des publications de production. Les vues retenues ont un coût attendu.",
        ),
        (
            "code",
            """sa,sb=load('setup-baseline.json'),load('setup.json')
for r in (sa,sb):
    assert len(r['raw'])==15 and all(x['checks']=='passed' for x in r['raw'])
chunks=[1000,10000,100000]
def setup(r,k,c): return [x[k] for x in r['raw'] if x['chunk']==c]
fig,ax=plt.subplots(1,2,figsize=(11,4),layout='constrained')
pair_bar(ax[0],list(map(str,chunks)),*[[st.median(setup(r,'setup_ms',c)) for c in chunks] for r in (sa,sb)],'ms','Construction')
pair_bar(ax[1],list(map(str,chunks)),*[[st.median(setup(r,'peak_rss_kib',c))/1024 for c in chunks] for r in (sa,sb)],'Mio','Pic RSS')
plt.show()
report([[c,fmt(setup(sa,'setup_ms',c)),fmt(setup(sb,'setup_ms',c))] for c in chunks],['Lot','Avant (ms)','Après (ms)'])
fig,ax=plt.subplots(figsize=(9,4))
for r,c,label in zip((a,b),colors,labels):
    for retain,style in [(True,'-'),(False,'--')]:
        data=series(r,10000,'batch',retain,120)
        y=np.median([x['epoch_rss_kib'] for x in data],axis=0)/1024
        ax.plot(np.arange(1,len(y)+1),y,color=c,linestyle=style,label=label+(' / vues' if retain else ' / libérées'))
ax.set(xlabel='Cycle',ylabel='RSS courant (Mio)',title='Historique sur 120 cycles');ax.legend(frameon=False)
plt.show()""",
        ),
    ],
    "05": [
        (
            "md",
            "## 1. Comparaison des chemins de calcul\nLes durées excluent le lancement du processus et la génération des entrées. Chaque résultat est comparé à la référence préparée.",
        ),
        (
            "code",
            """for r in (a,b):
    assert len(r['raw'])==75 and len(r['stress'])==20
    assert all(x['passed'] for x in r['stress'])
    print(r['run_id'],len(r['raw']),'observations; 20 contrôles limites')
modes=['cpp_direct','numpy','tllib_cpp','tllib_python','python']
def values(r,n,m): return [x['ms'] for x in r['raw'] if x['n']==n and x['mode']==m]
ns=[1000,10000,100000]
fig,ax=plt.subplots(1,2,figsize=(12,4.3),layout='constrained')
pair_bar(ax[0],['C++','NumPy','TL C++','TL Py','Python'],*[[st.median(values(r,100000,m)) for m in modes] for r in (a,b)],'ms','100 000 enregistrements',True)
for r,c,label in zip((a,b),colors,labels):
    for m,style in [('tllib_cpp','-'),('tllib_python','--')]:
        data=[values(r,n,m) for n in ns]; y=np.array([st.median(v) for v in data])
        ax[1].errorbar(ns,y,yerr=[y-np.array([min(v) for v in data]),np.array([max(v) for v in data])-y],color=c,linestyle=style,marker='o',capsize=3,label=label+' / '+m)
ax[1].set(xscale='log',yscale='log',xlabel='Enregistrements',ylabel='ms',title='Échelle');ax[1].legend(frameon=False,fontsize=8)
plt.show()
report([[m,fmt(values(a,100000,m)),fmt(values(b,100000,m)),ratio(st.median(values(a,100000,m)),st.median(values(b,100000,m)))] for m in modes],['Chemin','Avant (ms)','Après (ms)','Variation'])""",
        ),
        (
            "md",
            "## 2. Allocations, représentation et stabilité\nLes compteurs mesurent new/new[] ordinaires, pas toutes les allocations ni le pic mémoire. Les cas limites sont conservés avec leurs codes exacts.",
        ),
        (
            "code",
            """aa,ab=load('allocation-baseline.provenance.json'),load('allocation.provenance.json')
ea,eb=load('extended-baseline.json'),load('extended.json')
ops=list(aa['allocation_summary'])
counts=lambda r:[r['allocation_summary'][k][0] for k in ops]
fig,ax=plt.subplots(1,2,figsize=(12,4),layout='constrained')
pair_bar(ax[0],list(range(1,len(ops)+1)),counts(aa),counts(ab),'Allocations ordinaires','Neuf appels')
def sig(r,c):return [x['ms'] for x in r['signature_timing'] if x['checked']==c]
pair_bar(ax[1],['Compatibilité établie','Signatures explicites'],*[[st.median(sig(r,c)) for c in (False,True)] for r in (ea,eb)],'ms / 10k','Représentations')
plt.show()
print('Allocations par parcours:',sum(counts(aa)),sum(counts(ab)))
report([[x['case'],str(x['passed']),str(y['passed'])] for x,y in zip(a['stress'],b['stress'])],['Cas limite','Avant','Après'])
for r in (ea,eb):
    assert all(x['passed'] for x in r['negative_checks'])
    print(r['run_id'], len(r['negative_checks']), 'refus supplémentaires',len(r['epochs']),'cycles')
report([[str(c),fmt(sig(ea,c)),fmt(sig(eb,c))] for c in (False,True)],['Signature explicite','Avant (ms)','Après (ms)'])""",
        ),
    ],
    "06": [
        (
            "md",
            "## 1. Registre et invocation\nLes tailles du registre et les routes natives sont analysées séparément. Les extrema des cinq répétitions restent accessibles.",
        ),
        (
            "code",
            """na,nb=read_csv('native-baseline.csv'),read_csv('native.csv')
pa,pb=read_csv('diagnostics-baseline.csv'),read_csv('diagnostics.csv')
for r,n,p in [(a,na,pa),(b,nb,pb)]:
    assert len(r['rows'])==50 and len(r['checks'])==15 and len(r['endurance'])==100
    assert len([x for x in n if x[0]=='guard'])==2
    assert len([x for x in p if x[0]=='route'])==45
    assert len([x for x in p if x[0]=='concurrency'])==30
    print(r['provenance']['run_id'],15,'contrôles Python + 2 incidents natifs')
def reg(r,n):return [float(x[3]) for x in r if x[0]=='registry' and int(x[1])==n]
def route(r,size,k):return [float(x[5]) for x in r if x[0]=='route' and int(x[1])==size and int(x[2])==k]
ns=[100,1000,4000]
fig,ax=plt.subplots(1,2,figsize=(11,4),layout='constrained')
pair_bar(ax[0],list(map(str,ns)),*[[st.median(reg(r,n)) for n in ns] for r in (na,nb)],'ms','Construction du registre',True)
pair_bar(ax[1],['Direct','Non lié','Lié'],*[[st.median(route(r,32,k)) for k in range(3)] for r in (pa,pb)],'ms / 100k','Echo 32 octets')
plt.show()
report([[n,fmt(reg(na,n)),fmt(reg(nb,n)),ratio(st.median(reg(na,n)),st.median(reg(nb,n)))] for n in ns],['Ressources','Avant (ms)','Après (ms)','Variation'])
report([[x['case'],x['code'],y['code']] for x,y in zip(a['checks'],b['checks'])],['Contrôle','Avant','Après'])""",
        ),
        (
            "md",
            "## 2. Concurrence et endurance\nLa topologie des ressources influe sur la contention. Les mesures sur une machine ne sont pas un engagement de débit. Le RSS est courant, pas un détecteur de fuite.",
        ),
        (
            "code",
            """def throughput(r,t,ind):
    return [float(x[4])/float(x[5])/1000 for x in r if x[0]=='concurrency' and int(x[1])==t and int(x[2])==ind]
fig,ax=plt.subplots(1,2,figsize=(11,4),layout='constrained')
for r,c,label in zip((pa,pb),colors,labels):
    for ind,style in [(0,'-'),(1,'--')]:
        ax[0].plot([1,2,4],[st.median(throughput(r,t,ind)) for t in (1,2,4)],color=c,linestyle=style,marker='o',label=label+(' / indépendantes' if ind else ' / partagée'))
ax[0].set(xlabel='Threads',ylabel='Millions appels/s',title='Topologie');ax[0].legend(frameon=False,fontsize=8)
for r,c,label in zip((a,b),colors,labels):
    ax[1].plot([x['cycle'] for x in r['endurance']],[x['rss_mib'] for x in r['endurance']],color=c,label=label)
ax[1].set(xlabel='Cycle',ylabel='RSS courant (Mio)',title='100 cycles / 303 000 actions');ax[1].legend(frameon=False)
plt.show()
def py(r,c):return [x['ms'] for x in r['rows'] if x['case']==c]
report([[c,fmt(py(a,c)),fmt(py(b,c)),ratio(st.median(py(a,c)),st.median(py(b,c)))] for c in dict.fromkeys(x['case'] for x in a['rows'])],['Route Python','Avant (ms)','Après (ms)','Variation'])""",
        ),
    ],
}


def build(bench: str, directory: Path) -> None:
    cells = [
        nb.v4.new_markdown_cell(INTRO[bench]),
        nb.v4.new_markdown_cell(
            "## Provenance et protocole\n"
            "Les fichiers baseline.json et results.json contiennent les observations brutes, "
            "les identifiants de run, la date, les commits et les empreintes vérifiées. "
            "Les runners de ce dossier permettent de reproduire les expériences avec des ZIP "
            "explicitement identifiés. L'ancienne révision reste dans le commit "
            "dc4ed7c1e43e422b8dc51c2558dfaa31dd7fd0ec. "
            "Le nouveau candidat n'est pas une réception M01 ni une publication V1."
        ),
        nb.v4.new_code_cell(COMMON),
    ]
    for kind, source in CELLS[bench]:
        cell = nb.v4.new_markdown_cell if kind == "md" else nb.v4.new_code_cell
        cells.append(cell(source))
    cells.append(
        nb.v4.new_markdown_cell(
            "## Limites\nLes mesures techniques et leurs variations ne constituent ni une "
            "preuve d'avantage scientifique TL, ni des seuils d'acceptation. "
            "Les comparaisons s'appliquent aux entrées, compilateurs et configurations enregistrés. "
            "Consulter les fichiers bruts et les manifestes pour toute réanalyse."
        )
    )
    notebook = nb.v4.new_notebook(
        cells=cells,
        metadata={
            "kernelspec": {"display_name": "Python 3", "language": "python", "name": "python3"},
            "language_info": {"name": "python"},
        },
    )
    NotebookClient(
        notebook, timeout=180, resources={"metadata": {"path": str(directory)}}
    ).execute()
    if not any(
        "image/png" in output.get("data", {})
        for cell in notebook.cells
        for output in cell.get("outputs", [])
    ):
        raise RuntimeError("Notebook execution produced no embedded chart")
    nb.write(notebook, directory / (NAMES[bench] + ".ipynb"))


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bench", choices=sorted(NAMES), required=True)
    parser.add_argument("--directory", type=Path, required=True)
    args = parser.parse_args()
    build(args.bench, args.directory.resolve())


if __name__ == "__main__":
    main()
