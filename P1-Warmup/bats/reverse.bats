#!/usr/bin/env bats

load test_helper

@test "reverses lines read from stdin" {
    run bash -c "printf 'one\ntwo\nthree\n' | '$BIN'"
    [ "$status" -eq 0 ]
    [ "$output" = $'three\ntwo\none' ]
}

@test "reverses a file to stdout" {
    printf 'alpha\nbeta\ngamma\n' > "$TMP/in.txt"
    run "$BIN" "$TMP/in.txt"
    [ "$status" -eq 0 ]
    [ "$output" = $'gamma\nbeta\nalpha' ]
}

@test "writes a reversed file to the output file" {
    printf 'a\nb\nc\n' > "$TMP/in.txt"
    run "$BIN" "$TMP/in.txt" "$TMP/out.txt"
    [ "$status" -eq 0 ]
    [ -f "$TMP/out.txt" ]
    [ "$(cat "$TMP/out.txt")" = $'c\nb\na' ]
}

@test "empty input produces empty output" {
    : > "$TMP/empty.txt"
    run "$BIN" "$TMP/empty.txt"
    [ "$status" -eq 0 ]
    [ -z "$output" ]
}
