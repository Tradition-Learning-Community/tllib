"""Reproduce allocation diagnostic against the installed, verified SDK."""
from run import *
import csv

def main():
 p=argparse.ArgumentParser();p.add_argument('--sdk-zip',type=pathlib.Path,required=True);p.add_argument('--output',type=pathlib.Path,required=True);a=p.parse_args();assert not a.output.exists();aff=sorted(os.sched_getaffinity(0));os.sched_setaffinity(0,{aff[0]})
 with tempfile.TemporaryDirectory() as tmp:
  tmp=pathlib.Path(tmp);sm,sdk=unpack(a.sdk_zip,tmp/'sdkzip',SDK_SHA,'archive',COMMIT);prefix=tmp/'sdk';prefix.mkdir();tarfile.open(sdk).extractall(prefix,filter='data');binary=tmp/'diagnostic';flags=['-std=c++20','-O3','-Wall','-Wextra','-Wno-return-type','-Wno-mismatched-new-delete'];subprocess.run(['g++',*flags,'-I'+str(prefix/'include'),str(ROOT/'diagnostic.cpp'),str(prefix/'lib/libtllib_native.a'),'-o',str(binary)],check=True)
  output=subprocess.check_output([str(binary)],text=True);rows=list(csv.reader(output.splitlines()));assert len(rows)==54;alloc={r[0]:[float(r[2]),float(r[3])] for r in rows if r[1]=='alloc'};assert len(alloc)==9
  a.output.write_text(output);meta=dict(commit=COMMIT,head=HEAD,sdk=sm,sdk_zip_sha256=SDK_SHA,pinned_cpu=aff[0],compiler=subprocess.check_output(['g++','--version'],text=True).splitlines()[0],flags=flags,source_sha256={name:digest(ROOT/name) for name in ('diagnostic.cpp','numerical_dynamics.cpp','allocation_probe.py','run.py')},csv_sha256=digest(a.output),scope='ordinary global C++ new/new[] calls only; not malloc or aligned allocations; separate allocation pass, no live-byte/peak-memory inference',allocation_summary=alloc);a.output.with_suffix('.provenance.json').write_text(json.dumps(meta,indent=2)+'\n');print(alloc)
if __name__=='__main__':main()
