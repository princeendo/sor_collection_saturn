"""Generate hardware sign-off forms (HTML, README, Markdown) from one JSON spec.

DOC-001: keep the printable Letter HTML checklist, plain-text kit README.txt,
and Markdown sign-off tables synchronized from a single validated source file.
Frozen historical archives (such as the December 11 M2.3 kit) are never edited
in place; use this tool for new kits and revisions.

    ./invenv.sh python -m tools.saturn.signoff_forms render SPEC.json \\
        [--html OUT.html] [--readme OUT.txt] [--markdown OUT.md]
    ./invenv.sh python -m tools.saturn.signoff_forms check SPEC.json \\
        [--html PATH] [--readme PATH] [--markdown PATH]
"""

from __future__ import annotations

import argparse
import html
import json
import re
import sys
from collections.abc import Mapping, Sequence
from pathlib import Path
from typing import Any

SHA256_RE = re.compile(r"^[0-9a-f]{64}$")

DEFAULT_SETUP_FIELDS: tuple[tuple[str, str | None], ...] = (
    ("Date", "Console model / region"),
    ("Video (NTSC) / display", "Satiator firmware"),
    ("Pads (port 1 / port 2)", "4 MiB cart (model)"),
    ("Saves in memory manager before", None),
)


def _short_sha(digest: str) -> str:
    return f"{digest[:8]} \u2026 {digest[-8:]}"


def validate_spec(spec: Mapping[str, Any]) -> list[str]:
    """Validate a sign-off form JSON spec and return any errors."""
    errors: list[str] = []
    for key in ("milestone", "title", "staged_date", "source_commit"):
        val = spec.get(key)
        if not isinstance(val, str) or not val.strip():
            errors.append(f"missing or empty string field: {key}")

    images = spec.get("images")
    folders: set[str] = set()
    if not isinstance(images, list) or not images:
        errors.append("images must be a non-empty list")
    else:
        for idx, img in enumerate(images):
            if not isinstance(img, Mapping):
                errors.append(f"images[{idx}] must be an object")
                continue
            folder = img.get("folder")
            if not isinstance(folder, str) or not folder.strip():
                errors.append(f"images[{idx}].folder must be a non-empty string")
            elif folder in folders:
                errors.append(f"duplicate image folder: {folder}")
            else:
                folders.add(folder)
            for req in ("starts_as", "bin_sha256"):
                val = img.get(req)
                if not isinstance(val, str) or not val.strip():
                    errors.append(f"images[{idx}].{req} must be a non-empty string")
            bin_sha = img.get("bin_sha256")
            if isinstance(bin_sha, str) and not SHA256_RE.fullmatch(bin_sha):
                errors.append(
                    f"images[{idx}].bin_sha256 must be 64 lowercase hex characters"
                )
            for opt_sha in ("cue_sha256", "game_bin_sha256", "launcher_bin_sha256"):
                val = img.get(opt_sha)
                if (
                    val is not None
                    and val != "same"
                    and (not isinstance(val, str) or not SHA256_RE.fullmatch(val))
                ):
                    errors.append(
                        f"images[{idx}].{opt_sha} must be 64 lowercase hex "
                        "characters or 'same'"
                    )

    groups = spec.get("groups")
    if not isinstance(groups, list) or not groups:
        errors.append("groups must be a non-empty list")
    else:
        for g_idx, grp in enumerate(groups):
            if not isinstance(grp, Mapping):
                errors.append(f"groups[{g_idx}] must be an object")
                continue
            if not isinstance(grp.get("title"), str) or not grp["title"].strip():
                errors.append(f"groups[{g_idx}].title must be a non-empty string")
            checks = grp.get("checks")
            if not isinstance(checks, list) or not checks:
                errors.append(f"groups[{g_idx}].checks must be a non-empty list")
                continue
            for c_idx, chk in enumerate(checks):
                if not isinstance(chk, Mapping):
                    errors.append(f"groups[{g_idx}].checks[{c_idx}] must be an object")
                    continue
                for req in ("number", "title", "how", "image", "cart"):
                    val = chk.get(req)
                    if (
                        req == "number"
                        and isinstance(val, int)
                        and not isinstance(val, bool)
                    ):
                        continue
                    if not isinstance(val, str) or not val.strip():
                        errors.append(
                            f"groups[{g_idx}].checks[{c_idx}].{req} must be non-empty"
                        )
                img_ref = chk.get("image")
                if isinstance(img_ref, str) and folders and img_ref not in folders:
                    errors.append(
                        f"groups[{g_idx}].checks[{c_idx}].image "
                        f"references unknown folder '{img_ref}'"
                    )
    return errors


