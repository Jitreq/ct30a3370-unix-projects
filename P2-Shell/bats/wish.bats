#!/usr/bin/env bats

load test_helper

@test "runs commands from a batch file without a prompt" {
    printf 'echo hello\nexit\n' > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [ "$output" = "hello" ]
}

@test "passes arguments through to the command" {
    printf 'echo one two three\nexit\n' > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [ "$output" = "one two three" ]
}

@test "runs multiple commands in order" {
    printf 'echo first\necho second\nexit\n' > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [ "$output" = $'first\nsecond' ]
}

@test "treats tabs as whitespace" {
    printf 'echo\thello\t\tworld\nexit\n' > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [ "$output" = "hello world" ]
}

@test "prints the prompt in interactive mode" {
    run bash -c "printf 'exit\n' | '$BIN'"
    [ "$status" -eq 0 ]
    [ "$output" = "wish> " ]
}

@test "runs commands in interactive mode" {
    run bash -c "printf 'echo hi\nexit\n' | '$BIN'"
    [ "$status" -eq 0 ]
    [ "$output" = $'wish> hi\nwish> ' ]
}

@test "exits cleanly on EOF" {
    run bash -c "printf '' | '$BIN'"
    [ "$status" -eq 0 ]
    [ "$output" = "wish> " ]
}

@test "skips blank and whitespace-only lines" {
    printf '\n   \n\t\necho after blank\nexit\n' > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [ "$output" = "after blank" ]
}

@test "keeps running after a failed command" {
    printf 'no_such_command_xyz\necho still here\nexit\n' > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [[ "$output" == *"wish: command not found: no_such_command_xyz"* ]]
    [[ "$output" == *"still here"* ]]
}

@test "runs a command given by absolute path" {
    make_script "$TMP/script.sh" 'echo from script'
    printf '%s\nexit\n' "$TMP/script.sh" > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [ "$output" = "from script" ]
}

@test "cd changes directory for later commands" {
    local expected
    expected="$(cd "$TMP" && pwd -P)"
    printf 'cd %s\npwd\nexit\n' "$TMP" > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [ "$output" = "$expected" ]
}

@test "cd rejects a wrong number of arguments" {
    printf 'cd\necho after\nexit\n' > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [[ "$output" == *"wish: cd requires exactly one argument"* ]]
    [[ "$output" == *"after"* ]]
}

@test "cd reports a directory that cannot be entered" {
    printf 'cd /no/such/directory\necho after\nexit\n' > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [[ "$output" == *"wish: cannot change directory to: /no/such/directory"* ]]
    [[ "$output" == *"after"* ]]
}

@test "path replaces the search path used for commands" {
    printf 'path /nonexistent\necho not found\npath /bin\necho found\nexit\n' > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [[ "$output" == *"wish: command not found: echo"* ]]
    [[ "$output" == *"found"* ]]
    ! grep -qx "not found" <<< "$output"
}

@test "an empty path disables lookup but keeps explicit commands" {
    make_script "$TMP/script.sh" 'echo explicit'
    printf 'path\necho no\n%s/script.sh\nexit\n' "$TMP" > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [[ "$output" == *"wish: command not found: echo"* ]]
    [[ "$output" == *"explicit"* ]]
    ! grep -qx "no" <<< "$output"
}

@test "exit rejects arguments and keeps running" {
    printf 'exit now\necho alive\nexit\n' > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [[ "$output" == *"wish: exit takes no arguments"* ]]
    [[ "$output" == *"alive"* ]]
}

@test "redirects stdout to a file" {
    printf 'echo hello > %s/out.txt\nexit\n' "$TMP" > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [ -z "$output" ]
    [ "$(cat "$TMP/out.txt")" = "hello" ]
}

@test "truncates an existing redirection target" {
    printf 'old content\n' > "$TMP/out.txt"
    printf 'echo new > %s/out.txt\nexit\n' "$TMP" > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [ "$(cat "$TMP/out.txt")" = "new" ]
}

@test "redirects stderr to the same file" {
    printf 'ls %s/missing > %s/out.txt\nexit\n' "$TMP" "$TMP" > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [ -z "$output" ]
    [ -s "$TMP/out.txt" ]
}

@test "supports operators without surrounding whitespace" {
    printf 'echo hi>%s/out.txt\n' "$TMP" > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [ "$(cat "$TMP/out.txt")" = "hi" ]
}

@test "runs parallel commands" {
    printf 'echo one & echo two & echo three\nexit\n' > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [[ "$output" == *"one"* ]]
    [[ "$output" == *"two"* ]]
    [[ "$output" == *"three"* ]]
}

