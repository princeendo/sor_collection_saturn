"""Synthetic checks for the static GitHub Pages showcase under ``site/``.

Requires no ROMs, BIOS files, emulator, or local cover scans.
"""

from __future__ import annotations

import re
from html.parser import HTMLParser
from pathlib import Path

from tools.site import build_media

REPO_ROOT = Path(__file__).resolve().parents[2]
SITE_DIR = REPO_ROOT / "site"
INDEX_HTML = SITE_DIR / "index.html"
APP_JS = SITE_DIR / "app.js"
STYLES_CSS = SITE_DIR / "styles.css"


class _AssetParser(HTMLParser):
    def __init__(self) -> None:
        super().__init__()
        self.refs: list[str] = []
        self.imgs_missing_alt: list[str] = []

    def handle_starttag(self, tag: str, attrs: list[tuple[str, str | None]]) -> None:
        attr = dict(attrs)
        if tag == "img":
            src = attr.get("src") or ""
            alt = attr.get("alt")
            if src:
                self.refs.append(src)
            if attr.get("id") != "lightbox-img" and alt is None:
                self.imgs_missing_alt.append(src or "<empty>")
        if tag == "source" and attr.get("src"):
            self.refs.append(attr["src"] or "")
        if tag == "video" and attr.get("poster"):
            self.refs.append(attr["poster"] or "")
        if tag == "link" and attr.get("rel") == "stylesheet" and attr.get("href"):
            self.refs.append(attr["href"] or "")
        if tag == "script" and attr.get("src"):
            self.refs.append(attr["src"] or "")
        if attr.get("data-lightbox-src"):
            self.refs.append(attr["data-lightbox-src"] or "")


def _is_local_ref(ref: str) -> bool:
    return not ref.startswith(("http://", "https://", "data:", "#", "mailto:"))


def test_site_media_integrity() -> None:
    """Covers, art tiles/logos/icons, sprites, 320x240 shots, and clips are valid."""
    assert build_media.check_media() == []


def test_html_css_and_js_local_refs_exist() -> None:
    parser = _AssetParser()
    html_text = INDEX_HTML.read_text(encoding="utf-8")
    parser.feed(html_text)

    assert not parser.imgs_missing_alt, f"Missing alt attr: {parser.imgs_missing_alt}"

    checked = 0
    for ref in parser.refs:
        if not _is_local_ref(ref):
            continue
        clean = ref.split("?", 1)[0].split("#", 1)[0]
        target = SITE_DIR / clean
        assert target.is_file(), f"Missing HTML asset: {clean}"
        assert target.stat().st_size > 0, f"Empty HTML asset: {clean}"
        checked += 1
    assert checked >= 25, f"Unexpectedly few local HTML references: {checked}"

    js_text = APP_JS.read_text(encoding="utf-8")
    js_refs = sorted(set(re.findall(r"media/[A-Za-z0-9_./-]+", js_text)))
    assert js_refs, "Expected media/ references in site/app.js"
    for ref in js_refs:
        target = SITE_DIR / ref
        assert target.is_file(), f"Missing JS asset: {ref}"
        assert target.stat().st_size > 0, f"Empty JS asset: {ref}"

    css_text = STYLES_CSS.read_text(encoding="utf-8")
    css_refs = sorted(set(re.findall(r"media/[A-Za-z0-9_./-]+", css_text)))
    assert css_refs, "Expected media/ references in site/styles.css"
    for ref in css_refs:
        target = SITE_DIR / ref
        assert target.is_file(), f"Missing CSS asset: {ref}"
        assert target.stat().st_size > 0, f"Empty CSS asset: {ref}"


def test_site_covers_are_valid_web_pngs() -> None:
    """Ensure every cover in site/media/covers/ is a valid, web-sized PNG."""
    for name in build_media.COVER_FILES:
        shipped = build_media.COVERS_DIR / name
        assert shipped.is_file(), f"Missing cover: {name}"
        size = shipped.stat().st_size
        assert 0 < size <= build_media.MAX_COVER_BYTES, (
            f"Cover {name} size out of bounds: {size} B"
        )
        width, height = build_media.read_png_info(shipped)
        assert width > 0 and height > 0, f"Invalid dimensions for {name}"


def test_build_guide_linked_and_no_plumbing_jargon() -> None:
    """Link out to docs/building.md and keep player-facing copy free of internals."""
    html_text = INDEX_HTML.read_text(encoding="utf-8")
    assert "docs/building.md" in html_text
    assert "sh saturn/disc/build_collection.sh" not in html_text

    for path in (INDEX_HTML, APP_JS):
        text = path.read_text(encoding="utf-8")
        for token in (
            "VDP2",
            "68000",
            "157,696",
            "943,097",
            "SOR_COLL_01",
            "$A0",
            "$20",
            "$E0",
        ):
            assert token not in text, f"{path.name} contains internal term {token!r}"


def test_no_em_or_en_dashes_in_site_copy() -> None:
    """Keep prose free of em-dashes and en-dashes per humanizer rules."""
    for path in (INDEX_HTML, APP_JS):
        text = path.read_text(encoding="utf-8")
        for token in ("\u2014", "\u2013", "&mdash;", "&ndash;"):
            assert token not in text, f"{path.name} contains disallowed dash {token!r}"
