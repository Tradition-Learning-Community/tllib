from pathlib import Path
import nbformat as nb
from nbclient import NotebookClient
from nbconvert import HTMLExporter

p = Path(__file__).resolve().parent
cells = []


def md(s):
    cells.append(nb.v4.new_markdown_cell(s))


def code(s):
    cells.append(nb.v4.new_code_cell(s))


md("""# TLC · BENCH05 / Numerical Dynamics
### Precision, throughput & the cost of guarantees
**RUN001 — M01 • actual installed C++20 SDK & Python ABI3 wheel**

A numerical resource contains rows of 48 supplied float64 values. Each row is examined through nine public calls: cohort distance and cosine, weighted health, four resistances, two strict predicates, two fidelity observations, reproduction rate and regime. The ten outputs are checked against independent reference arithmetic. A second scenario evolves the input profiles and supplied observations through 40 synthetic cycles.

**Experimental question.** Can the native engine preserve numerical stability and its local contracts while sustaining large numbers of operations? Which costs originate in arithmetic, error handling, explicit compatibility and the Python boundary?

The fixtures are technical, not scientific observations; no complete TL system, learning, community evolution or new scientific relation is asserted. The generator is not a TL operator. Profile dimensions and normative constants remain fixed.""")
md("""## 01 · Provenance and reproduction
The original CI packages are available from [SDK Linux](https://github.com/Tradition-Learning-Community/tllib/actions/runs/48105188837/artifacts/16187579629) and [wheel ABI3](https://github.com/Tradition-Learning-Community/tllib/actions/runs/48105188427/artifacts/16189340081). The runners check ZIP and inner artifact digests, source commit provenance and locked scientific snapshot, install the wheel outside the source tree and compile a C++ consumer against the SDK. No alternative normative implementation is installed.

The data files are immutable measured RUN001 evidence. Set `REPRODUCE=True` to execute the experiments into new files (Linux, CPython 3.12–3.14 compatible ABI3 wheel, NumPy, GCC/C++20; use compatible glibc and libstdc++). Analysis additionally requires matplotlib and Jupyter. The archive does not contain the original CI binary packages.""")
code(
    """from pathlib import Path
import csv, json, hashlib, subprocess, sys, statistics as st, ast
import numpy as np
import matplotlib.pyplot as plt
from IPython.display import display, Markdown
ROOT=Path.cwd()
REPRODUCE=False
if REPRODUCE:
    for runner, output in [('run.py','BENCH05-REPRODUCTION.json'),('extended_probe.py','BENCH05-EXTENDED-REPRODUCTION.json')]:
        subprocess.run([sys.executable,runner,'--sdk-zip','M01-linux-sdk.zip','--wheel-zip','M01-linux-abi3.zip','--output',output],check=True)
    subprocess.run([sys.executable,'allocation_probe.py','--sdk-zip','M01-linux-sdk.zip','--output','BENCH05-ALLOCATION-REPRODUCTION.csv'],check=True)
run=json.loads((ROOT/'BENCH05-RUN001.json').read_text())
ext=json.loads((ROOT/'BENCH05-EXTENDED-RUN001.json').read_text())
allocmeta=json.loads((ROOT/'BENCH05-DIAGNOSTIC-RUN001.provenance.json').read_text())
replaymeta=json.loads((ROOT/'BENCH05-ALLOCATION-REPLAY001.provenance.json').read_text())
digest=lambda name: hashlib.sha256((ROOT/name).read_bytes()).hexdigest()
assert digest('run.py')==run['runner_sha256'] and digest('numerical_dynamics.cpp')==run['source_sha256']
for m in (ext,allocmeta,replaymeta):
    assert m['commit']==run['commit']
    for name,h in m['source_sha256'].items(): assert digest(name)==h,name
assert digest('BENCH05-DIAGNOSTIC-RUN001.csv')==allocmeta['csv_sha256']
assert digest('BENCH05-ALLOCATION-REPLAY001.csv')==replaymeta['csv_sha256']
assert allocmeta['allocation_summary']==replaymeta['allocation_summary']
assert len(run['raw'])==75 and len(run['stress'])==20 and len(ext['negative_checks'])==7 and len(ext['epochs'])==40
assert all(x['passed'] for x in run['stress']+ext['negative_checks'])
print('Source HEAD:',run['head'],'\\nCI merge:',run['commit'],'\\nSnapshot:',run['sdk']['specs_commit'])
print('CPU:',run['cpu'],'| pinned CPU:',run['pinned_cpu'],'| Python:',run['python'],'| NumPy:',run['numpy'])
print('Compiler:',run['compiler'],'| 5 repetitions per main configuration')
print('Verified output comparisons (timed main runs):',f"{sum(x['verified_outputs'] for x in run['raw']):,}")
print('Max absolute discrepancy:',max(x['max_abs_error'] for x in run['raw']))""".replace(
        "\\n", "\n"
    )
)
# Correct the source literal: actual newline in a quoted Python string would break it.
cells[-1].source = (
    cells[-1]
    .source.replace("'\nCI merge:", "'\\nCI merge:")
    .replace("'\nSnapshot:", "'\\nSnapshot:")
)
md("""## 02 · Evolving numerical resources
The 40-cycle experiment supplies 1,500 independent rows per cycle. A deterministic periodic input generator interpolates the two 12-coordinate profiles and varies supplied predicate operands and integer counts. It does not derive health, fairness, robustness or propagation from each other. Every output is checked against the reference, including exact classifications.

These plots show measured tllib outputs (not artistic predictions). Cosine quantiles describe the variation across rows, not a confidence interval. The reproduction categories are the exact classifications of supplied counts only.""")
code("""plt.rcParams.update({'figure.dpi':135,'axes.spines.top':False,'axes.spines.right':False,'font.size':10})
e=ext['epochs'];c=np.array([x['cycle'] for x in e]);get=lambda k:np.array([x[k] for x in e])
fig,ax=plt.subplots(2,2,figsize=(12,7.0),layout='constrained')
ax[0,0].plot(c,get('distance_median'),lw=2);ax[0,0].set(title='Profile distance • median',ylabel='Euclidean distance')
ax[0,1].fill_between(c,get('cosine_q10'),get('cosine_q90'),alpha=.18,label='10th–90th percentile');ax[0,1].plot(c,get('cosine_median'),lw=2,label='Median');ax[0,1].set(title='Profile orientation',ylabel='Cosine similarity');ax[0,1].legend(frameon=False)
ax[1,0].plot(c,100*get('fairness_true_fraction'),lw=2,label='Fairness predicate');ax[1,0].plot(c,100*get('robustness_true_fraction'),lw=2,label='Robustness predicate');ax[1,0].set(title='Strict predicates on supplied inputs',ylabel='True results (%)');ax[1,0].legend(frameon=False)
reg=np.array([x['regimes'] for x in e]).T;ax[1,1].stackplot(c,*reg,labels=['Decline','Fragile stability','Expansion'],alpha=.8);ax[1,1].set(title='Classification of supplied reproduction rates',ylabel='Rows');ax[1,1].legend(frameon=False,loc='upper right',fontsize=8)
for a in ax.ravel():a.set_xlabel('Input cycle');a.grid(alpha=.18)
fig.suptitle('NUMERICAL DYNAMICS  /  60,000 rows across 40 synthetic cycles',fontweight='bold');plt.show()
print('All cycle outputs verified; max absolute discrepancy:',max(x['max_abs_error'] for x in e))""")
md("""## 03 · Throughput across five execution paths
The primary experiment has 3 sizes × 5 variants × 5 repetitions. Each native run reads pre-generated binary float64 input, warms up, times only computation and output writes into a preallocated vector, and writes a binary result after timing. Python and NumPy start from the same prepared ndarray and include their output allocation; pure Python also converts the input to lists. Process startup, input generation and file transfer are excluded. These are therefore prepared-input paths, not identical end-to-end resource-management costs.

The direct references do arithmetic on admissible supplied values. They are not equivalents of the entire public API's validation and failure contract. NumPy is vectorized; Python tllib makes nine scalar calls per row. No parallelism is used; one CPU is pinned and numerical thread variables are set to 1. Ranges show five observed minima and maxima, not confidence intervals.""")
code("""modes=['cpp_direct','numpy','tllib_cpp','tllib_python','python'];labels=['C++ direct','NumPy','tllib C++','tllib Python','Python']
ns=[1000,10000,100000];summary=run['summary'];row=lambda n,m:next(x for x in summary if (x['n'],x['mode'])==(n,m))
fig,ax=plt.subplots(1,2,figsize=(12,4.7),layout='constrained')
for m,label in zip(modes,labels):
    r=[row(n,m) for n in ns];y=np.array([x['median_ms'] for x in r]);ax[0].errorbar(ns,y,yerr=[y-np.array([x['min_ms'] for x in r]),np.array([x['max_ms'] for x in r])-y],marker='o',capsize=3,label=label)
ax[0].set(xscale='log',yscale='log',xlabel='Rows',ylabel='Elapsed (ms)',title='Scaling from 1,000 to 100,000 rows');ax[0].legend(frameon=False,fontsize=8)
v=[row(100000,m)['median_ms'] for m in modes];ax[1].barh(labels,v);ax[1].invert_yaxis();ax[1].set(xscale='log',xlabel='Median duration (ms, log scale)',title='100,000 rows')
for i,a in enumerate(v):ax[1].text(a*1.06,i,f'{a:.2f}',va='center',fontsize=9)
ax[1].set_xlim(1,3000)
for a in ax:a.grid(alpha=.2)
fig.suptitle('THROUGHPUT  /  identical numerical outputs, different guarantees',fontweight='bold');plt.show()
for n in ns:print(f'{n:>7,}', ' | '.join(f'{row(n,m)["median_ms"]:9.3f}' for m in modes))""")
md("""## 04 · Numerical stability and refusal boundaries
At extreme magnitudes, naive sum-of-squares arithmetic can underflow or overflow. The tllib public operation is compared against `math.dist` and a scaled normalized inner product for seven scales from 1e−300 to 1e300. The nominal cosine is 0.56. The error tolerance is a benchmark criterion, not a scientific threshold. Slight floating-point excursions beyond the mathematical cosine interval are visible in the cycle data at identical profiles; the experiment does not silently clamp or redefine the output contract.

The cases at one ULP below, exactly at, and one ULP above each published strict threshold verify the comparison rule. Missing operands, absent providers' supplied quantities, incompatible signatures and strided views are checked for exact stable error codes. No failed case is discarded.""")
code("""cases=[x for x in run['stress'] if x['case'].startswith('cohort_scale')];exps=np.array([int(x['case'].split('1e')[1]) for x in cases]);actual=np.array([ast.literal_eval(x['actual']) for x in cases]);expected=np.array([ast.literal_eval(x['expected']) for x in cases])
fig,ax=plt.subplots(1,2,figsize=(12,4),layout='constrained')
ax[0].plot(exps,actual[:,1],marker='o',label='tllib');ax[0].plot(exps,expected[:,1],'--',label='Reference');ax[0].set(xlabel='Input scale exponent',ylabel='Cosine',ylim=(0,1),title='Scale invariance');ax[0].legend(frameon=False)
ax[1].plot(exps,np.abs(actual[:,0]-expected[:,0])/expected[:,0],marker='o');ax[1].set(xlabel='Input scale exponent',ylabel='Relative distance error',title='Distance accuracy');ax[1].ticklabel_format(axis='y',style='sci',scilimits=(0,0))
for a in ax:a.grid(alpha=.2)
fig.suptitle('NUMERICAL ROBUSTNESS  /  seven scales, 27 boundary checks passed',fontweight='bold');plt.show()
for x in run['stress']+ext['negative_checks']:print(('PASS' if x['passed'] else 'FAIL'),x['case'],x.get('code',x.get('expected')))""")
md("""## 05 · Separate stability cost from API overhead
A second native consumer compares three paths in the same process, with deterministic randomized order and five warmed runs per path. The stabilized reference uses scaled cosine, iterative `hypot` for norms, finite checks and denominator checks for the supplied rows. It does not implement full typed errors, validation of scientific signatures or the same handling of arbitrary invalid inputs. It is a diagnostic comparator, not a second normative implementation.""")
code("""stable=ext['stable_reference'];smodes=['cpp_direct','cpp_scaled_finite','tllib_cpp'];slabels=['Arithmetic only','Scaled + finite checks','tllib C++'];sv=[st.median(x['ms'] for x in stable if x['mode']==m) for m in smodes]
sig=[st.median(x['ms'] for x in ext['signature_timing'] if x['checked']==c) for c in (False,True)]
fig,ax=plt.subplots(1,2,figsize=(12,4),layout='constrained')
ax[0].barh(slabels,sv);ax[0].invert_yaxis();ax[0].set(xlabel='Median (ms)',title='100,000 complete rows • C++')
for i,v in enumerate(sv):ax[0].text(v+2,i,f'{v:.2f}',va='center');ax[0].set_xlim(0,max(sv)*1.23)
ax[1].barh(['Caller-validated','Explicit signatures'],sig);ax[1].invert_yaxis();ax[1].set(xlabel='Median (ms)',title='10,000 profile + resistance pairs • Python')
for i,v in enumerate(sig):ax[1].text(v+2,i,f'{v:.2f}',va='center');ax[1].set_xlim(0,max(sig)*1.25)
for a in ax:a.grid(alpha=.2,axis='x')
fig.suptitle('COST OF GUARANTEES  /  different validation scopes',fontweight='bold');plt.show()
print('tllib / stabilized C++:',sv[2]/sv[1]);print('Explicit / caller-validated signatures:',sig[1]/sig[0])""")
md("""## 06 · Allocation diagnostic and resource layouts
The experimental consumer intercepts ordinary global C++ `new` and `new[]` calls on a separate counting pass. It uses a deterministic finite fixture of 100,000 rows, not the random main dataset. Counts are requested allocations, not peak or retained bytes, and omit aligned allocation and direct malloc calls. The timing passes run with the replacement allocator present, so they are diagnostic rather than main throughput results. An independent replay against the verified CI ZIP reproduced every count and requested byte total.

Inspection of `src/domains/m01_local_numeric.cpp`, `src/domains/reproduction.cpp` and `src/detail/numeric/vector.hpp` at the source HEAD shows eager construction of error metadata on success paths. This is a concrete candidate for lazy error construction; the diagnostic does not attribute every allocation to that cause.

Contiguous C/F-order and read-only resources are accepted by `inspect_buffer` without payload copies. Arbitrary strided or negative-stride exports are refused at this Python boundary. Explicit copying is measured separately; inspection and copying are not equivalent work. The native C++ ArrayView supports a distinct strided view contract. Do not change the Python acceptance policy without checking buffer ownership and bounds.""")
code("""d=list(csv.reader((ROOT/'BENCH05-DIAGNOSTIC-RUN001.csv').read_text().splitlines()));alloc=allocmeta['allocation_summary'];order=sorted(alloc,key=lambda k:alloc[k][0],reverse=True);med=[st.median(float(r[2]) for r in d if r[0]==k and r[1]!='alloc') for k in order]
fig,ax=plt.subplots(1,2,figsize=(12,4.7),layout='constrained')
ax[0].barh(order,[alloc[k][0] for k in order]);ax[0].invert_yaxis();ax[0].set(xlabel='Ordinary allocation calls / success',title='Allocations on admissible inputs')
ax[1].barh(order,med);ax[1].invert_yaxis();ax[1].set(xlabel='Median ns / call (diagnostic)',title='Separate instrumented timing passes')
for a in ax:a.grid(alpha=.2,axis='x')
fig.suptitle('HOT PATH  /  allocation pressure in successful scalar operations',fontweight='bold');plt.show()
print('Sum for one call to each operation:',sum(v[0] for v in alloc.values()),'allocations;',sum(v[1] for v in alloc.values()),'requested bytes (not resident bytes)')
for x in run['resources']:
    if x['accepted']:print(x['layout'],'accepted:',x['info'])
    else:print(x['layout'],'refused:',x['code'],'| explicit copy',x['copy_bytes'],'bytes; median',round(st.median(x['copy_ms']),3),'ms')""")
