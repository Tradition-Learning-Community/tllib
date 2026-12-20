import pytest

pytest.importorskip("plotly")
pytest.importorskip("networkx")
pytest.importorskip("streamlit")

from tl_experimental import Disciple, Mission, Problem, TLSystem, Session
from tl_experimental.reporting import snapshot, export_report
from tl_experimental.visualization import (
    metric_figure, lineage_figure, activity_figure, cost_figure, comparison_figure,
)


def test_figures_and_monitor(tmp_path):
    from streamlit.testing.v1 import AppTest
    from pathlib import Path
    import tl_experimental.monitor as monitor
    d = Disciple("D")
    session = Session(tmp_path / "session", TLSystem(Mission("E"), Problem("P"), disciples=[d]))
    report = snapshot(session)
    for fig in (metric_figure(report, "score"), lineage_figure(report),
                activity_figure(report), cost_figure(report),
                comparison_figure({"A": report}, "score")):
        assert fig.to_json()
    root = export_report(report, tmp_path / "report")
    app = AppTest.from_file(str(Path(monitor.__file__))).run()
    app.sidebar.text_input[0].set_value(str(root / "report.json")).run()
    assert not app.exception
