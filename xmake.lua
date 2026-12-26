set_xmakever("3.0.0")

includes("extern/CommonLibSSE-NG")

set_project("SkyrimVATS")
set_version("0.1.0")
set_license("GPL-3.0")
set_languages("c++23")
set_warnings("allextra")
set_encodings("utf-8")

add_rules("mode.debug", "mode.releasedbg")

target("SkyrimVATS")
    add_deps("commonlibsse-ng")
    add_rules("commonlibsse-ng.plugin", {
        name = "SkyrimVATS",
        author = "SkyrimVATS contributors",
        description = "Fallout-style limb targeting for Skyrim"
    })
    add_files("src/*.cpp")
    add_headerfiles("src/*.h")
    add_includedirs("src")
    set_pcxxheader("src/PCH.h")
target_end()
