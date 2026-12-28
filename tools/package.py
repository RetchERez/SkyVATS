# SkyVATS: aim at limbs in slow motion in Skyrim
# Copyright (C) 2026 RetchERezzed
#
# This program is free software: you can redistribute it and/or modify it under the terms of the
# GNU General Public License, version 3, as published by the Free Software Foundation, with the
# additional permissions in the file EXCEPTIONS. It comes WITHOUT ANY WARRANTY. The full license
# is in the file LICENSE and at <https://www.gnu.org/licenses/gpl-3.0.html>.
# SPDX-License-Identifier: GPL-3.0-only

"""Makes the zips in build/release: python tools/package.py
The release zip has the test tool off and no debug file; the test zip is what the owner plays."""
import json, pathlib, re, subprocess, zipfile

import fomod
import words

root = pathlib.Path(__file__).resolve().parent.parent
built = root / "build/windows/x64/releasedbg"
out = root / "build/release"
out.mkdir(parents=True, exist_ok=True)
version = re.search(r'set_version\("([\d.]+)"\)', (root / "xmake.lua").read_text(encoding="utf-8"))[1]
version = re.sub(r"^(\d+\.\d+)\.0$", r"\1", version)  # players see v1.1, not 1.1.0
menu = "MCM/Config/SkyVATS/"
SOURCE = "https://github.com/RetchERez/skyrim-vats"

files = {p.relative_to(root / "dist").as_posix(): p.read_bytes() for p in (root / "dist").rglob("*") if p.is_file()}
# Git may have put Windows line ends into the text files; the checks and the installer expect plain ones.
files = {n: d.replace(b"\r\n", b"\n") if n.endswith((".ini", ".json")) else d for n, d in files.items()}
files["SKSE/Plugins/SkyVATS.dll"] = (built / "SkyVATS.dll").read_bytes()
files["SKSE/Plugins/SkyVATS.LICENSE.txt"] = (root / "LICENSE").read_bytes()
files["SKSE/Plugins/SkyVATS.EXCEPTIONS.txt"] = (root / "EXCEPTIONS").read_bytes()
files["SKSE/Plugins/SkyVATS.THIRD_PARTY.txt"] = (root / "THIRD_PARTY.txt").read_bytes()

# The settings file, the menu and the code must agree.
ini = files[menu + "settings.ini"].decode("utf-8")
values = dict(re.findall(r"^(\w+)\s*=\s*(\S+)", ini, re.M))
text = files[menu + "config.json"].decode("utf-8-sig")
files |= words.files()


def keyed(config): return (json.dumps(words.with_keys(config), ensure_ascii=False, indent=2) + "\n").encode("utf-8")


assert set(re.findall(r'"id": "(\w+):', text)) == set(values), "menu and settings differ"
core = (root / "src/Core.h").read_text(encoding="utf-8")
for name, member in re.findall(r'\{ "(i(?:Key|Pad)\w+)", &Settings::(\w+)', core):
    assert int(values[name]) == int(re.search(member + r"\{ (-?\d+)", core)[1]), name

for word in (b"C:\\Users", "C:\\Users".encode("utf-16le")):
    bad = [n for n, d in files.items() if word in d]
    assert not bad, f"a folder of this PC is named in {bad}"


def write(name, content):
    with zipfile.ZipFile(out / name, "w", zipfile.ZIP_DEFLATED) as z:
        for path in sorted(content):
            z.writestr(path, content[path])
    print(name, len(content), "files")


assert ini.count("bTestTools = 1") == 1
write(f"SkyVATS-v{version}-test.zip", files | {menu + "config.json": keyed(json.loads(text)), "SKSE/Plugins/SkyVATS.pdb": (built / "SkyVATS.pdb").read_bytes()})

# Players get no test tool at all: neither in the menu nor in the settings. Without the line it is off.
tools = ("bTestTools", "iKeySelfTest")
assert re.search(r"testTools\{ false \}", core), "the test tool must be off by itself"
menus = json.loads(text)
for page in menus["pages"]:
    page["content"] = [e for e in page["content"] if e.get("id", "").split(":")[0] not in tools and e.get("text") != "Testing"]
player = re.sub(r"^(bTestTools|iKeySelfTest) = .*\n", "", ini, flags=re.M).replace("[Test]\n", "").rstrip() + "\n"
clean = json.dumps(menus, ensure_ascii=False, indent=2) + "\n"
assert not any(word in clean + player for word in (*tools, "[Test]", "Testing"))
assert set(re.findall(r'"id": "(\w+):', clean)) == set(re.findall(r"^(\w+)\s*=", player, re.M)), "menu and settings differ"
game = files | {menu + "settings.ini": player.encode("utf-8"), menu + "config.json": keyed(menus)}
content = fomod.build(game, version, root / "installer/images")
fomod.check(content, game)
# In plain sight at the top of the zip; the installer does not copy these.
content |= {f"{name}.txt": (root / name).read_bytes() for name in ("LICENSE", "EXCEPTIONS")}
content["THIRD_PARTY.txt"] = (root / "THIRD_PARTY.txt").read_bytes()
for name in ("CHANGELOG", "ORIGIN"):
    content[f"{name}.txt"] = (root / f"{name}.md").read_bytes().replace(b"\r\n", b"\n").replace(b"\n", b"\r\n")
content["README.txt"] = (f"""SkyVATS v{version}
Tactical combat mod for Skyrim: AE

Copyright (C) 2026 RetchERezzed

This program is free software: you can redistribute it and/or modify it under the terms of the
GNU General Public License, version 3, as published by the Free Software Foundation, with the
additional permissions in EXCEPTIONS.txt.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without
even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
General Public License for more details. The full license is in LICENSE.txt and at
https://www.gnu.org/licenses/gpl-3.0.html

Source code: {SOURCE}

SkyVATS was made from scratch by RetchERezzed with Claude, an AI from Anthropic, on December 26 and 27, 2026.
It contains no code, models, animations or sounds from Fallout 4 or Skyrim.
Where every part comes from is in ORIGIN.txt, what changed is in CHANGELOG.txt.

SkyVATS uses CommonLibSSE-NG by alandtse and contributors (GPL-3.0-or-later with exceptions):
https://github.com/alandtse/CommonLibSSE-NG
Notices of all libraries in the plugin are in THIRD_PARTY.txt.

Install this zip with a mod manager such as Mod Organizer 2 or Vortex.
SkyVATS is a fan project and is not connected to Bethesda Softworks.
""").replace("\n", "\r\n").encode("utf-8")
write(f"SkyVATS-v{version}.zip", content)

# GPL-3.0: whoever gets the mod must be able to get its source too.
source = {}
for name in subprocess.run(["git", "ls-files"], cwd=root, capture_output=True, text=True, check=True).stdout.splitlines():
    if name.split("/")[0] in ("src", "tests", "tools", "dist", "installer", "lang") or name in ("LICENSE", "EXCEPTIONS", "THIRD_PARTY.txt", "CHANGELOG.md", "ORIGIN.md", "README.md", "xmake.lua", ".gitmodules"):
        source[f"SkyVATS-v{version}-source/{name}"] = (root / name).read_bytes()
private = [n for n, d in source.items() if re.search(rb"(?i)c:[\\/]+users[\\/]+\w|@[g]mail", d)]
assert not private, private
write(f"SkyVATS-v{version}-source.zip", source)
