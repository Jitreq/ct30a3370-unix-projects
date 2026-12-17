#!/usr/bin/env bats

load test_helper

@test "round-trips a text file" {
    printf 'aaabb\nccc\n' > "$TMP/in.txt"

    "$BIN" "$TMP/in.txt" > "$TMP/in.z"
    "$BIN_PUNZIP" "$TMP/in.z" > "$TMP/out.bin"

    cmp "$TMP/out.bin" "$TMP/in.txt"
}

@test "round-trips binary data with NUL bytes" {
    printf 'a\0\0b\nc\0d\n' > "$TMP/in.bin"

    "$BIN" "$TMP/in.bin" > "$TMP/in.z"
    "$BIN_PUNZIP" "$TMP/in.z" > "$TMP/out.bin"

    cmp "$TMP/out.bin" "$TMP/in.bin"
}

@test "round-trips an empty file" {
    : > "$TMP/in.bin"

    "$BIN" "$TMP/in.bin" > "$TMP/in.z"
    "$BIN_PUNZIP" "$TMP/in.z" > "$TMP/out.bin"

    [ ! -s "$TMP/out.bin" ]
}

@test "round-trips several input files as one stream" {
    printf 'aa' > "$TMP/one.txt"
    printf 'aab\ncc' > "$TMP/two.txt"

    "$BIN" "$TMP/one.txt" "$TMP/two.txt" > "$TMP/in.z"
    "$BIN_PUNZIP" "$TMP/in.z" > "$TMP/out.bin"

    cat "$TMP/one.txt" "$TMP/two.txt" > "$TMP/expected.bin"
    cmp "$TMP/out.bin" "$TMP/expected.bin"
}

@test "round-trips a large random file" {
    head -c 1048576 /dev/urandom > "$TMP/in.bin"

    "$BIN" "$TMP/in.bin" > "$TMP/in.z"
    "$BIN_PUNZIP" "$TMP/in.z" > "$TMP/out.bin"

    cmp "$TMP/out.bin" "$TMP/in.bin"
}

@test "round-trips a large single run" {
    head -c 300000 /dev/zero | tr '\0' 'x' > "$TMP/in.bin"

    "$BIN" "$TMP/in.bin" > "$TMP/in.z"
    "$BIN_PUNZIP" "$TMP/in.z" > "$TMP/out.bin"

    cmp "$TMP/out.bin" "$TMP/in.bin"
}

@test "concatenates separately compressed archives" {
    printf 'first\n' > "$TMP/one.txt"
    printf 'second\n' > "$TMP/two.txt"

    "$BIN" "$TMP/one.txt" > "$TMP/one.z"
    "$BIN" "$TMP/two.txt" > "$TMP/two.z"
    "$BIN_PUNZIP" "$TMP/one.z" "$TMP/two.z" > "$TMP/out.bin"

    cat "$TMP/one.txt" "$TMP/two.txt" > "$TMP/expected.bin"
    cmp "$TMP/out.bin" "$TMP/expected.bin"
}
