#!/usr/bin/env bats

load test_helper

@test "runs commands from a batch file without a prompt" {
    printf 'echo hello\nexit\n' > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [ "$output" = "hello" ]
}

@test "handles a long command line" {
    {
        printf 'echo '
        head -c 2000 /dev/zero | tr '\0' 'x'
        printf '\nexit\n'
    } > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [ "${#output}" -eq 2000 ]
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

@test "an empty path disables external commands" {
    make_script "$TMP/script.sh" 'echo no'
    printf 'path\necho no\n%s/script.sh\nexit\n' "$TMP" > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [[ "$output" == *"wish: command not found: echo"* ]]
    [[ "$output" == *"wish: command not found: $TMP/script.sh"* ]]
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

@test "reports a failed redirect open" {
    printf 'echo hello > %s/no-such-dir/out.txt\necho after\nexit\n' "$TMP" > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [[ "$output" == *"wish: cannot redirect output to: $TMP/no-such-dir/out.txt"* ]]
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

@test "rejects too many arguments" {
    {
        printf 'echo'
        for ((i = 0; i < 65; i++)); do
            printf ' a'
        done
        printf '\nexit\n'
    } > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [[ "$output" == *"wish: too many arguments"* ]]
}

@test "rejects too many parallel commands" {
    {
        printf 'echo x'
        for ((i = 0; i < 64; i++)); do
            printf ' & echo x'
        done
        printf '\nexit\n'
    } > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [[ "$output" == *"wish: too many parallel commands"* ]]
}

@test "path built-in replaces the initial path" {
    mkdir -p "$TMP/bin"
    make_script "$TMP/bin/envcmd" 'echo env path'
    printf 'path %s\nenvcmd\nexit\n' "$TMP/bin" > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [ "$output" = "env path" ]
}
