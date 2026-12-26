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
            if attr.get("id") != "lightbox-img" and not (alt and alt.strip()):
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
    """Covers match assets/launcher/, shots are 320x240 PNGs, clips fit bounds."""
    assert build_media.check_media() == []


def test_html_and_js_local_refs_exist() -> None:
    parser = _AssetParser()
    html_text = INDEX_HTML.read_text(encoding="utf-8")
    parser.feed(html_text)

    assert not parser.imgs_missing_alt, f"Missing alt text: {parser.imgs_missing_alt}"

    checked = 0
    for ref in parser.refs:
        if not _is_local_ref(ref):
            continue
        clean = ref.split("?", 1)[0].split("#", 1)[0]
        target = SITE_DIR / clean
        assert target.is_file(), f"Missing HTML asset: {clean}"
        assert target.stat().st_size > 0, f"Empty HTML asset: {clean}"
        checked += 1
    assert checked >= 15, f"Unexpectedly few local HTML references: {checked}"

    js_text = APP_JS.read_text(encoding="utf-8")
    js_refs = sorted(set(re.findall(r"media/[A-Za-z0-9_./-]+", js_text)))
    assert js_refs, "Expected media/ references in site/app.js"
    for ref in js_refs:
        target = SITE_DIR / ref
        assert target.is_file(), f"Missing JS asset: {ref}"
        assert target.stat().st_size > 0, f"Empty JS asset: {ref}"


def test_no_local_art_scans_in_site_covers() -> None:
    """Ensure every cover in site/media/covers/ is byte-identical to clean-room art."""
    for name in build_media.COVER_FILES:
        clean_src = build_media.ASSETS_COVERS / name
        shipped = build_media.COVERS_DIR / name
        assert shipped.is_file()
        assert shipped.read_bytes() == clean_src.read_bytes()
