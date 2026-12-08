"""Run an additional initialization-granularity diagnostic against the verified SDK."""
import argparse, hashlib, json, os, pathlib, random, statistics, subprocess, tarfile, tempfile, zipfile
from run import COMMIT, SDK_SHA, SNAPSHOT, CATALOG, unpack, digest
ROOT=pathlib.Path(__file__).resolve().parent
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--sdk-zip',type=pathlib.Path,required=True);p.add_argument('--output',type=pathlib.Path,required=True)
a=p.parse_args();assert not a.output.exists()
with tempfile.TemporaryDirectory() as t:
    t=pathlib.Path(t);m,sdk=unpack(a.sdk_zip,t/'sdkzip',SDK_SHA,'archive',COMMIT)
    prefix=t/'sdk';prefix.mkdir()
    with tarfile.open(sdk) as z:z.extractall(prefix,filter='data')
    binary=t/'setup';subprocess.run(['g++','-std=c++20','-O3','-Wall','-Wextra','-Werror','-pthread','-I'+str(prefix/'include'),str(ROOT/'setup_probe.cpp'),str(prefix/'lib/libtllib_native.a'),'-o',str(binary)],check=True)
    cpu=min(os.sched_getaffinity(0));os.sched_setaffinity(0,{cpu})
    def run(chunk):
        x=json.loads(subprocess.check_output([str(binary),'100000',str(chunk)],timeout=60));assert x['checks']=='passed';return x
    chunks=[1000,10000,100000]
    for c in chunks:run(c)
    order=chunks*5;random.Random(42).shuffle(order)
    raw=[run(c) for c in order]
    summary=[]
    for c in chunks:
        rows=[r for r in raw if r['chunk']==c]
        summary.append(dict(chunk=c,setup_ms=statistics.median(r['setup_ms'] for r in rows),peak_mib=statistics.median(r['peak_rss_kib'] for r in rows)/1024,steady_mib=statistics.median(r['rss_kib'] for r in rows)/1024,publications=rows[0]['publications']))
    result=dict(commit=COMMIT,sdk=m,sdk_zip_sha256=SDK_SHA,pinned_cpu=cpu,source_sha256=digest(ROOT/'setup_probe.cpp'),runner_sha256=digest(ROOT/'setup_probe.py'),repetitions=5,raw=raw,summary=summary)
    a.output.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(summary,indent=2))
