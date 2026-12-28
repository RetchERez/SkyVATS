# SkyVATS: aim at limbs in slow motion in Skyrim
# Copyright (C) 2026 RetchERezzed
#
# This program is free software: you can redistribute it and/or modify it under the terms of the
# GNU General Public License, version 3, as published by the Free Software Foundation, with the
# additional permissions in the file EXCEPTIONS. It comes WITHOUT ANY WARRANTY. The full license
# is in the file LICENSE and at <https://www.gnu.org/licenses/gpl-3.0.html>.
# SPDX-License-Identifier: GPL-3.0-only

"""Writes dist/SkyVATS.esp: one quest that puts our page in the Mod Configuration Menu.

The quest uses MCM Helper's own MCM_ConfigBase script, so nothing has to be compiled.
The plugin is flagged light (ESL), so it does not use up a normal plugin slot.
"""
import struct
import sys
from pathlib import Path


def zstr(text):
    return text.encode("cp1252") + b"\0"


def wstr(text):
    data = text.encode("cp1252")
    return struct.pack("<H", len(data)) + data


def field(tag, data):
    return tag + struct.pack("<H", len(data)) + data


def record(tag, flags, form_id, data, vcs=0, version=44):
    return tag + struct.pack("<IIIIHH", len(data), flags, form_id, vcs, version, 0) + data


def group(label, data, stamp=0):
    return b"GRUP" + struct.pack("<I4sIII", len(data) + 24, label, 0, stamp, 0) + data


def menu_quest(form_id, editor_id, script, mod_name, vcs=0):
    vmad = struct.pack("<hhH", 5, 2, 1)
    vmad += wstr(script) + b"\0" + struct.pack("<H", 1)
    vmad += wstr("ModName") + b"\x02\x01" + wstr(mod_name)
    vmad += b"\x02" + struct.pack("<HH", 0, 0)  # no script fragments
    vmad += struct.pack("<HHhI", 1, 0, 0, form_id)  # alias 0 of this quest
    vmad += struct.pack("<hhH", 5, 2, 1) + wstr("SKI_PlayerLoadGameAlias") + b"\0" + struct.pack("<H", 0)
    data = field(b"EDID", zstr(editor_id)) + field(b"VMAD", vmad) + field(b"FULL", zstr(editor_id))
    data += field(b"DNAM", bytes.fromhex("110000ff0000000000000000"))  # start game enabled
    data += field(b"NEXT", b"") + field(b"ANAM", struct.pack("<I", 1))
    data += field(b"ALST", struct.pack("<I", 0)) + field(b"ALID", zstr("PlayerAlias"))
    data += field(b"FNAM", struct.pack("<I", 0)) + field(b"ALFR", struct.pack("<I", 0x14))  # the player
    data += field(b"VTCK", struct.pack("<I", 0)) + field(b"ALED", b"")
    return record(b"QUST", 0, form_id, data, vcs)


def header(records, next_id, author, masters):
    data = field(b"HEDR", struct.pack("<fII", 1.7, records, next_id)) + field(b"CNAM", zstr(author))
    for master in masters:
        data += field(b"MAST", zstr(master)) + field(b"DATA", bytes(8))
    return record(b"TES4", 0x200, 0, data + field(b"INTV", struct.pack("<I", 1)))


def build():
    quest = menu_quest(0x01000800, "SkyVATS_MCM", "MCM_ConfigBase", "SkyVATS")
    return header(2, 0x801, "SkyVATS contributors", ["Skyrim.esm"]) + group(b"QUST", quest)


if __name__ == "__main__":
    out = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).parents[1] / "dist" / "SkyVATS.esp"
    out.write_bytes(build())
    print(out, out.stat().st_size, "bytes")
