"""The song test: only the effects keyed may differ from the host decode."""

from __future__ import annotations

from pathlib import Path
from typing import Any

import pytest

from tools.saturn import audio_gate


def _event(side: str = "left", seconds: float = 0.4) -> dict[str, Any]:
    end = round(seconds * audio_gate.RATE)
    return {"start": 0, "end": end, "side": side, "left_rms": 900.0, "right_rms": 1.0}


def _play(**changes: Any) -> dict[str, Any]:
    return {
        "start": 0,
        "seams": [],
        "locked": True,
        "scan_complete": True,
        "stops_early": False,
        "left_resid_db": -53.0,
        "right_resid_db": -53.0,
        "left_gain": 0.84,
        "events": [_event(), _event("right")],
        "quiet_max_rms": 1.0,
        **changes,
    }


@pytest.mark.parametrize(
    ("changes", "ok"),
    [
        ({}, True),
        ({"locked": False}, False),
        ({"scan_complete": False}, False),
        ({"stops_early": True}, False),
        ({"right_resid_db": -39.0}, False),
        ({"events": [_event(), _event("both")]}, False),
        ({"events": [_event(), _event("right", 4.5)]}, False),  # a channel drops out
        ({"events": [_event(), _event("right"), _event()]}, False),
        ({"events": [_event()]}, False),  # an effect is not heard
    ],
)
def test_only_the_effects_may_differ(
    changes: dict[str, Any], ok: bool, tmp_path: Path, monkeypatch: pytest.MonkeyPatch
) -> None:
    play = _play(**changes)
    assert audio_gate.plays_match([play], 2) is ok
    monkeypatch.setattr(
        audio_gate, "check", lambda *_: {"plays": [play], "seamless": True}
    )
    args = [str(tmp_path / "c.wav"), str(tmp_path / "s.adp"), "--wraps", "1"]
    assert audio_gate.main([*args, "--keyed", "2"]) == (0 if ok else 1)
