# SkyVATS: aim at limbs in slow motion in Skyrim
# Copyright (C) 2026 RetchERezzed
#
# This program is free software: you can redistribute it and/or modify it under the terms of the
# GNU General Public License, version 3, as published by the Free Software Foundation, with the
# additional permissions in the file EXCEPTIONS. It comes WITHOUT ANY WARRANTY. The full license
# is in the file LICENSE and at <https://www.gnu.org/licenses/gpl-3.0.html>.
# SPDX-License-Identifier: GPL-3.0-only

"""The languages of the mod: python tools/words.py [LANGUAGE ...] checks lang/<language>.json; package.py packs them.

The English text in the code and in dist/MCM/Config/SkyVATS/config.json is the source. lang/<language>.json has
{English text: translation}. The game and the settings menu both read Interface/Translations/SkyVATS_<LANGUAGE>.txt."""
import json, pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
LANGUAGES = ("FRENCH", "GERMAN", "ITALIAN", "SPANISH", "POLISH", "RUSSIAN", "JAPANESE", "CHINESE")
CONFIG = "MCM/Config/SkyVATS/config.json"
SKIP = {"SkyVATS", "Testing", "Test Key", "Turns the cut test key on.", "Automatic Test"}  # only in the owner's test version
VALUE = re.compile(r"\{[^}]*\}")
# Boxes with little room: about how many letters fit (Chinese and Japanese signs count double).
SHORT = {"Sever": 16, "Crippled": 16, "Strikes": 12, "Critical: Next Strike": 30, "Critical: {} Ready": 30, "Critical: Ready": 30, "Critical": 14, "Miss": 14}


def key(text):
    out = re.sub(r"[A-Za-z0-9]+", lambda m: m[0][0].upper() + m[0][1:], VALUE.sub(" \x01 ", text).replace("'", ""))
    return "$SkyVATS_" + re.sub(r"[^A-Za-z0-9\x01]", "", out).replace("\x01", "N")[:60]


assert [key(x) for x in ("Too Far Away", "{} Crippled", "Skyrim's own", "{:.2g}x Damage")] == [
    "$SkyVATS_TooFarAway", "$SkyVATS_NCrippled", "$SkyVATS_SkyrimsOwn", "$SkyVATS_NXDamage"]


def strings(line): return re.findall(r'"((?:[^"\\]|\\.)*)"', line)


def screen_texts():
    """Everything the code shows, in the order it stands there."""
    out = []
    for path in sorted((ROOT / "src").glob("*.cpp")) + sorted((ROOT / "src").glob("*.h")):
        if path.name == "Words.h":
            continue
        code = path.read_text(encoding="utf-8")
        for m in re.finditer(r"(?<![\w:])(?:T|Refund)\(", code):
            depth, at, quoted = 1, m.end(), False
            while depth:  # up to the bracket that closes it
                c = code[at]
                if quoted and c == "\\":
                    at += 1
                elif c == '"':
                    quoted = not quoted
                elif not quoted:
                    depth += (c == "(") - (c == ")")
                at += 1
            out += strings(code[m.end():at - 1])
        for name, start, end in (("Bodies.h", "PerLimb<std::string_view>, 7> names", "} };"), ("Core.h", "16> pad{", "};"), ("Core.h", "case 256:", "default:")):
            if path.name == name:
                out += strings(code[code.index(start):code.index(end, code.index(start))])
    return list(dict.fromkeys(out))


def menu_texts(config):
    out = []

    def walk(node, name=""):
        if isinstance(node, dict):
            for k, v in node.items():
                walk(v, k)
        elif isinstance(node, list):
            for v in node:
                walk(v, name)
        elif name in ("pageDisplayName", "text", "help", "options") and node not in SKIP and "testcwriverwood" not in node:
            out.append(node)
    walk(config)
    return list(dict.fromkeys(out))


def with_keys(config):
    """The settings menu with a key in place of every text."""
    texts = set(menu_texts(config))

    def walk(node, name=""):
        if isinstance(node, dict):
            return {k: walk(v, k) for k, v in node.items()}
        if isinstance(node, list):
            return [walk(v, name) for v in node]
        return key(node) if name in ("pageDisplayName", "text", "help", "options") and node in texts else node
    return walk(config)


def english():
    return list(dict.fromkeys(screen_texts() + menu_texts(json.loads((ROOT / "dist" / CONFIG).read_text(encoding="utf-8-sig")))))


def letters(text): return sum(2 if ord(c) >= 0x2E80 else 1 for c in text)


def problems(language):
    path = ROOT / "lang" / f"{language.lower()}.json"
    words, texts, out = json.loads(path.read_text(encoding="utf-8")), english(), []
    out += [f"missing: {t}" for t in texts if not words.get(t)]
    out += [f"not a text of the mod: {t}" for t in words if t not in texts]
    for t, w in words.items():
        ours, theirs = VALUE.findall(t), VALUE.findall(w)
        if ours != theirs and not (set(ours) == {"{}"} and sorted(theirs) == [f"{{{i}}}" for i in range(len(ours))]):
            out.append(f"the {{}} parts differ; for another order write {{0}}, {{1}}: {t} -> {w}")
        if w != w.strip() or re.search(r"[\t\r\n<>\[\]—]", w) or "$" in w:
            out.append(f"a sign that is not allowed: {t} -> {w}")
        if letters(w) > SHORT.get(t, 999):
            out.append(f"too long, {letters(w)} of {SHORT[t]}: {t} -> {w}")
        if len(key(t)) + len(w) > 480:
            out.append(f"too long for the game's reader: {t}")
    return out


def files():
    texts = english()
    assert len({key(t).lower() for t in texts}) == len({t.lower() for t in texts}), "two texts share a key"
    out = {}
    for language in ("ENGLISH",) + LANGUAGES:
        if language != "ENGLISH":
            assert not problems(language), (language, problems(language))
        words = {t: t for t in texts} if language == "ENGLISH" else json.loads((ROOT / "lang" / f"{language.lower()}.json").read_text(encoding="utf-8"))
        lines = "".join(f"{key(t)}\t{words[t]}\r\n" for t in texts)
        out[f"Interface/Translations/SkyVATS_{language}.txt"] = b"\xff\xfe" + lines.encode("utf-16-le")
    return out


if __name__ == "__main__":
    sys.stdout.reconfigure(encoding="utf-8")
    if sys.argv[1:] == ["list"]:
        print(json.dumps({t: "" for t in english()}, ensure_ascii=False, indent=1))
    else:
        for language in sys.argv[1:] or LANGUAGES:
            found = problems(language)
            print(language, f"{len(found)} problems" if found else "all right")
            print(*found, sep="\n")
