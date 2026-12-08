import nbformat as nb
from nbclient import NotebookClient
from pathlib import Path
from nbconvert import HTMLExporter

p = Path(__file__).resolve().parent
cells = []


def md(s):
    cells.append(nb.v4.new_markdown_cell(s))


def code(s):
    cells.append(nb.v4.new_code_cell(s))


md("""# TLC / BENCH06 — Intelligent Runtime
**RUN001 · M01 · Actual installed product · Engineering experiment**

> One registry, heterogeneous resources, controlled incidents, concurrent traffic, and a repeated load. Can the native runtime preserve the selected resource, data, access rights and unresolved scientific status, while keeping orchestration costs manageable?

This is a technical workload, not a simulation of learning or a scientific TL oracle. The echo and SHA-256 providers implement fixture operations only. Public `ProviderRegistry`, `ResourceOwner`, `ResourceBinding`, opaque examination and cancellation are used without changing production code. The same SDK and ABI3 wheel are used as BENCH04/05.

## Experiment design

- **Traffic:** 40% digest, 30% echo, 10% zero-copy buffer metadata, 10% unresolved examination, 10% explicitly evaluated examination with unresolved provider status. An additional denied request per 100 operations tests isolation. No automatic retry or external mutation.
- **Comparators:** direct fixture vs runtime, bound vs legacy unbound native port, same vs independent resources. These are not equivalent full contract implementations.
- **Evidence:** 5 repetitions, all outputs checked. 20 additional mixed-load cycles, 15 Python preflight/incident checks, two deterministic native contention checks. Native registration scaling separates setup from timed publication. Ordinary allocation counts are measured separately from time.

### Reproduction
Download [wheel artifact](https://github.com/Tradition-Learning-Community/tllib/actions/runs/48105188427/artifacts/16189340081) and [SDK artifact](https://github.com/Tradition-Learning-Community/tllib/actions/runs/48105188837/artifacts/16187579629). Save as `M01-linux-abi3.zip` and `M01-linux-sdk.zip`. Run `python reproduce.py --archives /path/to/zips --output /new/run/directory`. Use a new directory for every run. This notebook renders the preserved RUN001 results; reproduction is explicit, not a hidden re-execution of a different binary.""")
code("""import json, csv, statistics as st
from pathlib import Path
from collections import defaultdict
import matplotlib.pyplot as plt
import numpy as np
D = Path.cwd()
r = json.loads((D/'BENCH06-RUN001.json').read_text())
p = json.loads((D/'provenance.json').read_text())
native = list(csv.reader((D/'BENCH06-NATIVE-RUN001.csv').open()))
probe = list(csv.reader((D/'BENCH06-PROBE-RUN001.csv').open()))
assert len(r['rows']) == 50 and len(r['checks']) == 15
assert len(r['endurance']) == 20
assert len([x for x in native if x[0]=='guard']) == 2
assert len([x for x in probe if x[0]=='route']) == 45
assert len([x for x in probe if x[0]=='concurrency']) == 30
print('Source:', p['source'], '\\nCI:', p['ci_merge'], '\\nSnapshot:', p['snapshot'])
print('Wheel:', p['wheel_manifest']['wheel'], '\\nCompiler:', p['compiler'])
print('CPU affinity:', p['cpu_affinity'], 'quota:', p['cpu_quota'])
print('All recorded checks and output observations passed.')
plt.rcParams.update({'figure.dpi':145,'axes.spines.top':False,'axes.spines.right':False,'font.size':10})
def median_py(name):return st.median(x['ms'] for x in r['rows'] if x['case']==name)
def finish(fig,name):
    fig.tight_layout();fig.savefig(D/name,dpi=160,bbox_inches='tight');plt.show();plt.close(fig)""")