md("""## 07 · Engineering decisions for the consolidated M00/M01 improvement pass
1. **P1 — Lazy error metadata:** build owned diagnostic strings only when needed; preserve stable codes, provenance, categories and failure order. Test the same allocation probe before/after.
2. **P1 — Explicit compatibility:** profile repeated Python mapping conversion and native signature construction; consider safe reusable immutable representations or validated handles if the contract permits. Do not bypass validation or reuse stale attestations.
3. **P1 — Coarse-grained numeric execution:** investigate batch dispatch only for independently admissible local operations with preserved output/error boundaries. The nine operations are not a new normative fused operator. Python currently issues per-row calls.
4. **P2 — Robust arithmetic:** measure alternative stable implementations of norm/distance and shared scalar reductions. Retain exact refusal boundaries and numerical accuracy across scale and cancellation. No fast-math or arbitrary clamping.
5. **P2 — Resource layouts:** evaluate whether safely supported Python strided views can avoid explicit copies under ownership, bounds and lifetime constraints. The current rejection is intentional, not a demonstrated functional bug.

**Limits.** One Linux host, synthetic supplied operands, no production code modifications, no end-to-end TL learning, no full scientific qualification implied. Main timings exclude input loading and output serialization; allocation instrumentation is limited. The stress suite does not exhaust all representable inputs or all M01 contracts. The supplemental consumer has compiler warnings from experimental inclusion/formatting; the main consumer built with `-Werror`. No attempt to weaken the product checks was made. BENCH06 remains to be executed on the same baseline before consolidated code changes.""")
nbk = nb.v4.new_notebook(
    cells=cells,
    metadata={
        "kernelspec": {"display_name": "Python 3", "language": "python", "name": "python3"},
        "language_info": {"name": "python", "version": "3.13.5"},
    },
)
nb.validate(nbk)
nbk = NotebookClient(
    nbk, timeout=120, kernel_name="python3", resources={"metadata": {"path": str(p)}}
).execute()
nb.write(nbk, p / "TLC-BENCH05-Numerical-Dynamics.ipynb")
exporter = HTMLExporter(template_name="lab")
body, _ = exporter.from_notebook_node(nbk)
(p / "TLC-BENCH05-Numerical-Dynamics.html").write_text(body)
print(
    "Notebook executed:",
    len(nbk.cells),
    "cells,",
    sum(c.cell_type == "code" for c in nbk.cells),
    "code cells",
)
