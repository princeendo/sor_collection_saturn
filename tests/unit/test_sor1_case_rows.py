"""The table-jump check on a made-up ROM and C: a right case, and swapped ones."""

import json
from pathlib import Path

import pytest

from tools.decomp import sor1_case_rows

# $100: MOVEQ #0,D0; MOVE.B $30(A0),D0; ADD.W D0,D0; MOVE.W 6(PC,D0.W),D0;
#       JMP 2(PC,D0.W); the table at $110: $120, $130, $140
CODE = {
    0x100: "7000 1028 0030 D040 303B 0006 4EFB 0002 0010 0020 0030",
    0x120: "4EF9 0000 0200",  # JMP $200
    0x130: "117C 0011 0040 317C 1234 0042 4E75",
    0x140: "117C 0022 0044 317C 5678 0046 4E75",
    0x200: "4E75",
}
C = """
/* @routine $000200 */
void other(uint32_t object) {{ (void)object; }}

/* @routine $000100 */
void step(uint32_t object) {{
    switch (sor1_r8(object + 0x30u)) {{
    case {}: other(object); break;
    case {}:
        sor1_w8(object + 0x40u, 0x11u);
        sor1_w16(object + 0x42u, 0x1234u);
        break;
    case {}:
        sor1_w8(object + 0x44u, 0x22u);
        sor1_w16(object + 0x46u, 0x5678u);
        break;
    default: break;
    }}
}}
"""


READ = (
    "game.c\tstep\t-\t${:06X}\tindex switch at the jump $00010C: table $000110, "
    "slot 0 (index 0x0)\thas-case\tread by hand: fine{}"
)


def made_up(folder: Path, cases: tuple[int, ...], rows: list[str]) -> list[str]:
    """The arguments for a check of the three targets, with rows in the ledger."""
    rom = bytearray(0x400)
    for at, text in CODE.items():
        data = bytes.fromhex(text)
        rom[at : at + len(data)] = data
    (folder / "rom").write_bytes(rom)
    (folder / "game.c").write_text(C.format(*cases))
    routine = {"start": "100", "ranges": [["100", "110", "12122"]]}
    (folder / "manifest").write_text(json.dumps({"routines": [routine]}))
    (folder / "gate").write_text(
        "".join(
            f"FAIL table jump $00010C target ${t:06X}: no case in x.c "
            "and no has-case ledger row\n"
            for t in (0x120, 0x130, 0x140)
        )
    )
    (folder / "ledger").write_text("\n".join(["file\tfunction", *rows]) + "\n")
    args = [str(folder / n) for n in ("manifest", "rom", "gate")]
    return [*args, "--source", str(folder), "--ledger", str(folder / "ledger")]


@pytest.mark.parametrize(
    ("cases", "confirmed"),
    [((0, 1, 2), {"$000120", "$000130", "$000140"}), ((0, 2, 1), set())],
)
def test_rows(tmp_path: Path, cases: tuple[int, ...], confirmed: set[str]) -> None:
    args = made_up(tmp_path, cases, [])
    for _ in range(2):  # the second run finds its own rows and keeps them
        assert sor1_case_rows.main(args) == (0 if confirmed else 1)
        head, *rows = (tmp_path / "ledger").read_text().splitlines()
        assert head == "file\tfunction"
        assert {row.split("\t")[3] for row in rows} == confirmed
        if confirmed:
            (tmp_path / "gate").write_text("")


def test_read_by_hand(tmp_path: Path) -> None:
    """Swapped inline cases pass once read; a wrong call when the row names it too."""
    targets = (0x120, 0x130, 0x140)
    rows = [READ.format(t, "") for t in targets]
    assert sor1_case_rows.main(made_up(tmp_path, (0, 2, 1), rows)) == 0
    assert sor1_case_rows.main(made_up(tmp_path, (0, 2, 1), rows[:2])) == 1
    assert sor1_case_rows.main(made_up(tmp_path, (1, 0, 2), rows)) == 1
    rows = [READ.format(t, ", calls $000120") for t in targets]
    assert sor1_case_rows.main(made_up(tmp_path, (1, 0, 2), rows)) == 0
