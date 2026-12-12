import json
import struct
import sys
from pathlib import Path
from typing import Any

import pytest

from tools.saturn import performance_check as perf
from tools.saturn import sor2_slice_probe as probe_format


def probe(*drops: int) -> dict[str, int]:
    return {
        **dict.fromkeys(perf.COUNTERS, 0),
        "frames": 100,
        "route_ticks": 100,
        "version": 8,
        "stop_why": 0,
        "v1_dropped": len(drops),
        **{f"drop_list{i}": frame for i, frame in enumerate(drops)},
    }


def run(*drops: int) -> dict[str, Any]:
    return {
        "image_sha256": "a" * 64,
        "state_sha256": "b" * 64,
        "route_sha256": "c" * 64,
        "cart": "none",
        "display": "smooth",
        "audio": "streamed",
        "ticks": 100,
        "frames": 100,
        "edition": "USA",
        "profile": "synthetic",
        "metrics": perf.metrics(probe(*drops), 100),
    }


def test_hold_streak_and_truncation() -> None:
    assert run()["metrics"]["longest_hold"] == 0
    assert run(2, 3, 5, 6, 7)["metrics"]["longest_hold"] == 3
    assert run(*range(64))["metrics"]["longest_hold"] == 64
    assert run(*range(65))["metrics"]["longest_hold"] is None
    assert perf.compare(run(1, 4), run(1, 2)) == ["longest_hold"]
    assert "v1_dropped" in perf.compare(run(), run(3))


@pytest.mark.parametrize("field", perf.SETTINGS)
def test_cross_configuration(field: str) -> None:
    other = run()
    other[field] = 99 if field in {"ticks", "frames"} else "f" * 64
    with pytest.raises(ValueError, match=field):
        perf.compare(run(), other)


@pytest.mark.parametrize("field", [*perf.ZERO, "heap_high_water"])
def test_absolute_limits(field: str) -> None:
    bad = run()
    bad["metrics"][field] = 32769
    assert field in perf.compare(bad, bad)


def test_bad_state() -> None:
    for fields in (
        probe(4, 2),
        probe(1, 1),
        probe(101),
        dict(probe(), stop_why=1),
        dict(probe(), version=7),
        dict(probe(), route_ticks=99),
    ):
        with pytest.raises(ValueError):
            perf.metrics(fields, 100)


def test_compare_exit_codes(tmp_path: Path, monkeypatch: pytest.MonkeyPatch) -> None:
    baseline, candidate = tmp_path / "a.json", tmp_path / "b.json"
    monkeypatch.setattr(
        sys, "argv", ["check", "compare", str(baseline), str(candidate)]
    )
    baseline.write_text(json.dumps(run()))
    assert perf.main() == 2
    candidate.write_text(json.dumps(run()))
    assert perf.main() == 0
    candidate.write_text(json.dumps(run(5)))
    assert perf.main() == 1
    candidate.write_text("{}")
    assert perf.main() == 2


def test_record_synthetic_mednafen_state(
    tmp_path: Path, monkeypatch: pytest.MonkeyPatch
) -> None:
    ram = bytearray(probe_format.HIGH_WRAM_SIZE)
    fields = probe(1, 2, 8)
    fields["self"] = probe_format.HIGH_WRAM
    for i, name in enumerate(probe_format.PROBE_FIELDS_V8):
        struct.pack_into(">I", ram, i * 4, fields.get(name, 0))
    ram[:8] = probe_format.MAGIC
    body = b"\x03RAM" + struct.pack("<I", len(ram)) + ram
    state = tmp_path / "test.mca"
    state.write_bytes(
        b"MDFNSVST".ljust(32, b"\0")
        + b"ss".ljust(32, b"\0")
        + struct.pack("<I", len(body))
        + body
    )
    image, route, out = (
        tmp_path / "test.bin",
        tmp_path / "input.txt",
        tmp_path / "out.json",
    )
    image.write_bytes(b"synthetic")
    route.write_bytes(b"test")
    monkeypatch.setattr(
        sys,
        "argv",
        [
            "check",
            "record",
            str(state),
            str(image),
            str(route),
            str(out),
            "--ticks",
            "100",
            "--cart",
            "none",
            "--display",
            "smooth",
            "--audio",
            "streamed",
            "--edition",
            "USA",
            "--profile",
            "synthetic",
        ],
    )
    assert perf.main() == 0
    data = json.loads(out.read_text())
    assert data["metrics"]["longest_hold"] == 2
    assert data["frames"] == 100
    assert perf.main() == 2  # preserve existing reports
    state.write_bytes(b"MDFNSVST".ljust(32, b"\0"))
    out.unlink()
    assert perf.main() == 2
    assert not out.exists()
