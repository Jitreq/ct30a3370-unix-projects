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

local function add_test_suite(module)
    add_tests("bats")
    on_test(function (target, opt)
        local root = os.projectdir()
        local envs = {
            BINARY_PATH = path.absolute(target:targetfile()),
        }
        local ok = os.execv("bats", {path.join(module, "bats")}, {
            try = true,
            curdir = root,
            setenvs = envs,
        })
        return ok == 0
    end)
end

target("reverse")
    set_kind("binary")
    add_rules("project.c")
    add_files("P1-Warmup/src/**.c")
    add_includedirs("P1-Warmup/src")
    add_defines("_GNU_SOURCE")
    set_targetdir("build")
    add_test_suite("P1-Warmup")
