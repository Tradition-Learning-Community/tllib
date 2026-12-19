from tl_experimental import TLSystem, Mission, Problem
from tl_experimental.workspace import Workspace


def test_verbose_is_display_only(capsys):
    quiet = TLSystem(Mission("E"), Problem("P"))
    assert capsys.readouterr().out == ""
    loud = TLSystem(Mission("E"), Problem("P"), verbose=True)
    assert "created" in capsys.readouterr().out
    assert [e.operation for e in quiet.history] == [e.operation for e in loud.history]


def test_temporary_cleanup_preserves_durable_files(tmp_path):
    with Workspace(tmp_path / "experiment") as workspace:
        temporary = workspace.temp / "scratch"
        temporary.write_text("temporary")
        durable = workspace.root / "result"
        durable.write_text("retained")
    assert not temporary.exists()
    assert durable.read_text() == "retained"
