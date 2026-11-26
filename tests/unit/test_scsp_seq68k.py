"""The 68000 register sequencer's generated include stays in sync (EXP-0031)."""

from pathlib import Path

from tools.audio.scsp_seq68k import ORIGIN, assemble, c_include, image

REPO_ROOT = Path(__file__).resolve().parents[2]


def test_checked_in_include_matches_the_generator() -> None:
    include = REPO_ROOT / "src" / "audio" / "scsp_seq68k.inc"
    assert include.read_text() == c_include()


def test_image_has_vectors_then_the_program() -> None:
    data = image()
    words, labels = assemble()
    assert data[0:4] == (0x0E00).to_bytes(4, "big")
    assert int.from_bytes(data[4:8], "big") == labels["entry"] == ORIGIN
    assert int.from_bytes(data[8:12], "big") == labels["halt"]
    assert len(data) == ORIGIN + 2 * len(words)
    # Everything fits below the control block at 0x0F00.
    assert len(data) < 0x0E00
