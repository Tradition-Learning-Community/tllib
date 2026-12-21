"""Persistent cooperative accounting; not an OS sandbox. One writer per ledger."""
import json,time,os,sys
try:
    import resource
except ImportError:
    resource = None

def peak_rss_bytes():
    if resource is not None:
        value=resource.getrusage(resource.RUSAGE_SELF).ru_maxrss
        return int(value if sys.platform == "darwin" else value*1024)
    try:
        import psutil
        info=psutil.Process().memory_info()
        return int(info.peak_wset)
    except (ImportError, AttributeError) as exc:
        raise RuntimeError("Peak RSS accounting requires resource or Windows psutil") from exc
from pathlib import Path
from contextlib import contextmanager
from dataclasses import dataclass,asdict
@dataclass(frozen=True)
class ResourceBudget:
    cpu_seconds:float=600
    wall_seconds:float=1800
    memory_bytes:int=2*1024**3
    trainings:int=30
    def __post_init__(self):
        import math
        if any(not math.isfinite(x) or x<=0 for x in (self.cpu_seconds,self.wall_seconds,self.memory_bytes,self.trainings)):
            raise ValueError("Positive finite resource limits required")
class BudgetExceeded(RuntimeError): pass
class ExperimentReport:
    def __init__(self,path,budget=ResourceBudget()):
        self.path=Path(path); self.budget=budget
        self.state=json.loads(self.path.read_text()) if self.path.exists() else {'budget':asdict(budget),'events':[],'original_ids':[],'original_reads':0,'derived_generated':0,'derived_used':0,'validation_reads':0,'cpu_seconds':0.,'wall_seconds':0.,'peak_rss_bytes':0,'trainings':0}
        if self.state['budget']!=asdict(budget): raise ValueError('Budget mismatch')
        if any(e['status']=='pending' for e in self.state['events']): raise RuntimeError('Interrupted operation: reconcile ledger before continuing')
    def save(self):
        self.path.parent.mkdir(parents=True,exist_ok=True); tmp=self.path.with_suffix('.tmp'); tmp.write_text(json.dumps(self.state,indent=2)); os.replace(tmp,self.path)
    def check(self,training=False):
        s=self.state;b=self.budget
        if s['cpu_seconds']>=b.cpu_seconds or s['wall_seconds']>=b.wall_seconds or max(s['peak_rss_bytes'],peak_rss_bytes())>=b.memory_bytes or (training and s['trainings']>=b.trainings): raise BudgetExceeded('Budget reached')
    @contextmanager
    def operation(self,name,training=False):
        if any(e['status']=='pending' for e in self.state['events']): raise RuntimeError('Nested or interrupted ledger operation')
        self.check(training); s=self.state; e={'name':name,'status':'pending','training':training}; s['events'].append(e); s['trainings']+=int(training); self.save(); c=time.process_time(); w=time.perf_counter()
        try:
            yield
        except BaseException as exc:
            e.update(status='failed',error=type(exc).__name__); raise
        else: e['status']='completed'
        finally:
            e['cpu_seconds']=time.process_time()-c; e['wall_seconds']=time.perf_counter()-w; s['cpu_seconds']+=e['cpu_seconds']; s['wall_seconds']+=e['wall_seconds']; s['peak_rss_bytes']=max(s['peak_rss_bytes'],peak_rss_bytes()); self.save()
        self.check()
    def access(self,ids,derived=False):
        ids=list(map(int,ids)); s=self.state
        if derived: s['derived_used']+=len(ids)
        else: s['original_reads']+=len(ids); s['original_ids']=sorted(set(s['original_ids'])|set(ids))
        self.save()
    def selection(self, pool_labels, selected):
        s=self.state
        s['selection_label_reads']=s.get('selection_label_reads',0)+int(pool_labels)
        s['selected_references']=s.get('selected_references',0)+int(selected)
        self.save()
    def generated(self,n): self.state['derived_generated']+=int(n); self.save()
    def validation(self,n): self.state['validation_reads']+=int(n); self.save()
    def storage(self,root):
        self.state['storage_bytes']=sum(p.stat().st_size for p in Path(root).rglob('*') if p.is_file()); self.save()
