"""Synthetic unit tests for single-source hardware sign-off form generation."""

from __future__ import annotations

import json
from pathlib import Path
from typing import Any

import pytest

from tools.saturn.signoff_forms import (
    main,
    render_html,
    render_markdown,
    render_readme,
    validate_spec,
)


def _sample_spec() -> dict[str, Any]:
    return {
        "milestone": "M3.3-hardware",
        "title": "native SoR1 console sign-off",
        "staged_date": "2026-12-20",
        "source_commit": "abcdef12",
        "kit_dir": "build/hardware-m33-sor1/",
        "signoff_record": "research/m3.3-hardware-signoff.md",
        "caveat": "Satiator read times say nothing about a pressed CD's.",
        "images": [
            {
                "folder": "SOR1-M33",
                "starts_as": "The candidate: USA, Streamed, Smooth",
                "build_setting": "none",
                "bin_sha256": "a" * 64,
                "cue_sha256": "b" * 64,
            },
            {
                "folder": "SOR1-M33-JP",
                "starts_as": "Japanese edition (Bare Knuckle)",
                "build_setting": "SOR1_EDITION=1",
                "bin_sha256": "c" * 64,
                "cue_sha256": "same",
            },
        ],
        "groups": [
            {
                "label": "A",
                "title": "No cartridge, SOR1-M33",
                "checks": [
                    {
                        "number": 1,
                        "title": "Cold boot into SoR1 (USA).",
                        "how": "Shelf -> SoR1 -> title -> start 1P <test> & verify.",
                        "image": "SOR1-M33",
                        "cart": "none",
                    },
                    {
                        "number": 2,
                        "title": "Japanese edition.",
                        "how": "Verify Bare Knuckle title screen.",
                        "image": "SOR1-M33-JP",
                        "cart": "none",
                        "tall": True,
                        "extra_result": "Holds seen: ____",
                    },
                ],
            }
        ],
    }


def test_validate_spec_accepts_valid_and_rejects_broken() -> None:
    spec = _sample_spec()
    assert validate_spec(spec) == []

    bad = _sample_spec()
    bad["images"][0]["bin_sha256"] = "not-a-hash"
    bad["groups"][0]["checks"][0]["image"] = "UNKNOWN"
    errs = validate_spec(bad)
    assert any("bin_sha256" in e for e in errs)
    assert any("UNKNOWN" in e for e in errs)


def test_renderers_are_synchronized_and_escape_html() -> None:
    spec = _sample_spec()
    html_out = render_html(spec)
    readme_out = render_readme(spec)
    md_out = render_markdown(spec)

    assert "M3.3-hardware checklist: native SoR1 console sign-off" in html_out
    assert "&lt;test&gt; &amp; verify." in html_out
    assert "Holds seen: ____" in html_out
    assert "aaaaaaaa \u2026 aaaaaaaa" in html_out

    assert "SOR1-M33-JP" in readme_out
    assert "a" * 64 in readme_out
    assert "[1] Cold boot into SoR1 (USA). (SOR1-M33, none)" in readme_out

    assert "| `SOR1-M33` |" in md_out
    assert "| 2 | Japanese edition.: Verify Bare Knuckle title screen." in md_out
    assert "Only Colin marks M3.3-hardware Done" in md_out


def test_cli_render_and_check_detects_drift(tmp_path: Path) -> None:
    spec_path = tmp_path / "spec.json"
    spec_path.write_text(json.dumps(_sample_spec()), encoding="utf-8")
    out_html = tmp_path / "checklist.html"
    out_readme = tmp_path / "README.txt"
    out_md = tmp_path / "signoff.md"

    assert (
        main(
            [
                "render",
                str(spec_path),
                "--html",
                str(out_html),
                "--readme",
                str(out_readme),
                "--markdown",
                str(out_md),
            ]
        )
        == 0
    )
    # Refuses overwrite by default.
    assert main(["render", str(spec_path), "--html", str(out_html)]) == 2
    # Check passes when synchronized.
    assert (
        main(
            [
                "check",
                str(spec_path),
                "--html",
                str(out_html),
                "--readme",
                str(out_readme),
                "--markdown",
                str(out_md),
            ]
        )
        == 0
    )
    # Check detects drift when one form diverges.
    out_readme.write_text(
        out_readme.read_text(encoding="utf-8") + "drifted\n", encoding="utf-8"
    )
    assert main(["check", str(spec_path), "--readme", str(out_readme)]) == 1


def test_invalid_spec_raises_on_render() -> None:
    bad = _sample_spec()
    bad["images"] = []
    with pytest.raises(ValueError, match="images"):
        render_html(bad)
