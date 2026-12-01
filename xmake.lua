-- PMM JIP F4SE: an F4SE plugin that ports JIP LN NVSE function areas Big Iron doesn't cover
-- (actors, cells/world/weather, quests/messages, sound, nodes, events). Runs alongside Big Iron.
includes("extern/commonlibf4")

set_project("PMMJIP")
set_version("0.3.0")
set_license("GPL-3.0")
set_languages("c++23")
set_warnings("allextra")

add_rules("mode.debug", "mode.releasedbg")
add_rules("plugin.vsxmake.autoupdate")

target("PMMJIP")
    add_rules("commonlibf4.plugin", {
        name = "PMMJIP",
        author = "PMM",
        description = "PMM JIP F4SE - JIP LN NVSE functions for Fallout 4 Papyrus, companion to Big Iron"
    })

    add_files("src/**.cpp")
    add_headerfiles("src/**.h")
    add_includedirs("src")
    set_pcxxheader("src/pch.h")