md("""## 1 — Mixed traffic and incident isolation
Every provider output is checked against the fixture, including the embedded NUL payload. Resource inspection does not grant implicit mutation or interpretation. Cancellation before an external call is distinct from an indeterminate outcome after an external call.""")
code("""for c in r['checks']: print(f"{c['case']:30} {c['code']}")
print('Native contention:', [x[1] for x in native if x[0]=='guard'])
fig,ax=plt.subplots(figsize=(8,3.3))
labels=['Digest','Echo','Buffer inspection','Unresolved exam','Evaluated exam','Denied']
counts=[1200,900,300,300,300,30]
ax.barh(labels[::-1],counts[::-1],color=['#ba7650','#297e83','#297e83','#5485a7','#5485a7','#5485a7'])
for i,v in enumerate(counts[::-1]): ax.text(v+12,i,str(v),va='center')
ax.set_xlim(0,1400);ax.set_xlabel('Requests / checks per cycle');ax.set_title('A heterogeneous runtime workload · 3,030 actions')
finish(fig,'figure1.png')
print('Median mixed cycle (ms):', median_py('mixed runtime'))""")
md("""## 2 — Cost of orchestration
SHA-256 computation becomes more expensive as the payload grows; direct versus registry invocation exposes the relative weight of dispatch and conversion. Native echo isolates the copying and validation path. Neither direct comparator implements the complete runtime contract.""")
code("""sizes=[32,4096,65536]
fig,ax=plt.subplots(figsize=(8,4))
for route,label in [('direct','Direct SHA-256'),('registry','tllib Python provider')]:
    med=[median_py(f'{route} hash {size}')*1000/3000 for size in sizes]
    ax.plot(sizes,med,'o-',label=label)
ax.set_xscale('log');ax.set_yscale('log');ax.set_xticks(sizes,['32 B','4 KiB','64 KiB']);ax.set_ylabel('Median µs / request');ax.set_title('Provider dispatch vs payload computation');ax.legend();ax.grid(alpha=.2)
finish(fig,'figure2.png')
for size in sizes:
    direct=median_py(f'direct hash {size}');via=median_py(f'registry hash {size}')
    print(size, f'{direct:.3f} → {via:.3f} ms; {via/direct:.2f}×; incremental {(via-direct)*1000/3000:.2f} µs')
print('Native allocations (size, route, calls, bytes):')
for x in probe:
    if x[0]=='allocation': print(*x[1:])""")
