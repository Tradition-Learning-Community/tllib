"""Shared measured operations. Use one instance per strategy, sequentially."""
from pathlib import Path
from dataclasses import replace
import numpy as np
import pickle
from hashlib import sha256
from .common import DataRepository, Evaluator, Ensemble
from .instrumentation import ExperimentReport, ResourceBudget

class MeasuredOperations:
    def __init__(self, root, output, budget=ResourceBudget(), repository=None):
        self.output=Path(output)
        self.report=ExperimentReport(self.output/'ledger.json',budget)
        with self.report.operation('repository initialization'):
            self.repository=repository if repository is not None else DataRepository(root)
    def subset(self,n,seed=0):
        with self.report.operation('subset selection'):
            ids=self.repository.subset(n,seed)
            self.report.selection(self.repository.training_pool_size,len(ids))
            return ids
    def fit(self,model,ids,continue_training=False,augmentations=()):
        ids=np.asarray(ids,dtype=int)
        r=self.report
        with r.operation('fit '+model.config.kind,training=True):
            x,y=self.repository.training(ids); r.access(ids)
            xs=[x]; ys=[y]
            for transform in augmentations:
                z=np.asarray(transform(x.copy()))
                if z.shape!=x.shape or z.dtype!=x.dtype: raise ValueError('augmentation must preserve shape and dtype')
                r.access(ids); r.generated(len(ids)); xs.append(z); ys.append(y)
            def batch(indices):
                indices=np.asarray(indices); original=indices[indices<len(ids)]; derived=indices[indices>=len(ids)]
                r.access(ids[original]); r.access(ids[derived%len(ids)],derived=True)
            model.fit(np.concatenate(xs),np.concatenate(ys),continue_training,on_batch=batch)
        return model
    def evaluate(self,model):
        with self.report.operation('validation'):
            x,y=self.repository.validation(); self.report.validation(len(x)); return Evaluator.evaluate(model,x,y)
    def transfer(self,target,source):
        with self.report.operation('transfer'): return target.transfer_from(source)
    def compose(self,models,weights=None):
        with self.report.operation('composition'): return Ensemble(models,weights)
    def save_model(self,model,name):
        if Path(name).name!=name: raise ValueError('simple filename required')
        with self.report.operation('save model'):
            p=self.output/name; tmp=p.with_suffix(p.suffix+'.tmp')
            if p.exists(): raise FileExistsError(p)
            payload=pickle.dumps(model); tmp.write_bytes(payload); tmp.replace(p)
            self.report.state['events'][-1].update(artifact=name,sha256=sha256(payload).hexdigest())
        self.report.storage(self.output)
        return p
    def load_model(self,name,*,trusted=False):
        if not trusted or Path(name).name!=name: raise ValueError('trusted local artifact required')
        with self.report.operation('load model'):
            records=[e for e in self.report.state['events'] if e.get('artifact')==name and e['status']=='completed']
            if len(records)!=1: raise ValueError('No unique measured local artifact')
            payload=(self.output/name).read_bytes()
            if sha256(payload).hexdigest()!=records[0]['sha256']: raise ValueError('Model artifact integrity mismatch')
            return pickle.loads(payload)

    def fit_admitted(self, model, ids, principle, shifts, *, provenance):
        """Use only independently admitted translations and retain parent IDs."""
        from .augmentation import derive_translations
        import json
        ids = np.asarray(ids, dtype=int)
        r = self.report
        path = self.output / provenance
        if path.parent != self.output or path.exists():
            raise ValueError("New local provenance filename required")
        with r.operation("fit admitted " + model.config.kind, training=True):
            x, y = self.repository.training(ids)
            r.access(ids)
            generated_x, generated_y, parents = [], [], []
            counts = {"accepted": 0, "rejected": 0, "unknown": 0, "error": 0}
            with path.open("x", encoding="utf-8") as stream:
                for dy, dx in shifts:
                    r.access(ids)
                    def account(record):
                        outcome = record["outcome"]
                        if outcome == "exhausted":
                            return
                        counts[outcome] += 1
                        stream.write(json.dumps({**record, "shift": [dy, dx]}) + "\n")
                    rows = ((str(i), (a, b)) for i, a, b in zip(ids, x, y))
                    for derived in derive_translations(principle, rows, ((dy, dx),), account=account):
                        a, b = derived.content
                        generated_x.append(a)
                        generated_y.append(b)
                        parents.append(int(derived.parent_id))
            r.generated(len(parents))
            # Retain rejected attempts separately from accepted productions.
            r.state["events"][-1]["derivations"] = counts
            r.state["events"][-1]["provenance"] = path.name
            r.save()
            all_x = np.concatenate([x, np.asarray(generated_x, dtype=x.dtype)]) if parents else x
            all_y = np.concatenate([y, np.asarray(generated_y, dtype=y.dtype)]) if parents else y
            def batch(indices):
                indices = np.asarray(indices)
                original = indices[indices < len(ids)]
                derived = indices[indices >= len(ids)] - len(ids)
                r.access(ids[original])
                if len(derived):
                    r.access(np.asarray(parents)[derived], derived=True)
            model.fit(all_x, all_y, on_batch=batch)
        return counts

    def evaluate_admitted(self, model, shifts):
        """Fixed clean validation plus admitted, non-cropped translations."""
        from scipy.ndimage import shift
        from sklearn.metrics import accuracy_score
        r = self.report
        with r.operation("validation clean and admitted translations"):
            x, y = self.repository.validation()
            r.validation(len(x))
            clean = Evaluator.evaluate(model, x, y)
            scores = []
            details = []
            for dy, dx in shifts:
                r.validation(len(x))
                z = shift(x, (0, dy, dx), order=0, mode="constant", cval=0)
                a = (x > 0).sum(axis=(1, 2))
                b = (z > 0).sum(axis=(1, 2))
                keep = (a > 0) & (a == b)
                n = int(keep.sum())
                score = None
                if n:
                    r.validation(n)
                    score = float(accuracy_score(y[keep], model.predict(z[keep])))
                    scores.append(score)
                details.append({"shift": [dy, dx], "eligible": n, "total": len(y),
                                "accuracy": score})
            clean["robustness"] = min(scores) if len(scores) == len(shifts) and scores else None
            clean["transformed_validation"] = details
            return clean
