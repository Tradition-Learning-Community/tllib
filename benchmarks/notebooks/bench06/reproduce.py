"""Reproduce BENCH06 using the exact M01 archives; write a fresh run directory."""
import argparse, hashlib, json, os, pathlib, platform, subprocess, sys, tarfile, zipfile
P=pathlib.Path
HERE=P(__file__).resolve().parent
parser=argparse.ArgumentParser();parser.add_argument('--archives',type=P,required=True);parser.add_argument('--output',type=P,required=True);args=parser.parse_args()
output=args.output.resolve();output.mkdir(parents=True,exist_ok=False)
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
expected={'M01-linux-abi3.zip':'165d6b60f8a6718747e41daa855ca6f2cc5e93cb8c52bcbdba2915ae0c94c7a3','M01-linux-sdk.zip':'cd4cb942a7cd726d78f0b8778606cfbef38024a61327ab75c290d1aa8fba6664'}
for name,digest in expected.items():
    path=args.archives/name
    if sha(path)!=digest:raise ValueError(f'Unexpected archive digest: {name}')
    target=output/('wheel' if 'abi3' in name else 'sdk_zip');target.mkdir()
    with zipfile.ZipFile(path) as z:z.extractall(target)
    manifest=json.loads((target/'provenance.json').read_text());assert manifest['commit']=='68c783ab6ff263cff7cef04185bb328bc0a732c8'
    item=target/manifest.get('wheel',manifest.get('archive',''));assert sha(item)==manifest['sha256']
wheel=next((output/'wheel').glob('*.whl'));sdk=output/'sdk';sdk.mkdir()
with tarfile.open(next((output/'sdk_zip').glob('*.tar.gz'))) as t:t.extractall(sdk,filter='data')
install=output/'installed';subprocess.run([sys.executable,'-m','pip','install','--no-deps','--no-index','--target',str(install),str(wheel)],check=True)
env=dict(os.environ,PYTHONPATH=str(install));subprocess.run([sys.executable,str(HERE/'run.py'),str(output/'BENCH06-RUN001.json')],env=env,check=True,cwd=output)
for source,result in [('native.cpp','BENCH06-NATIVE-RUN001.csv'),('probe.cpp','BENCH06-PROBE-RUN001.csv')]:
    exe=output/P(source).stem
    subprocess.run(['g++','-O3','-std=c++20','-pthread','-I'+str(sdk/'include'),str(HERE/source),str(sdk/'lib/libtllib_native.a'),'-o',str(exe)],check=True)
    with (output/result).open('w') as f:subprocess.run([str(exe)],stdout=f,check=True)
(output/'environment.json').write_text(json.dumps({'python':sys.version,'platform':platform.platform(),'compiler':subprocess.check_output(['g++','--version'],text=True).splitlines()[0],'outer_sha256':expected,'affinity':sorted(os.sched_getaffinity(0))},indent=2))