def _require_valid(spec: Mapping[str, Any]) -> None:
    errors = validate_spec(spec)
    if errors:
        raise ValueError("; ".join(errors))


def render_html(spec: Mapping[str, Any]) -> str:
    """Render a printable two-page Letter HTML checklist from a validated spec."""
    _require_valid(spec)
    esc = html.escape
    milestone = esc(str(spec["milestone"]))
    title = esc(str(spec["title"]))
    staged = esc(str(spec["staged_date"]))
    commit = esc(str(spec["source_commit"]))

    sub_parts = [f"Staged {staged} from source <code>{commit}</code>."]
    if spec.get("kit_dir"):
        sub_parts.append(f"Images in <code>{esc(str(spec['kit_dir']))}</code>.")
    if spec.get("signoff_record"):
        sub_parts.append(
            f"Results go in <code>{esc(str(spec['signoff_record']))}</code>."
        )
    if spec.get("caveat"):
        sub_parts.append(esc(str(spec["caveat"])))

    image_rows = [
        "  <tr><th>Folder</th><th>Starts as</th>"
        "<th><code>sor-collection.bin</code> SHA-256 (first 8 \u2026 last 8)</th></tr>"
    ]
    for img in spec["images"]:
        image_rows.append(
            f'  <tr><td class="mono">{esc(img["folder"])}</td>'
            f"<td>{esc(img['starts_as'])}</td>"
            f'<td class="mono">{esc(_short_sha(img["bin_sha256"]))}</td></tr>'
        )

    setup_rows: list[str] = []
    for left, right in DEFAULT_SETUP_FIELDS:
        if right is None:
            setup_rows.append(
                f'  <tr><td class="l">{esc(left)}</td><td colspan="3"></td></tr>'
            )
        else:
            setup_rows.append(
                f'  <tr><td class="l">{esc(left)}</td><td></td>'
                f'<td class="l">{esc(right)}</td><td></td></tr>'
            )

    group_blocks: list[str] = []
    for grp in spec["groups"]:
        label = grp.get("label")
        heading = (
            f"{esc(str(label))}. {esc(grp['title'])}" if label else esc(grp["title"])
        )
        rows = [
            '  <tr><th class="num">#</th><th>Check, and how</th>'
            '<th class="img">Image, cart</th><th class="pf">Result</th>'
            '<th class="notes">Notes</th></tr>'
        ]
        for chk in grp["checks"]:
            cls = "check tall keep" if chk.get("tall") else "check keep"
            extra = ""
            if chk.get("extra_result"):
                extra = (
                    f'<br><span class="small">{esc(str(chk["extra_result"]))}</span>'
                )
            rows.append(
                f'  <tr class="{cls}"><td class="num">{esc(str(chk["number"]))}</td>'
                f"<td><b>{esc(chk['title'])}</b>"
                f'<div class="how">{esc(chk["how"])}</div></td>'
                f"<td>{esc(chk['image'])}, {esc(chk['cart'])}</td>"
                '<td><span class="box"></span>Pass<br>'
                f'<span class="box"></span>Fail{extra}</td><td></td></tr>'
            )
        group_blocks.append(
            f"<h2>{heading}</h2>\n<table>\n" + "\n".join(rows) + "\n</table>"
        )

    no_flag_note = esc(
        str(
            spec.get(
                "no_flag_note",
                "No image has a test flag (no end mark, scripted pad, held life, "
                "route or save seeding). Full hashes in SHA256SUMS.",
            )
        )
    )

    return "\n".join(
        [
            "<!DOCTYPE html>",
            '<html lang="en">',
            "<head>",
            '<meta charset="utf-8">',
            f"<title>{milestone} checklist: {title}</title>",
            "<style>",
            "  @page { size: Letter; margin: 0.5in 0.55in; }",
            "  * { box-sizing: border-box; }",
            '  body { font: 9.6pt/1.32 "Helvetica Neue", Helvetica, Arial, sans-serif;'
            " color: #111; margin: 0; }",
            "  h1 { font-size: 15pt; margin: 0 0 2pt; }",
            "  h2 { font-size: 11pt; margin: 10pt 0 4pt;"
            " border-bottom: 1.2pt solid #111; padding-bottom: 1pt; }",
            "  .sub { color: #444; margin: 0 0 6pt; }",
            "  table { width: 100%; border-collapse: collapse; }",
            "  th, td { border: 0.7pt solid #555; padding: 3pt 4pt;"
            " vertical-align: top; text-align: left; }",
            "  th { background: #e8e8e8; font-size: 8.6pt; }",
            '  code, .mono { font-family: Menlo, "Courier New", monospace;'
            " font-size: 8.2pt; }",
            "  .fields td { height: 20pt; }",
            "  .fields td.l { width: 22%; font-weight: 600; background: #f4f4f4; }",
            "  .num { width: 4%; text-align: center; font-weight: 700; }",
            "  .img { width: 15%; }",
            "  .pf { width: 13%; white-space: nowrap; }",
            "  .notes { width: 27%; }",
            "  .box { display: inline-block; width: 9pt; height: 9pt;"
            " border: 0.9pt solid #111; vertical-align: -1pt; margin-right: 2pt; }",
            "  tr.check td { height: 44pt; }",
            "  tr.check.tall td { height: 60pt; }",
            "  .how { color: #333; font-size: 8.6pt; }",
            "  .keep { break-inside: avoid; }",
            "  .sig td { height: 26pt; }",
            "  .small { font-size: 8.2pt; color: #333; }",
            "</style>",
            "</head>",
            "<body>",
            "",
            f"<h1>{milestone} checklist: {title}</h1>",
            f'<p class="sub">{" ".join(sub_parts)}</p>',
            "",
            "<h2>Images (copy each folder's .bin and .cue to the Satiator card)</h2>",
            "<table>",
            *image_rows,
            "</table>",
            f'<p class="small">{no_flag_note}</p>',
            "",
            "<h2>Setup</h2>",
            '<table class="fields">',
            *setup_rows,
            "</table>",
            "",
            *group_blocks,
            "",
            '<div class="keep">',
            "<h2>Anything else seen</h2>",
            '<table><tr><td style="height:70pt"></td></tr></table>',
            '<table class="sig" style="margin-top:6pt">',
            '  <tr><td style="width:50%"><b>Overall:</b> '
            '<span class="box"></span>All pass &nbsp; '
            '<span class="box"></span>Failures (see notes)</td>'
            "<td><b>Signed / date:</b></td></tr>",
            "</table>",
            "</div>",
            "",
            "</body>",
            "</html>",
            "",
        ]
    )


