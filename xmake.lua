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

target("wish")
    set_kind("binary")
    add_rules("project.c")
    add_files("P2-Shell/src/**.c")
    add_includedirs("P2-Shell/src")
    set_targetdir("build")
    add_test_suite("P2-Shell")

task("test-valgrind")
    set_menu {
        usage = "xmake test-valgrind",
    }
    on_run(function ()
        local root = os.projectdir()
        local valgrind_dir = path.join(root, "build", "valgrind")
        local reverse_wrapper = path.join(valgrind_dir, "reverse")
        local reverse_binary = path.join(root, "build", "reverse")

        os.execv("xmake", {"-r"}, {curdir = root})
        if not os.isdir(valgrind_dir) then
            os.mkdir(valgrind_dir)
        end
        io.writefile(reverse_wrapper, string.format([[
#!/bin/sh
exec valgrind --quiet --error-exitcode=99 --leak-check=full --errors-for-leak-kinds=all --child-silent-after-fork=yes -- %s "$@"
]], reverse_binary))
        os.execv("chmod", {"+x", reverse_wrapper})
        local envs = {
            BINARY_PATH = reverse_wrapper,
        }
        local ok = os.execv("bats", {path.join(root, "P1-Warmup", "bats")}, {
            try = true,
            curdir = root,
            envs = envs,
        })
        if ok ~= 0 then
            os.raise(string.format("bats failed with exit code %d", ok))
        end
    end)
