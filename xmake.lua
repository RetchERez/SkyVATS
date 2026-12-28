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