def render_readme(spec: Mapping[str, Any]) -> str:
    """Render a plain-text kit README.txt run sheet from a validated spec."""
    _require_valid(spec)
    lines = [
        f"{spec['milestone']}: {spec['title']}",
        f"Staged: {spec['staged_date']} | Source: {spec['source_commit']}",
    ]
    if spec.get("caveat"):
        lines.append(str(spec["caveat"]))
    lines.extend(["", "IMAGES", "------"])
    for img in spec["images"]:
        setting = img.get("build_setting", "none")
        lines.append(f"- {img['folder']}: {img['starts_as']} (setting: {setting})")
        lines.append(f"  sor-collection.bin SHA-256: {img['bin_sha256']}")

    for grp in spec["groups"]:
        label = grp.get("label")
        heading = f"{label}. {grp['title']}" if label else str(grp["title"])
        lines.extend(["", heading, "-" * len(heading)])
        for chk in grp["checks"]:
            lines.append(
                f"[{chk['number']}] {chk['title']} ({chk['image']}, {chk['cart']})"
            )
            lines.append(f"    {chk['how']}")
    lines.append("")
    return "\n".join(lines)


def render_markdown(spec: Mapping[str, Any]) -> str:
    """Render Markdown images, hashes, and checks tables from a validated spec."""
    _require_valid(spec)
    lines = [
        f"# {spec['milestone']}: {spec['title']} "
        f"\u2014 Ready for sign-off ({spec['staged_date']})",
        "",
        f"Source: `{spec['source_commit']}`.",
        "",
        "## Images",
        "",
        "| Folder | What differs | Build setting |",
        "| --- | --- | --- |",
    ]
    for img in spec["images"]:
        setting = img.get("build_setting", "none")
        lines.append(f"| `{img['folder']}` | {img['starts_as']} | `{setting}` |")

    lines.extend(
        [
            "",
            "| Folder | `sor-collection.bin` | `sor-collection.cue` |",
            "| --- | --- | --- |",
        ]
    )
    for img in spec["images"]:
        cue = img.get("cue_sha256", "same")
        cue_cell = f"`{cue}`" if cue != "same" else "same"
        lines.append(f"| `{img['folder']}` | `{img['bin_sha256']}` | {cue_cell} |")

    lines.extend(
        [
            "",
            "## Checks (Colin)",
            "",
            "Console model and region: \u2026 \u00b7 video: \u2026 \u00b7 "
            "Satiator firmware: \u2026 \u00b7 pads: \u2026 \u00b7 "
            "saves present before: \u2026",
            "",
            "| # | Check | Image, cart | Result | Notes |",
            "| --- | --- | --- | --- | --- |",
        ]
    )
    for grp in spec["groups"]:
        for chk in grp["checks"]:
            lines.append(
                f"| {chk['number']} | {chk['title']}: {chk['how']} "
                f"| `{chk['image']}`, {chk['cart']} | | |"
            )
    lines.extend(
        [
            "",
            f"Only Colin marks {spec['milestone']} Done, after these pass.",
            "",
        ]
    )
    return "\n".join(lines)


