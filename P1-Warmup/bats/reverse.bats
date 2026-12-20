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

@test "missing trailing newline matches tac behavior" {
    run bash -c "printf 'a\nb' | '$BIN'"
    [ "$status" -eq 0 ]
    [ "$output" = "ba" ]
}

@test "blank lines inside the input are preserved" {
    run bash -c "printf 'x\n\ny\n' | '$BIN'"
    [ "$status" -eq 0 ]
    [ "$output" = $'y\n\nx' ]
}

@test "handles a very long line" {
    head -c 20000 /dev/zero | tr '\0' 'x' > "$TMP/long.txt"
    printf '\n' >> "$TMP/long.txt"
    run "$BIN" "$TMP/long.txt"
    [ "$status" -eq 0 ]
    [ "${#output}" -eq 20000 ]
}

@test "reverses a multi-line file" {
    local i
    for i in $(seq 1 2000); do
        printf 'line %s\n' "$i"
    done > "$TMP/many.txt"
    run "$BIN" "$TMP/many.txt"
    [ "$status" -eq 0 ]
    [ "${lines[0]}" = "line 2000" ]
    [ "${lines[1999]}" = "line 1" ]
}

@test "reverses a file larger than the prefetch block" {
    seq 1 300000 > "$TMP/large.txt"
    tac "$TMP/large.txt" > "$TMP/expected.txt"

    "$BIN" "$TMP/large.txt" > "$TMP/out.txt"

    cmp "$TMP/out.txt" "$TMP/expected.txt"
}

@test "reports an input file that cannot be opened" {
    run "$BIN" "$TMP/missing.txt"
    [ "$status" -eq 1 ]
    [ "$output" = "error: cannot open file '$TMP/missing.txt'" ]
}

@test "writes error messages to stderr" {
    run bash -c '"$1" "$2" > "$3" 2> "$4"' _ "$BIN" "$TMP/missing.txt" "$TMP/out.txt" "$TMP/err.txt"
    [ "$status" -eq 1 ]
    [ ! -s "$TMP/out.txt" ]
    [ "$(cat "$TMP/err.txt")" = "error: cannot open file '$TMP/missing.txt'" ]
}

@test "reports an output file that cannot be opened" {
    printf 'data\n' > "$TMP/in.txt"
    run "$BIN" "$TMP/in.txt" "$TMP/no-such-dir/out.txt"
    [ "$status" -eq 1 ]
    [ "$output" = "error: cannot open file '$TMP/no-such-dir/out.txt'" ]
}

@test "preserves binary data including NUL bytes" {
    printf 'a\0b\nc\0d\n' > "$TMP/in.bin"
    printf 'c\0d\na\0b\n' > "$TMP/expected.bin"
    run "$BIN" "$TMP/in.bin" "$TMP/out.bin"
    [ "$status" -eq 0 ]
    run cmp "$TMP/out.bin" "$TMP/expected.bin"
    [ "$status" -eq 0 ]
}

@test "reports a read error on directory input" {
    run "$BIN" "$TMP"
    [ "$status" -eq 1 ]
    [ "$output" = "error: failed to read input" ]
}

@test "rejects more than two arguments" {
    run "$BIN" a b c
    [ "$status" -eq 1 ]
    [ "$output" = "usage: reverse <input> <output>" ]
}

@test "rejects identical input and output files without truncating" {
    printf 'keep me\n' > "$TMP/file.txt"
    run "$BIN" "$TMP/file.txt" "$TMP/file.txt"
    [ "$status" -eq 1 ]
    [ "$output" = "Input and output file must differ" ]
    [ "$(cat "$TMP/file.txt")" = "keep me" ]
}

@test "does not truncate output when input preparation fails" {
    printf 'keep me\n' > "$TMP/out.txt"

    run bash -c 'ulimit -n 5; printf "data\n" | "$1" /dev/stdin "$2"' _ "$BIN" "$TMP/out.txt"

    [ "$status" -ne 0 ]
    [ "$(cat "$TMP/out.txt")" = "keep me" ]
}

@test "reverses a line spanning several blocks" {
    head -c 200000 /dev/zero | tr '\0' 'x' > "$TMP/longline.txt"
    printf '\nnext\n' >> "$TMP/longline.txt"
    tac "$TMP/longline.txt" > "$TMP/expected.txt"

    "$BIN" "$TMP/longline.txt" > "$TMP/out.txt"

    cmp "$TMP/out.txt" "$TMP/expected.txt"
}

@test "reverses a pseudo-file that reports zero size" {
    if [ ! -r /proc/version ]; then
        skip "/proc/version is not readable"
    fi
    tac /proc/version > "$TMP/expected.txt"

    "$BIN" /proc/version > "$TMP/out.txt"

    cmp "$TMP/out.txt" "$TMP/expected.txt"
}

@test "fails fast when output cannot be opened" {
    run timeout 2 bash -c 'yes | "$1" /dev/stdin "$2"' _ "$BIN" "$TMP/no-such-dir/out.txt"

    [ "$status" -eq 1 ]
    [[ "$output" == *"cannot open file '$TMP/no-such-dir/out.txt'"* ]]
}

@test "reports a write error on a full output device" {
    printf 'data\n' > "$TMP/in.txt"

    run "$BIN" "$TMP/in.txt" /dev/full

    [ "$status" -eq 1 ]
    [ "$output" = "error: write failed" ]
}

@test "rejects a symlink output that aliases the input" {
    printf 'keep me\n' > "$TMP/in.txt"
    ln -s "$TMP/in.txt" "$TMP/link.txt"

    run "$BIN" "$TMP/in.txt" "$TMP/link.txt"

    [ "$status" -eq 1 ]
    [ "$output" = "Input and output file must differ" ]
    [ "$(cat "$TMP/in.txt")" = "keep me" ]
}

@test "rejects a hardlink output that aliases the input" {
    printf 'keep me\n' > "$TMP/in.txt"
    ln "$TMP/in.txt" "$TMP/link.txt"

    run "$BIN" "$TMP/in.txt" "$TMP/link.txt"

    [ "$status" -eq 1 ]
    [ "$output" = "Input and output file must differ" ]
    [ "$(cat "$TMP/in.txt")" = "keep me" ]
}

@test "reverses input from a named fifo" {
    mkfifo "$TMP/fifo"
    (printf 'one\ntwo\n' > "$TMP/fifo") &
    writer=$!

    timeout 5 "$BIN" "$TMP/fifo" "$TMP/out.txt"
    wait "$writer"

    [ "$(cat "$TMP/out.txt")" = $'two\none' ]
}
