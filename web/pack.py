#!/usr/bin/env python3
"""Puts the icon, font and manifest into src/files.h, so the board can serve them. Run after changing one."""
from pathlib import Path
web = Path(__file__).parent
out = ["// Made by web/pack.py from the files in web/. Change those, not this.", "#pragma once", "#include <stdint.h>"]
for name, file in (("ICON", "icon.png"), ("FONT", "font.woff2"), ("MANIFEST", "manifest.json")):
    data = (web / file).read_bytes()
    rows = [",".join(map(str, data[i:i + 40])) for i in range(0, len(data), 40)]
    out.append(f"static const uint8_t {name}[] = {{\n" + ",\n".join(rows) + "};")
(web.parent / "src" / "files.h").write_text("\n".join(out) + "\n")