def _load_spec(path: Path) -> dict[str, Any]:
    data = json.loads(path.read_text(encoding="utf-8"))
    if not isinstance(data, dict):
        raise ValueError("spec root must be a JSON object")
    _require_valid(data)
    return data


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="cmd", required=True)
    for name in ("render", "check"):
        p = sub.add_parser(name)
        p.add_argument("spec", type=Path)
        p.add_argument("--html", type=Path)
        p.add_argument("--readme", type=Path)
        p.add_argument("--markdown", type=Path)
        if name == "render":
            p.add_argument("--overwrite", action="store_true")
    args = parser.parse_args(argv)
    try:
        spec = _load_spec(args.spec)
        outputs: list[tuple[Path | None, str, str]] = [
            (args.html, render_html(spec), "html"),
            (args.readme, render_readme(spec), "readme"),
            (args.markdown, render_markdown(spec), "markdown"),
        ]
        selected = [(p, body, label) for p, body, label in outputs if p is not None]
        if args.cmd == "render":
            if not selected:
                raise ValueError("render requires at least one output path")
            for path, body, _ in selected:
                assert path is not None
                if path.exists() and not args.overwrite:
                    raise FileExistsError(
                        f"{path} already exists (pass --overwrite to replace)"
                    )
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_text(body, encoding="utf-8", newline="\n")
            return 0
        mismatches = []
        for path, body, label in selected:
            assert path is not None
            actual = path.read_text(encoding="utf-8").replace("\r\n", "\n")
            if actual != body:
                mismatches.append(f"{label} drift: {path}")
        if mismatches:
            for msg in mismatches:
                print(msg, file=sys.stderr)
            return 1
        return 0
    except (OSError, ValueError) as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
