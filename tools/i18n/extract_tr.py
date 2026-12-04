#!/usr/bin/env python3
"""Extracts the translatable UI strings of Silex (tr("..."), QObject::tr("..."), QT_TR_NOOP("..."))
from src/app and src/ipc, exactly as tr() receives them: adjacent literals concatenated, C++ escapes
decoded (\\n, \\", \\\\, \\uXXXX, \\xNN UTF-8 bytes).

Usage:
    python tools/i18n/extract_tr.py              # writes tools/i18n/strings.json (sorted unique list)
    python tools/i18n/extract_tr.py --check      # lists the strings missing from resources/i18n/fr.json

The French dictionary resources/i18n/fr.json maps each source string to its translation; the
application loads it at start-up (see src/app/Translator.cpp). Placeholders %1 %2 %n and HTML tags
must be kept as they are.
"""
import io
import json
import os
import re
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
SRC_DIRS = [os.path.join(ROOT, "src", "app"), os.path.join(ROOT, "src", "ipc")]
OUT = os.path.join(ROOT, "tools", "i18n", "strings.json")
DICT = os.path.join(ROOT, "resources", "i18n", "fr.json")

CALL = re.compile(r'(?<![A-Za-z0-9_])(?:QObject::)?(?:tr|QT_TR_NOOP)\s*\(\s*(?=")')
LITERAL = re.compile(r'"((?:[^"\\\n]|\\.)*)"')


def decode(lit: str) -> str:
    """C++ narrow string literal body -> text (the source file is UTF-8)."""
    out = bytearray()
    i = 0
    raw = lit.encode("utf-8")
    while i < len(raw):
        c = raw[i]
        if c != 0x5C:  # backslash
            out.append(c)
            i += 1
            continue
        n = chr(raw[i + 1])
        if n in 'nrt"\\\'?0ab':
            out += {"n": b"\n", "r": b"\r", "t": b"\t", '"': b'"', "\\": b"\\", "'": b"'", "?": b"?",
                    "0": b"\0", "a": b"\a", "b": b"\b"}[n]
            i += 2
        elif n == "x":
            j = i + 2
            while j < len(raw) and chr(raw[j]) in "0123456789abcdefABCDEF":
                j += 1
            out.append(int(raw[i + 2:j], 16) & 0xFF)
            i = j
        elif n in "uU":
            width = 4 if n == "u" else 8
            out += chr(int(raw[i + 2:i + 2 + width], 16)).encode("utf-8")
            i += 2 + width
        else:
            out.append(c)
            i += 1
    return out.decode("utf-8", errors="replace")


def strings_in(text: str):
    for m in CALL.finditer(text):
        pos = m.end()
        parts = []
        while True:
            lm = LITERAL.match(text, pos)
            if not lm:
                break
            parts.append(decode(lm.group(1)))
            pos = lm.end()
            ws = re.match(r'\s*', text[pos:])
            pos += ws.end()
            if not text.startswith('"', pos):
                break
        if parts:
            yield "".join(parts)


def collect():
    found = set()
    for d in SRC_DIRS:
        for name in sorted(os.listdir(d)):
            if name.endswith((".cpp", ".h")):
                with io.open(os.path.join(d, name), encoding="utf-8") as f:
                    found.update(strings_in(f.read()))
    return sorted(found)


def main():
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8")  # the Windows console code page cannot print arrows
    strings = collect()
    if "--check" in sys.argv:
        have = {}
        if os.path.exists(DICT):
            with io.open(DICT, encoding="utf-8") as f:
                have = json.load(f)
        missing = [s for s in strings if s not in have]
        for s in missing:
            print(json.dumps(s, ensure_ascii=False))
        print(f"{len(strings)} strings, {len(missing)} missing in fr.json", file=sys.stderr)
        sys.exit(1 if missing else 0)
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with io.open(OUT, "w", encoding="utf-8", newline="\n") as f:
        json.dump(strings, f, ensure_ascii=False, indent=1)
    print(f"{len(strings)} strings -> {OUT}")


if __name__ == "__main__":
    main()
