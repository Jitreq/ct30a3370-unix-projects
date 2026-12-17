#!/usr/bin/env bats

load test_helper

@test "prints usage with no arguments" {
    run "$BIN_PUNZIP"
    [ "$status" -eq 1 ]
    [ "$output" = "usage: punzip [-o FILE] file [file ...]" ]
}

@test "decodes a single run" {
    write_run 3 97 > "$TMP/in.z"
    punzip_to_file "$TMP/in.z"
    [ "$status" -eq 0 ]
    [ "$(cat "$TMP/out.bin")" = "aaa" ]
}

@test "decodes multiple runs" {
    { write_run 3 97; write_run 2 98; } > "$TMP/in.z"
    punzip_to_file "$TMP/in.z"
    [ "$status" -eq 0 ]
    [ "$(cat "$TMP/out.bin")" = "aaabb" ]
}

@test "decodes an empty archive" {
    : > "$TMP/empty.z"
    punzip_to_file "$TMP/empty.z"
    [ "$status" -eq 0 ]
    [ ! -s "$TMP/out.bin" ]
}

@test "rejects a truncated archive" {
    printf 'abc' > "$TMP/bad.z"
    run "$BIN_PUNZIP" "$TMP/bad.z"
    [ "$status" -eq 7 ]
    [ "$output" = "punzip: invalid compressed data" ]
}

@test "reports a file that cannot be opened" {
    run "$BIN_PUNZIP" "$TMP/missing.z"
    [ "$status" -eq 2 ]
    [ "$output" = "punzip: cannot open file '$TMP/missing.z'" ]
}
