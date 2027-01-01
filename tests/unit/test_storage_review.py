from pathlib import Path

import pytest

from tools import storage_review


def test_review_is_read_only(
    tmp_path: Path, monkeypatch: pytest.MonkeyPatch, capsys: pytest.CaptureFixture[str]
) -> None:
    root = tmp_path / "build"
    root.mkdir()
    monkeypatch.setattr(storage_review, "BUILD", root)
    for name, data in (("a", "one"), ("b", "one"), ("c", "two")):
        (root / name).write_text(data)
    (root / "alias").symlink_to(root / "a")
    (root / "repo" / ".git").mkdir(parents=True)
    (root / "repo" / "copy").write_text("one")
    storage_review.main()
    report = capsys.readouterr().out
    assert "Review 3 ['a', 'b']" in report
    assert "3 files, 1 matching groups" in report
    assert (root / "b").read_text() == "one"


def test_refuse_redirected_root(
    tmp_path: Path, monkeypatch: pytest.MonkeyPatch
) -> None:
    link = tmp_path / "build"
    link.symlink_to(tmp_path, target_is_directory=True)
    monkeypatch.setattr(storage_review, "BUILD", link)
    with pytest.raises(SystemExit):
        storage_review.main()