@test "waits for parallel commands to finish" {
    cat > "$TMP/slow.sh" <<EOF
#!/bin/sh
sleep 0.2
echo done > "$TMP/late.txt"
EOF
    chmod +x "$TMP/slow.sh"
    printf '%s & echo started\nexit\n' "$TMP/slow.sh" > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [ "$(cat "$TMP/late.txt")" = "done" ]
}

@test "combines parallel commands with redirection" {
    printf 'echo one > %s/a.txt & echo two > %s/b.txt\nexit\n' "$TMP" "$TMP" > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [ "$(cat "$TMP/a.txt")" = "one" ]
    [ "$(cat "$TMP/b.txt")" = "two" ]
}

@test "rejects multiple redirection targets" {
    printf 'echo hi > %s/a.txt > %s/b.txt\necho after\nexit\n' "$TMP" "$TMP" > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [[ "$output" == *"wish: redirection requires exactly one file"* ]]
    [[ "$output" == *"after"* ]]
    [ ! -e "$TMP/a.txt" ]
    [ ! -e "$TMP/b.txt" ]
}

@test "rejects a redirection without a target" {
    printf 'echo hi >\necho after\nexit\n' > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [[ "$output" == *"wish: redirection requires exactly one file"* ]]
    [[ "$output" == *"after"* ]]
}

@test "rejects a leading empty command before '&'" {
    printf '& echo hi\necho after\nexit\n' > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [[ "$output" == *"wish: empty command around '&'"* ]]
    [[ "$output" == *"after"* ]]
}

@test "rejects a trailing empty command after '&'" {
    printf 'echo hi &\nexit\n' > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [[ "$output" == *"wish: empty command around '&'"* ]]
}

@test "starts with /bin as its only search directory" {
    mkdir -p "$TMP/bin"
    make_script "$TMP/bin/envcmd" 'echo env path'
    printf 'envcmd\nexit\n' > "$TMP/batch.txt"
    run env PATH="$TMP/bin" "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [[ "$output" == *"wish: command not found: envcmd"* ]]
}

@test "path accepts 32 entries of 1024 bytes" {
    local entry args=()
    local i
    entry="/$(printf 'a%.0s' {1..1023})"
    for ((i = 0; i < 32; i++)); do
        args+=("$entry")
    done
    {
        printf 'path'
        printf ' %s' "${args[@]}"
        printf '\necho should-not-run\npath /bin\necho ok\nexit\n'
    } > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [[ "$output" == *"wish: command not found: echo"* ]]
    [[ "$output" == *"ok"* ]]
    [[ "$output" != *"should-not-run"* ]]
    [[ "$output" != *"path entry is too long"* ]]
    [[ "$output" != *"too many path entries"* ]]
}

@test "path built-in replaces the initial path" {
    mkdir -p "$TMP/bin"
    make_script "$TMP/bin/envcmd" 'echo env path'
    printf 'path %s\nenvcmd\nexit\n' "$TMP/bin" > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [ "$output" = "env path" ]
}

@test "rejects more than one argument" {
    run "$BIN" one two
    [ "$status" -eq 1 ]
    [ "$output" = "wish: usage: wish [batch file]" ]
}

@test "reports a batch file that cannot be opened" {
    run "$BIN" "$TMP/missing.txt"
    [ "$status" -eq 1 ]
    [ "$output" = "wish: cannot open batch file: $TMP/missing.txt" ]
}

@test "writes error messages to stderr" {
    printf 'no_such_command_xyz\nexit\n' > "$TMP/batch.txt"
    run bash -c '"$1" "$2" > "$3" 2> "$4"' _ "$BIN" "$TMP/batch.txt" "$TMP/out.txt" "$TMP/err.txt"
    [ "$status" -eq 0 ]
    [ ! -s "$TMP/out.txt" ]
    [[ "$(cat "$TMP/err.txt")" == *"wish: command not found: no_such_command_xyz"* ]]
}

@test "redirects built-in errors to a file" {
    printf 'cd %s/missing > %s/out.txt\necho after\nexit\n' "$TMP" "$TMP" > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [ "$output" = "after" ]
    [[ "$(cat "$TMP/out.txt")" == *"wish: cannot change directory to: $TMP/missing"* ]]
}

@test "truncates the redirect target for built-ins" {
    printf 'old content\n' > "$TMP/out.txt"
    printf 'path /bin > %s/out.txt\necho ok\nexit\n' "$TMP" > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [ "$output" = "ok" ]
    [ ! -s "$TMP/out.txt" ]
}

