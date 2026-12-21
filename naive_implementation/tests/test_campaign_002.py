"""End-to-end campaign probe on a tiny generated dataset, without test access."""
import hashlib
import json
from pathlib import Path
import tempfile
import unittest
import numpy as np
from experiments.campaign_002.campaign import Plan, run_tl
from experiments.campaign_002.informed import run_informed
from experiments.campaign_002.common import DataRepository
from experiments.campaign_002.instrumentation import ResourceBudget

class CampaignProbe(unittest.TestCase):
    def test_training_resume_provenance_and_comparison(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            prepared = root/"data/prepared"
            prepared.mkdir(parents=True)
            images = np.zeros((60,28,28), np.uint8)
            labels = np.repeat(np.arange(10),6)
            for i,y in enumerate(labels):
                images[i,2+y:5+y,5+y:8+y] = 255
            train = np.concatenate([np.arange(c*6,c*6+4) for c in range(10)])
            val = np.concatenate([np.arange(c*6+4,c*6+6) for c in range(10)])
            path = prepared/"fashion_mnist.npz"
            # No test arrays exist. The learning path must not require them.
            np.savez_compressed(path, images=images, labels=labels,
                                train_indices=train, validation_indices=val)
            (root/"data/manifest.json").write_text(json.dumps({
                "prepared_sha256":hashlib.sha256(path.read_bytes()).hexdigest()}))
            repo = DataRepository(root)
            with self.assertRaises(PermissionError):
                repo.final_test()
            with self.assertRaises(ValueError):
                repo.training(val)
            plan = Plan((20,40),("tree","knn"),cycles=4,
                        experience_minimum=2,accuracy_threshold=0.,
                        robustness_threshold=0.)
            budget = ResourceBudget()
            a = run_tl(root,root/"tl",plan,budget,max_runs=2)
            self.assertEqual(a["status"],"pending")
            b = run_tl(root,root/"tl",resume=True)
            self.assertEqual(b["status"],"finished")
            self.assertEqual(len(b["activities"]),4)
            self.assertGreater(b["objects"]["LivedExperience"],0)
            self.assertGreater(b["ledger"]["derived_generated"],0)
            self.assertEqual(b["ledger"]["trainings"],3)
            self.assertFalse(b["test_evaluated"])
            self.assertEqual(len(b["composition_examination"]),1)
            self.assertEqual(len(b["activities"][-1]["supports"]),2)
            self.assertGreater(len(b["activities"][-1]["original_ids"]),0)
            self.assertTrue(any((root/"tl").glob("*.derivations.jsonl")))
            c = run_informed(root,root/"informed",plan,budget,max_runs=2)
            self.assertEqual(c["status"],"pending")
            d = run_informed(root,root/"informed",resume=True)
            self.assertEqual(d["status"],"finished")
            self.assertEqual(d["ledger"]["trainings"],3)
            self.assertFalse(d["test_evaluated"])
            self.assertEqual(len(d["composition_examination"]),1)
            with self.assertRaises(ValueError):
                run_tl(root,root/"conventional_s01",plan,budget)

if __name__ == "__main__":
    unittest.main()
