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
    {
        write_run 3 97
        write_run 2 98
    } > "$TMP/in.z"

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

@test "concatenates several archives in argument order" {
    write_run 2 97 > "$TMP/a.z"
    write_run 1 98 > "$TMP/b.z"

    punzip_to_file "$TMP/a.z" "$TMP/b.z"

    [ "$status" -eq 0 ]
    [ "$(cat "$TMP/out.bin")" = "aab" ]
}

@test "ignores empty archives between non-empty ones" {
    write_run 2 97 > "$TMP/a.z"
    : > "$TMP/empty.z"

    punzip_to_file "$TMP/a.z" "$TMP/empty.z" "$TMP/a.z"

    [ "$status" -eq 0 ]
    [ "$(cat "$TMP/out.bin")" = "aaaa" ]
}

@test "writes output to -o" {
    write_run 3 97 > "$TMP/in.z"

    run "$BIN_PUNZIP" -o "$TMP/out.bin" "$TMP/in.z"

    [ "$status" -eq 0 ]
    [ "$(cat "$TMP/out.bin")" = "aaa" ]
}

@test "writes several archives to one -o output" {
    write_run 2 97 > "$TMP/a.z"
    write_run 1 98 > "$TMP/b.z"

    run "$BIN_PUNZIP" -o "$TMP/out.bin" "$TMP/a.z" "$TMP/b.z"

    [ "$status" -eq 0 ]
    [ "$(cat "$TMP/out.bin")" = "aab" ]
}

@test "creates an empty -o output for an empty archive" {
    : > "$TMP/empty.z"

    run "$BIN_PUNZIP" -o "$TMP/out.bin" "$TMP/empty.z"

    [ "$status" -eq 0 ]
    [ -f "$TMP/out.bin" ]
    [ ! -s "$TMP/out.bin" ]
}

@test "rejects -o naming an input archive" {
    write_run 3 97 > "$TMP/in.z"
    before=$(stat -c %s "$TMP/in.z")

    run "$BIN_PUNZIP" -o "$TMP/in.z" "$TMP/in.z"

    [ "$status" -eq 8 ]
    [ "$output" = "punzip: input and output must differ" ]
    [ "$(stat -c %s "$TMP/in.z")" -eq "$before" ]
}

@test "writes to a pipe" {
    printf 'abcabcabc' > "$TMP/in.txt"
    "$BIN" "$TMP/in.txt" > "$TMP/in.z"

    run bash -c "\"$BIN_PUNZIP\" \"\$1\" | cmp - \"\$2\"" _ "$TMP/in.z" "$TMP/in.txt"

    [ "$status" -eq 0 ]
}

@test "appends in order when stdout is opened for append" {
    printf 'prefix' > "$TMP/out.bin"
    head -c 1048576 /dev/urandom > "$TMP/in.bin"
    "$BIN" "$TMP/in.bin" > "$TMP/in.z"

    run bash -c "\"$BIN_PUNZIP\" \"\$1\" >> \"\$2\"" _ "$TMP/in.z" "$TMP/out.bin"

    [ "$status" -eq 0 ]
    {
        printf 'prefix'
        cat "$TMP/in.bin"
    } > "$TMP/expected.bin"
    cmp "$TMP/out.bin" "$TMP/expected.bin"
}

@test "decodes a run larger than the write buffer" {
    write_run 200000 120 > "$TMP/in.z"
    head -c 200000 /dev/zero | tr '\0' 'x' > "$TMP/expected.bin"

    punzip_to_file "$TMP/in.z"

    [ "$status" -eq 0 ]
    cmp "$TMP/out.bin" "$TMP/expected.bin"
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

@test "rejects a fifo input without blocking" {
    mkfifo "$TMP/fifo"

    run timeout 5 "$BIN_PUNZIP" -o "$TMP/out.bin" "$TMP/fifo"
    [ "$status" -eq 5 ]
    [ "$output" = "punzip: read failed" ]
    [ ! -e "$TMP/out.bin" ]
}

@test "rejects a directory" {
    run "$BIN_PUNZIP" "$TMP"

    [ "$status" -eq 5 ]
    [ "$output" = "punzip: read failed" ]
}

@test "reports a write error when the output pipe closes" {
    head -c 1048576 /dev/urandom > "$TMP/in.bin"
    "$BIN" "$TMP/in.bin" > "$TMP/in.z"
    run bash -c '"$1" "$2" | head -c 1 >/dev/null; exit "${PIPESTATUS[0]}"' _ "$BIN_PUNZIP" "$TMP/in.z"
    [ "$status" -eq 4 ]
    [ "$output" = "punzip: write failed" ]
}

@test "reports a write failure with a full output device" {
    write_run 3 97 > "$TMP/in.z"
    run "$BIN_PUNZIP" -o /dev/full "$TMP/in.z"
    [ "$status" -eq 4 ]
    [ "$output" = "punzip: write failed" ]
}

@test "rejects aliased output paths" {
    write_run 3 97 > "$TMP/in.z"
    ln -s "$TMP/in.z" "$TMP/sym.z"
    run "$BIN_PUNZIP" -o "$TMP/sym.z" "$TMP/in.z"
    [ "$status" -eq 8 ]
    [ "$output" = "punzip: input and output must differ" ]

    ln "$TMP/in.z" "$TMP/hard.z"
    run "$BIN_PUNZIP" -o "$TMP/hard.z" "$TMP/in.z"
    [ "$status" -eq 8 ]
    [ "$output" = "punzip: input and output must differ" ]
}

@test "ignores zero-count records in both decode paths" {
    printf '\000\000\000\000\141\002\000\000\000\142' > "$TMP/in.z"

    run bash -c '"$1" "$2"' _ "$BIN_PUNZIP" "$TMP/in.z"
    [ "$status" -eq 0 ]
    [ "$output" = "bb" ]

    run "$BIN_PUNZIP" -o "$TMP/out.bin" "$TMP/in.z"
    [ "$status" -eq 0 ]
    [ "$(cat "$TMP/out.bin")" = "bb" ]
}
