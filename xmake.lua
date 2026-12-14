-- OS Systems Development: xmake build and test entry point.

set_project("os-systems-dev")
set_version("0.1.0")
set_toolchains("clang")

-- Keep compile_commands.json in sync for clangd on every build.
add_rules("plugin.compile_commands.autoupdate", {outputdir = ".", lsp = "clangd"})

-- Shared compiler flags. Keep module-specific flags in the target block.
rule("project.c")
    on_config(function (target)
        for _, flag in ipairs({
            "-std=c23",
            "-O2",
            "-Wall", "-Wextra", "-Wpedantic",
            "-Wshadow", "-Wconversion", "-Wsign-conversion",
            "-Wformat=2", "-Wundef", "-Wcast-qual",
            "-Wstrict-prototypes", "-Wmissing-prototypes", "-Werror",
        }) do
            target:add("cflags", flag)
        end
        target:add("defines", "_POSIX_C_SOURCE=200809L", "_FILE_OFFSET_BITS=64")
        target:set("toolset.ld", "clang")
    end)

target("reverse")
    set_kind("binary")
    add_rules("project.c")
    add_files("P1-Warmup/src/**.c")
    add_includedirs("P1-Warmup/src")
    set_targetdir("build")
