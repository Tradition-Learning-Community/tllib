"""Synthetic verification of the campaign foundation; no benchmark."""
import tempfile
import numpy as np
from .constitution import constitute, recruit_branch
from .operations import MeasuredOperations
from .instrumentation import ResourceBudget
from tl_experimental import Message, Principle

class Fixture:
    training_pool_size = 20
    def subset(self, n, seed):
        return np.arange(n)
    def training(self, ids):
        ids = np.asarray(ids)
        return np.ones((len(ids),28,28), dtype=np.uint8), ids % 10

def verify():
    with tempfile.TemporaryDirectory() as root:
        ops = MeasuredOperations(root, root, ResourceBudget(memory_bytes=8*1024**3),
                                 repository=Fixture())
        c = constitute(ops, names=("D1","D2","D3"), initial_size=20)
        assert len(c.messages) == 10 and len(c.principles) == 8
        assert all(len({row[2] for row in m.content}) == 1 for m in c.messages)
        assert len(c.system.objects_for(c.master.id, Message)) == 10
        assert len(c.system.objects_for(c.master.id, Principle)) == 8
        assert all(not c.system.objects_for(d.id) for d in c.disciples)
        assert len(c.system.filiations) == 3
        assert not c.system.cohorts
        assert c.system.generations['G1'] == tuple(d.id for d in c.disciples)
        try:
            recruit_branch(c, c.disciples[0], names=('D4','D5','D6'),
                           cohort_members=('D4','D5','D6'), cohort_name='C1',
                           objective='Shared classification investigation')
        except ValueError:
            pass
        else:
            raise AssertionError('Unqualified relay accepted')
        assert len(c.system.filiations) == 3
        assert ops.report.state["original_reads"] == 20
        assert ops.report.state["trainings"] == 0

if __name__ == "__main__":
    verify()
