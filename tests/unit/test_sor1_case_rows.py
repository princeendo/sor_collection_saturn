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


@pytest.mark.parametrize(
    ("cases", "confirmed"),
    [((0, 1, 2), {"$000120", "$000130", "$000140"}), ((0, 2, 1), set())],
)
def test_rows(tmp_path: Path, cases: tuple[int, ...], confirmed: set[str]) -> None:
    rom = bytearray(0x400)
    for at, text in CODE.items():
        data = bytes.fromhex(text)
        rom[at : at + len(data)] = data
    (tmp_path / "rom").write_bytes(rom)
    (tmp_path / "game.c").write_text(C.format(*cases))
    routine = {"start": "100", "ranges": [["100", "110", "12122"]]}
    (tmp_path / "manifest").write_text(json.dumps({"routines": [routine]}))
    (tmp_path / "gate").write_text(
        "".join(
            f"FAIL table jump $00010C target ${t:06X}: no case in x.c "
            "and no has-case ledger row\n"
            for t in (0x120, 0x130, 0x140)
        )
    )
    ledger = tmp_path / "ledger"
    ledger.write_text("file\tfunction\n")
    args = [str(tmp_path / n) for n in ("manifest", "rom", "gate")]
    args += ["--source", str(tmp_path), "--ledger", str(ledger)]
    for _ in range(2):  # the second run finds its own rows and keeps them
        sor1_case_rows.main(args)
        head, *rows = ledger.read_text().splitlines()
        assert head == "file\tfunction"
        assert {row.split("\t")[3] for row in rows} == confirmed
        (tmp_path / "gate").write_text("")
