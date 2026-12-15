#!/usr/bin/env bats

load test_helper

@test "runs commands from a batch file without a prompt" {
    printf 'echo hello\n' > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [ "$output" = "hello" ]
}

@test "passes arguments through to the command" {
    printf 'echo one two three\n' > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [ "$output" = "one two three" ]
}

@test "runs multiple commands in order" {
    printf 'echo first\necho second\n' > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [ "$output" = $'first\nsecond' ]
}

@test "treats tabs as whitespace" {
    printf 'echo\thello\t\tworld\n' > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [ "$output" = "hello world" ]
}

@test "prints the prompt in interactive mode" {
    run bash -c "printf '\n' | '$BIN'"
    [ "$status" -eq 0 ]
    [ "$output" = "wish> wish> " ]
}

@test "runs commands in interactive mode" {
    run bash -c "printf 'echo hi\n' | '$BIN'"
    [ "$status" -eq 0 ]
    [ "$output" = $'wish> hi\nwish> ' ]
}

@test "exits cleanly on EOF" {
    run bash -c "printf '' | '$BIN'"
    [ "$status" -eq 0 ]
    [ "$output" = "wish> " ]
}

@test "skips blank and whitespace-only lines" {
    printf '\n   \n\t\necho after blank\n' > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [ "$output" = "after blank" ]
}

@test "cd changes directory for later commands" {
    local expected
    expected="$(cd "$TMP" && pwd -P)"
    printf 'cd %s\npwd\n' "$TMP" > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [ "$output" = "$expected" ]
}

@test "cd rejects a wrong number of arguments" {
    printf 'cd\necho after\n' > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [[ "$output" == *"wish: cd requires exactly one argument"* ]]
    [[ "$output" == *"after"* ]]
}

@test "cd reports a directory that cannot be entered" {
    printf 'cd /no/such/directory\necho after\n' > "$TMP/batch.txt"
    run "$BIN" "$TMP/batch.txt"
    [ "$status" -eq 0 ]
    [[ "$output" == *"wish: cannot change directory to: /no/such/directory"* ]]
    [[ "$output" == *"after"* ]]
}
