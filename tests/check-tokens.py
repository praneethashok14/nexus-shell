#!/usr/bin/env python3
"""Fail if NEXUS Shell's design tokens drift from NEXUS Hub's app.css.

Usage: tests/check-tokens.py /path/to/nexus-hub/src/app.css
NEXUS Hub's stylesheet is the source of truth for the NEXUS look; the shell's
Theme (src/core/theme.h) must use the same colours and spacing.
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
theme = (ROOT / "src/core/theme.h").read_text()
css = Path(sys.argv[1]).read_text()


def block(selector):
    m = re.search(re.escape(selector) + r"\s*\{(.*?)\}", css, re.S)
    return dict(re.findall(r"--([\w-]+):\s*([^;]+);", m.group(1))) if m else {}


light, dark, compact = block(":root"), block(":root.dark"), block(":root.compact")
errors = []


def hexes(name):
    """(dark, light) hex values used for a token in theme.h."""
    m = re.search(r"QColor %s\(\) const \{ return m_dark \? QColor\(0x(\w+)\) : QColor\(0x(\w+)\)" % name, theme)
    return m.groups() if m else None


for css_name, cpp in [("bg", "bg"), ("surface", "surface"), ("surface-2", "surface2"), ("border", "border"), ("text", "text"), ("muted", "muted")]:
    got = hexes(cpp)
    want = (dark[css_name].lstrip("#").lower(), light[css_name].lstrip("#").lower())
    if not got or tuple(g.lower() for g in got) != want:
        errors.append(f"{css_name}: css dark/light {want}, theme.h {got}")

for css_name, cpp in [("danger", "danger"), ("ok", "ok"), ("warn", "warn")]:
    m = re.search(r"QColor %s\(\) const \{ return QColor\(0x(\w+)\)" % cpp, theme)
    if not m or m.group(1).lower() != light[css_name].lstrip("#").lower():
        errors.append(f"{css_name}: css {light[css_name]}, theme.h {m and m.group(1)}")

if f"QColor m_accent{{0x{light['accent'].lstrip('#')}}}" not in theme:
    errors.append(f"accent default should be {light['accent']}")
if f"int radius() const {{ return {light['radius'].rstrip('px')}; }}" not in theme:
    errors.append(f"radius should be {light['radius']}")
for k in ("pad", "gap", "row"):
    want = f"return m_compact ? {compact[k].rstrip('px')} : {light[k].rstrip('px')};"
    if not re.search(r"int %s\(\) const \{ %s" % (k, re.escape(want)), theme):
        errors.append(f"{k} should be {compact[k]} compact / {light[k]}")

if errors:
    print("Design tokens differ from NEXUS Hub:\n  " + "\n  ".join(errors))
    sys.exit(1)
print("Design tokens match NEXUS Hub's app.css")
