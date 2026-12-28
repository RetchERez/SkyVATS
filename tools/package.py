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
menu = "MCM/Config/SkyVATS/"

files = {p.relative_to(root / "dist").as_posix(): p.read_bytes() for p in (root / "dist").rglob("*") if p.is_file()}
# Git may have put Windows line ends into the text files; the checks and the installer expect plain ones.
files = {n: d.replace(b"\r\n", b"\n") if n.endswith((".ini", ".json")) else d for n, d in files.items()}
files["SKSE/Plugins/SkyVATS.dll"] = (built / "SkyVATS.dll").read_bytes()
files["SKSE/Plugins/SkyVATS.LICENSE.txt"] = (root / "LICENSE").read_bytes()
files["SKSE/Plugins/SkyVATS.EXCEPTIONS.txt"] = (root / "EXCEPTIONS").read_bytes()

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
write(f"SkyVATS-{version}-test.zip", files | {menu + "config.json": keyed(json.loads(text)), "SKSE/Plugins/SkyVATS.pdb": (built / "SkyVATS.pdb").read_bytes()})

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
write(f"SkyVATS-{version}.zip", content)

# GPL-3.0: whoever gets the mod must be able to get its source too.
source = {}
for name in subprocess.run(["git", "ls-files"], cwd=root, capture_output=True, text=True, check=True).stdout.splitlines():
    if name.split("/")[0] in ("src", "tests", "tools", "dist", "installer", "lang") or name in ("LICENSE", "EXCEPTIONS", "README.md", "xmake.lua", ".gitmodules"):
        source[f"SkyVATS-{version}-source/{name}"] = (root / name).read_bytes()
private = [n for n, d in source.items() if re.search(rb"(?i)c:[\\/]+users[\\/]+\w|@[g]mail", d)]
assert not private, private
write(f"SkyVATS-{version}-source.zip", source)