@test "does not treat directories as commands" {
    mkdir -p "$TMP/bin/dircmd"
    printf 'path %s\ndircmd\n%s/dircmd\nexit\n' "$TMP/bin" "$TMP/bin" > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [[ "$output" == *"wish: command not found: dircmd"* ]]
    [[ "$output" == *"wish: command not found: $TMP/bin/dircmd"* ]]
    [[ "$output" != *"cannot execute"* ]]
}

@test "waits for parallel commands before exiting" {
    cat > "$TMP/slow.sh" <<EOF
#!/bin/sh
sleep 0.2
echo done > "$TMP/late.txt"
EOF
    chmod +x "$TMP/slow.sh"
    printf '%s & exit\n' "$TMP/slow.sh" > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [ "$(cat "$TMP/late.txt")" = "done" ]
}

@test "stops running commands after exit on the same line" {
    printf 'sleep 0.1 & exit & echo should-not-run\nexit\n' > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [[ "$output" != *"should-not-run"* ]]
}

@test "fails when error output cannot be written" {
    if [[ "$BIN" == */build/valgrind/* ]]; then
        skip "valgrind wrapper cannot run with stderr redirected to /dev/full"
    fi
    printf 'echo hi >\nexit\n' > "$TMP/batch.txt"
    run bash -c '"$1" "$2" 2>/dev/full' _ "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 1 ]
}

@test "runs normally when stderr is closed at startup" {
    if [[ "$BIN" == */build/valgrind/* ]]; then
        skip "valgrind fails when stderr is closed"
    fi
    printf 'cd %s/missing\necho after\nexit\n' "$TMP" > "$TMP/batch.txt"
    run bash -c '"$1" "$2" 2>&-' _ "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [ "$output" = "after" ]
}

@test "does not leak the batch file descriptor to children" {
    printf 'ls -l /proc/self/fd > %s/fds.txt\nexit\n' "$TMP" > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [ -f "$TMP/fds.txt" ]
    ! grep -q "$TMP/batch.txt" "$TMP/fds.txt"
}

@test "rejects too many arguments on one line" {
    {
        printf 'echo'
        for ((i = 0; i < 64; i++)); do printf ' a'; done
        printf '\necho after\nexit\n'
    } > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [[ "$output" == *"wish: too many arguments"* ]]
    [[ "$output" == *"after"* ]]
}

@test "rejects too many parallel commands on one line" {
    {
        for ((i = 0; i < 64; i++)); do printf 'true & '; done
        printf 'true\necho after\nexit\n'
    } > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [[ "$output" == *"wish: too many parallel commands"* ]]
    [[ "$output" == *"after"* ]]
}

@test "empty path entries search the current directory" {
    make_script "$TMP/cwdcmd" 'echo cwd-found'
    printf 'cd %s\npath :/bin\ncwdcmd\npath /bin:\ncwdcmd\nexit\n' "$TMP" > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [ "${lines[0]}" = "cwd-found" ]
    [ "${lines[1]}" = "cwd-found" ]
}

@test "reports too many path entries" {
    local args=()
    local i
    for ((i = 1; i <= 33; i++)); do args+=("/dir$i"); done
    printf 'path %s\necho after\nexit\n' "${args[*]}" > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [[ "$output" == *"wish: too many path entries"* ]]
    [[ "$output" == *"after"* ]]
}

@test "reports an overlong path entry" {
    local entry
    entry="/$(printf 'a%.0s' {1..1024})"
    printf 'path %s\necho after\nexit\n' "$entry" > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [[ "$output" == *"wish: path entry is too long"* ]]
    [[ "$output" == *"after"* ]]
}

@test "reports a redirect target that cannot be opened" {
    printf 'echo hi > %s/missing/out.txt\necho after\nexit\n' "$TMP" > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [[ "$output" == *"wish: cannot redirect output to: $TMP/missing/out.txt"* ]]
    [[ "$output" == *"after"* ]]
}

@test "reports a built-in redirect target that cannot be opened" {
    printf 'cd %s > %s/missing/out.txt\necho after\nexit\n' "$TMP" "$TMP" > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [[ "$output" == *"wish: cannot redirect output to: $TMP/missing/out.txt"* ]]
    [[ "$output" == *"after"* ]]
}

@test "reports a file that cannot be executed" {
    printf 'not a script\n' > "$TMP/bad.sh"
    chmod +x "$TMP/bad.sh"
    printf '%s\necho after\nexit\n' "$TMP/bad.sh" > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [[ "$output" == *"wish: cannot execute: $TMP/bad.sh"* ]]
    [[ "$output" == *"after"* ]]
}
