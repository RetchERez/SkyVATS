-- SkyVATS: aim at limbs in slow motion in Skyrim
-- Copyright (C) 2026 RetchERezzed
--
-- This program is free software: you can redistribute it and/or modify it under the terms of the
-- GNU General Public License, version 3, as published by the Free Software Foundation, with the
-- additional permissions in the file EXCEPTIONS. It comes WITHOUT ANY WARRANTY. The full license
-- is in the file LICENSE and at <https://www.gnu.org/licenses/gpl-3.0.html>.
-- SPDX-License-Identifier: GPL-3.0-only

set_xmakever("3.0.0")

-- Keep the folder names of whoever builds this out of the finished file.
add_cxflags("/d1trimfile:" .. path.translate(os.projectdir()), { force = true })

includes("extern/CommonLibSSE-NG")

set_project("SkyVATS")
set_version("1.1.0")
set_license("GPL-3.0")
set_languages("c++23")
set_warnings("allextra")
set_encodings("utf-8")

add_rules("mode.debug", "mode.releasedbg")

target("SkyVATS")
    add_deps("commonlibsse-ng")
    add_rules("commonlibsse-ng.plugin", {
        name = "SkyVATS",
        author = "SkyVATS contributors",
        description = "Fallout-style limb targeting for Skyrim"
    })
    add_files("src/*.cpp")
    add_headerfiles("src/*.h")
    add_includedirs("src")
    set_pcxxheader("src/PCH.h")
    add_defines("NOMINMAX")
    add_shflags("/PDBALTPATH:%_PDB%", { force = true })
target_end()
