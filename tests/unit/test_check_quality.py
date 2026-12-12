import json
from pathlib import Path

import pytest

from tools.check_quality import compare, report


@pytest.mark.parametrize("tool", ["ruff", "mypy"])
def test_new_errors_follow_source(tmp_path: Path, tool: str) -> None:
    path = tmp_path / "sample.py"
    path.write_text("a = 1\nb = 2\n")

    def row(number: int) -> str:
        return json.dumps(
            dict(
                file=path.name,
                filename=str(path),
                line=number,
                location={"row": number},
                code="example",
                severity="error",
                message="test",
            )
        )

    old = report(tool, row(1), tmp_path)
    allowed = "\n".join(old)
    assert not compare(old, allowed)
    duplicate = report(tool, row(1) + "\n" + row(1), tmp_path)
    assert len(compare(duplicate, allowed)) == 1
    assert compare(report(tool, row(2), tmp_path), allowed)
    path.write_text("\na = 1\nb = 2\n")
    assert not compare(report(tool, row(2), tmp_path), allowed)
    with pytest.raises(ValueError):
        report(tool, row(10), tmp_path)
