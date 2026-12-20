#!/usr/bin/env python3
"""Dependency-free validation for the FChicken static website."""
from html.parser import HTMLParser
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
JS = (ROOT / "assets/site.js").read_text(encoding="utf-8")
PAGES = sorted(ROOT.glob("*.html"))
errors = []

class PageParser(HTMLParser):
    def __init__(self, path):
        super().__init__(convert_charrefs=True)
        self.path = path
        self.ids = set()
        self.keys = set()
        self.links = []
        self.styles = []
        self.scripts = []
        self.doctype = False
    def handle_starttag(self, tag, attrs):
        attrs = dict(attrs)
        if "id" in attrs:
            if attrs["id"] in self.ids:
                errors.append(f"{self.path}: duplicate id={attrs['id']}")
            self.ids.add(attrs["id"])
        if "data-i18n" in attrs:
            self.keys.add(attrs["data-i18n"])
        if tag == "a" and attrs.get("href"):
            self.links.append(attrs["href"])
        if tag == "link" and attrs.get("rel") == "stylesheet":
            self.styles.append(attrs.get("href", ""))
        if tag == "script" and attrs.get("src"):
            self.scripts.append(attrs["src"])
    def handle_decl(self, decl):
        if decl.lower() == "doctype html":
            self.doctype = True

for page in PAGES:
    parser = PageParser(page)
    parser.feed(page.read_text(encoding="utf-8"))
    if not parser.doctype:
        errors.append(f"{page.name}: missing HTML5 doctype")
    if not parser.styles:
        errors.append(f"{page.name}: missing stylesheet")
    if not parser.scripts:
        errors.append(f"{page.name}: missing site JavaScript")
    for key in parser.keys:
        if not re.search(rf"\b{re.escape(key)}\s*:", JS):
            errors.append(f"{page.name}: translation key '{key}' is missing from site.js")
    for href in parser.links:
        if href.startswith(("https://", "http://", "mailto:", "tel:", "#")):
            continue
        target = href.split("#", 1)[0].split("?", 1)[0]
        if target and not (page.parent / target).exists():
            errors.append(f"{page.name}: broken local link '{href}'")
    for ref in parser.styles + parser.scripts:
        if not (page.parent / ref).exists():
            errors.append(f"{page.name}: missing asset '{ref}'")

if not PAGES:
    errors.append("No HTML pages found")
if errors:
    print("\n".join(f"ERROR: {item}" for item in errors))
    sys.exit(1)
print(f"Validated {len(PAGES)} HTML pages, local links, assets and translation keys.")
