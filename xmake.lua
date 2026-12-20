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

local function shell_quote(value)
    return "'" .. value:gsub("'", "'\\''") .. "'"
end

local function write_valgrind_wrapper(os_mod, io_mod, path_mod, root, name, binary)
    local dir = path_mod.join(root, "build", "valgrind")
    local wrapper = path_mod.join(dir, name)

    if not os_mod.isfile(binary) then
        os_mod.raise(string.format("valgrind wrapper binary not found: %s", binary))
    end
    if os_mod.execv("mkdir", {"-p", dir}, {try = true}) ~= 0 then
        os_mod.raise(string.format("failed to create valgrind wrapper directory: %s", dir))
    end
    io_mod.writefile(wrapper, string.format([[
#!/bin/sh
exec /usr/bin/valgrind --quiet --error-exitcode=99 --leak-check=full --errors-for-leak-kinds=definite,indirect,possible --child-silent-after-fork=yes -- %s "$@"
]], shell_quote(binary)))
    if not os_mod.isfile(wrapper) then
        os_mod.raise(string.format("failed to write valgrind wrapper: %s", wrapper))
    end
    if os_mod.execv("chmod", {"+x", wrapper}, {try = true}) ~= 0 then
        os_mod.raise(string.format("failed to make valgrind wrapper executable: %s", wrapper))
    end
    return wrapper
end

local function add_test_suite(module)
    add_tests("bats")
    on_test(function (target, opt)
        local root = os.projectdir()
        local binary = path.absolute(target:targetfile())
        if os.getenv("XMAKE_TEST_VALGRIND") then
            binary = write_valgrind_wrapper(os, io, path, root, target:name(),
                path.absolute(target:targetfile()))
        end
        local envs = {
            BINARY_PATH = binary,
            PUNZIP_PATH = path.join(root, "build", "punzip"),
        }
        if os.getenv("XMAKE_TEST_VALGRIND") and target:name() == "pzip" then
            local punzip_path = path.absolute(path.join(root, "build", "punzip"))
            envs.PUNZIP_PATH = write_valgrind_wrapper(os, io, path, root, "punzip", punzip_path)
        end
        local ok = os.execv("bats", {path.join(module, "bats")}, {
            try = true,
            curdir = root,
            envs = envs,
        })
        return ok == 0
    end)
end

target("common")
    set_kind("static")
    add_rules("project.c")
    add_files("common/*.c")
    add_includedirs("common", {public = true})
    set_targetdir("build")

target("reverse")
    set_kind("binary")
    add_rules("project.c")
    add_files("P1-Warmup/src/**.c")
    add_includedirs("P1-Warmup/src")
    add_defines("_GNU_SOURCE")
    add_deps("common")
    set_targetdir("build")
    add_test_suite("P1-Warmup")

target("wish")
    set_kind("binary")
    add_rules("project.c")
    add_files("P2-Shell/src/**.c")
    add_includedirs("P2-Shell/src")
    add_deps("common")
    set_targetdir("build")
    add_test_suite("P2-Shell")

target("pzip")
    set_kind("binary")
    add_rules("project.c")
    add_files("P3-Parallelzip/src/*.c", "P3-Parallelzip/src/bin/pzip/*.c")
    add_includedirs("P3-Parallelzip/src")
    add_defines("_DEFAULT_SOURCE")
    add_cflags("-pthread")
    add_ldflags("-pthread")
    add_deps("common", "punzip")
    set_targetdir("build")
    add_test_suite("P3-Parallelzip")

target("punzip")
    set_kind("binary")
    add_rules("project.c")
    add_files("P3-Parallelzip/src/*.c", "P3-Parallelzip/src/bin/punzip/*.c")
    add_includedirs("P3-Parallelzip/src")
    add_defines("_DEFAULT_SOURCE")
    add_cflags("-pthread")
    add_ldflags("-pthread")
    add_deps("common")
    set_targetdir("build")

task("test-valgrind")
    set_menu {
        usage = "xmake test-valgrind [tests]",
        description = "Run the project tests through valgrind wrappers.",
        options = {
            {nil, "tests", "vs", nil, "Test name patterns to run."},
        },
    }
    on_run(function ()
        import("core.base.option")
        local root = os.projectdir()
        local args = {"test"}
        local tests = option.get("tests")
        if tests then
            table.join2(args, tests)
        end
        local ok = os.execv("xmake", args, {
            try = true,
            curdir = root,
            envs = {XMAKE_TEST_VALGRIND = "1"},
        })
        if ok ~= 0 then
            os.raise(string.format("xmake test failed with exit code %d", ok))
        end
    end)
