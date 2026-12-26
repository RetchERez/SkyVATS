"""Makes the two zips in build/release: python tools/package.py
The release zip has the test tool off and no debug file; the test zip is what the owner plays."""
import json, pathlib, re, zipfile

root = pathlib.Path(__file__).resolve().parent.parent
built = root / "build/windows/x64/releasedbg"
out = root / "build/release"
out.mkdir(parents=True, exist_ok=True)
version = re.search(r'set_version\("([\d.]+)"\)', (root / "xmake.lua").read_text(encoding="utf-8"))[1]
menu = "MCM/Config/SkyVATS/"

files = {p.relative_to(root / "dist").as_posix(): p.read_bytes() for p in (root / "dist").rglob("*") if p.is_file()}
files["SKSE/Plugins/SkyVATS.dll"] = (built / "SkyVATS.dll").read_bytes()
files["SKSE/Plugins/SkyVATS.LICENSE.txt"] = (root / "LICENSE").read_bytes()
files["SKSE/Plugins/SkyVATS.EXCEPTIONS.txt"] = (root / "EXCEPTIONS").read_bytes()

# The settings file, the menu and the code must agree.
ini = files[menu + "settings.ini"].decode("utf-8")
values = dict(re.findall(r"^(\w+)\s*=\s*(\S+)", ini, re.M))
text = files[menu + "config.json"].decode("utf-8-sig")
json.loads(text)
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
write(f"SkyVATS-{version}-test.zip", files | {"SKSE/Plugins/SkyVATS.pdb": (built / "SkyVATS.pdb").read_bytes()})
write(f"SkyVATS-{version}.zip", files | {menu + "settings.ini": ini.replace("bTestTools = 1", "bTestTools = 0").encode("utf-8")})