code("""fig,ax=plt.subplots(figsize=(8,4))
for route,label in [(0,'Direct echo'),(1,'Legacy unbound port'),(2,'Resource-bound port')]:
    vals=[st.median(float(x[5])*1000/int(x[4]) for x in probe if x[0]=='route' and int(x[1])==size and int(x[2])==route) for size in sizes]
    ax.plot(sizes,vals,'o-',label=label)
ax.set_xscale('log');ax.set_yscale('log');ax.set_xticks(sizes,['32 B','4 KiB','64 KiB']);ax.set_ylabel('Median µs / request');ax.set_title('Native echo · ownership and contract overhead');ax.legend();ax.grid(alpha=.2)
finish(fig,'figure3.png')""")
md("""## 3 — Parallel callers and resource topology
The native probe uses local success counters and waits for the workers before starting the timer. It measures the shared resource and independent resource topologies. Both are explicitly authorized for concurrent read access; the refusal cases deliberately use incompatible access. The Python case uses 64 KiB SHA-256 callbacks; it is not a native echo comparison. CPU scheduling and a four-core quota introduce variability. The first native timing series includes shared instrumentation counters and is retained only as diagnostic evidence.""")
code("""fig,ax=plt.subplots(figsize=(8,4))
for independent,label in [(0,'Shared resource'),(1,'Independent resources')]:
    med=[];lo=[];hi=[]
    for w in [1,2,4]:
        v=[200000/float(x[5])/1000 for x in probe if x[0]=='concurrency' and int(x[1])==w and int(x[2])==independent]
        med.append(st.median(v));lo.append(min(v));hi.append(max(v))
    ax.plot([1,2,4],med,'o-',label=label);ax.fill_between([1,2,4],lo,hi,alpha=.12)
ax.set_xticks([1,2,4]);ax.set_xlabel('Native caller threads');ax.set_ylabel('Million successful calls/s');ax.set_title('Concurrency depends on resource topology');ax.legend();ax.grid(alpha=.2)
finish(fig,'figure4.png')
for w in [1,2,4]:print('Python callers',w,'median ms',median_py(f'shared hash threads {w}'))""")
md("""## 4 — Registry construction and endurance
The source implementation scans existing slots for alias consistency and for conflicts between bound and unbound capabilities on every registration. This predicts quadratic construction work in the current implementation. The measured timings are not a formal complexity proof, but justify a targeted index design. The repeated mixed workload only establishes short-run stability under this particular fixture, not absence of memory leaks.""")
code("""fig,ax=plt.subplots(figsize=(8,4))
for n in [100,1000,4000]:
    vals=[float(x[3]) for x in native if x[0]=='registry' and int(x[1])==n]
    print(n,'bindings; median ms',st.median(vals))
    ax.scatter([n]*len(vals),vals,alpha=.5,color='#5485a7')
ns=[100,1000,4000];ms=[st.median(float(x[3]) for x in native if x[0]=='registry' and int(x[1])==n) for n in ns]
ax.plot(ns,ms,'o-',color='#297e83',label='Median measured');ax.set_xscale('log');ax.set_yscale('log');ax.set_xlabel('Registered resource bindings');ax.set_ylabel('Construction ms');ax.set_title('Frozen registry setup cost');ax.grid(alpha=.2);ax.legend()
finish(fig,'figure5.png')
fig,ax=plt.subplots(figsize=(8,4));cycles=[x['cycle'] for x in r['endurance']]
ax.plot(cycles,[x['ms'] for x in r['endurance']],'o-',label='Cycle latency',color='#5485a7');ax.set_xlabel('Cycle');ax.set_ylabel('Milliseconds');ax.set_title('Repeated mixed traffic · 60,600 actions')
ax2=ax.twinx();ax2.plot(cycles,[x['rss_mib'] for x in r['endurance']],'s--',label='RSS',color='#297e83');ax2.set_ylabel('RSS MiB');ax2.set_ylim(0, max(x['rss_mib'] for x in r['endurance'])*1.2);ax.legend(loc='upper left');ax2.legend(loc='lower right');ax.grid(alpha=.15)
finish(fig,'figure6.png')""")
md("""## 5 — Engineering decisions (proposed, not implemented)
1. Index the declared resource identity and access-gate identity during registry construction, and index capability selection mode. Preserve all alias and bound/unbound conflict checks. Measure setup again, including alias-heavy negative cases.
2. Profile copying of the effective request and payload, and avoid unnecessary copies without changing provider ownership, configuration isolation or public ABI arbitrarily. Preserve response validation and cancellation safe points. The probe counts ordinary global C++ allocations only, not every allocator.
3. Investigate shared lease/cache-line contention. Independent resources have better throughput in this run. Do not relax access rights or concurrent-safe declarations. Distinguish the cost of atomics from allocator and host scheduling through profiling.
4. Retain explicit failure and indeterminate outcome semantics; never silently retry provider effects. Expand endurance with longer runs and memory tooling before making leak claims.

**Scope:** synthetic fixtures, one Linux environment, no GPU, no scientific evaluation claim, no product modification. Initial Python trial failed because the benchmark rebound its global workload inputs; the corrected replay captured the intended inputs and passed. The old incomplete trial is not counted. Source and raw evidence are supplied; GitHub publication is deferred until the consolidated optimization and replay phase.""")
n = nb.v4.new_notebook(
    cells=cells,
    metadata={
        "kernelspec": {"display_name": "Python 3", "language": "python", "name": "python3"},
        "language_info": {"name": "python", "version": "3.13"},
    },
)
NotebookClient(n, timeout=120, resources={"metadata": {"path": str(p)}}).execute()
nb.write(n, p / "TLC-BENCH06-Intelligent-Runtime.ipynb")
body, _ = HTMLExporter(template_name="lab").from_notebook_node(n)
(p / "TLC-BENCH06-Intelligent-Runtime.html").write_text(body)
print("Executed", sum(c.cell_type == "code" for c in n.cells), "code cells")
