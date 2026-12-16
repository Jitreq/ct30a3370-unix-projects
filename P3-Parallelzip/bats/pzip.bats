#!/usr/bin/env bats

load test_helper

@test "encodes a single run" {
    printf 'aaa' > "$TMP/in.txt"
    write_run 3 97 > "$TMP/expected.z"

    pzip_to_file "$TMP/in.txt"

    [ "$status" -eq 0 ]
    cmp "$TMP/out.z" "$TMP/expected.z"
}

@test "encodes multiple runs" {
    printf 'aaabb' > "$TMP/in.txt"
    {
        write_run 3 97
        write_run 2 98
    } > "$TMP/expected.z"

    pzip_to_file "$TMP/in.txt"

    [ "$status" -eq 0 ]
    cmp "$TMP/out.z" "$TMP/expected.z"
}

@test "merges runs across file boundaries" {
    printf 'aa' > "$TMP/one.txt"
    printf 'aab' > "$TMP/two.txt"
    {
        write_run 4 97
        write_run 1 98
    } > "$TMP/expected.z"

    pzip_to_file "$TMP/one.txt" "$TMP/two.txt"

    [ "$status" -eq 0 ]
    cmp "$TMP/out.z" "$TMP/expected.z"
}

@test "keeps separate files ordered when bytes differ" {
    printf 'aa' > "$TMP/one.txt"
    printf 'bb' > "$TMP/two.txt"
    {
        write_run 2 97
        write_run 2 98
    } > "$TMP/expected.z"

    pzip_to_file "$TMP/one.txt" "$TMP/two.txt"

    [ "$status" -eq 0 ]
    cmp "$TMP/out.z" "$TMP/expected.z"
}

@test "empty input produces empty output" {
    : > "$TMP/empty.txt"

    pzip_to_file "$TMP/empty.txt"

    [ "$status" -eq 0 ]
    [ ! -s "$TMP/out.z" ]
}

@test "empty files do not break a merged run" {
    printf 'aa' > "$TMP/one.txt"
    : > "$TMP/empty.txt"
    printf 'aa' > "$TMP/three.txt"
    write_run 4 97 > "$TMP/expected.z"

    pzip_to_file "$TMP/one.txt" "$TMP/empty.txt" "$TMP/three.txt"

    [ "$status" -eq 0 ]
    cmp "$TMP/out.z" "$TMP/expected.z"
}

@test "preserves NUL bytes" {
    printf 'a\0\0b' > "$TMP/in.bin"
    {
        write_run 1 97
        write_run 2 0
        write_run 1 98
    } > "$TMP/expected.z"

    pzip_to_file "$TMP/in.bin"

    [ "$status" -eq 0 ]
    cmp "$TMP/out.z" "$TMP/expected.z"
}

@test "merges a run across chunk boundaries" {
    head -c 300000 /dev/zero | tr '\0' 'x' > "$TMP/large.txt"
    write_run 300000 120 > "$TMP/expected.z"

    pzip_to_file "$TMP/large.txt"

    [ "$status" -eq 0 ]
    cmp "$TMP/out.z" "$TMP/expected.z"
}

@test "splits at a chunk boundary when the byte changes" {
    head -c 262144 /dev/zero | tr '\0' 'a' > "$TMP/one.txt"
    printf 'b' > "$TMP/two.txt"
    {
        write_run 262144 97
        write_run 1 98
    } > "$TMP/expected.z"

    pzip_to_file "$TMP/one.txt" "$TMP/two.txt"

    [ "$status" -eq 0 ]
    cmp "$TMP/out.z" "$TMP/expected.z"
}

@test "writes the archive to -o" {
    printf 'aaa' > "$TMP/in.txt"
    write_run 3 97 > "$TMP/expected.z"

    run "$BIN" -o "$TMP/out.z" "$TMP/in.txt"

    [ "$status" -eq 0 ]
    cmp "$TMP/out.z" "$TMP/expected.z"
}

@test "treats -o - as stdout" {
    printf 'aaa' > "$TMP/in.txt"
    write_run 3 97 > "$TMP/expected.z"

    pzip_to_file -o - "$TMP/in.txt"

    [ "$status" -eq 0 ]
    cmp "$TMP/out.z" "$TMP/expected.z"
}

@test "writes -o with multiple inputs" {
    printf 'aa' > "$TMP/one.txt"
    printf 'bb' > "$TMP/two.txt"
    {
        write_run 2 97
        write_run 2 98
    } > "$TMP/expected.z"

    run "$BIN" -o "$TMP/out.z" "$TMP/one.txt" "$TMP/two.txt"

    [ "$status" -eq 0 ]
    cmp "$TMP/out.z" "$TMP/expected.z"
}

@test "prints usage with no arguments" {
    run "$BIN"
    [ "$status" -eq 1 ]
    [ "$output" = "usage: pzip [-o FILE] file [file ...]" ]
}

@test "rejects a missing -o argument" {
    run "$BIN" -o
    [ "$status" -eq 1 ]
    [ "$output" = "usage: pzip [-o FILE] file [file ...]" ]
}

@test "rejects an unknown option" {
    run "$BIN" -q
    [ "$status" -eq 1 ]
    [ "$output" = "usage: pzip [-o FILE] file [file ...]" ]
}

@test "reports a file that cannot be opened" {
    run "$BIN" "$TMP/missing.txt"
    [ "$status" -eq 2 ]
    [ "$output" = "pzip: cannot open file '$TMP/missing.txt'" ]
}

@test "expands a directory recursively in sorted order" {
    mkdir -p "$TMP/tree/sub"
    printf 'aa' > "$TMP/tree/a.txt"
    printf 'bb' > "$TMP/tree/sub/b.txt"
    printf 'cc' > "$TMP/tree/.hidden"
    {
        write_run 2 97
        write_run 2 98
    } > "$TMP/expected.z"

    pzip_to_file "$TMP/tree"

    [ "$status" -eq 0 ]
    cmp "$TMP/out.z" "$TMP/expected.z"
}

@test "keeps file arguments before directory entries" {
    printf 'xx' > "$TMP/first.txt"
    mkdir -p "$TMP/tree"
    printf 'aa' > "$TMP/tree/a.txt"
    {
        write_run 2 120
        write_run 2 97
    } > "$TMP/expected.z"

    pzip_to_file "$TMP/first.txt" "$TMP/tree"

    [ "$status" -eq 0 ]
    cmp "$TMP/out.z" "$TMP/expected.z"
}

@test "skips hidden directory entries" {
    mkdir -p "$TMP/tree/.git"
    printf 'aa' > "$TMP/tree/a.txt"
    printf 'cc' > "$TMP/tree/.git/c.txt"
    write_run 2 97 > "$TMP/expected.z"

    pzip_to_file "$TMP/tree"

    [ "$status" -eq 0 ]
    cmp "$TMP/out.z" "$TMP/expected.z"
}

@test "skips symlinks in directories and loops" {
    mkdir -p "$TMP/tree"
    printf 'aa' > "$TMP/tree/a.txt"
    ln -s a.txt "$TMP/tree/link"
    ln -s . "$TMP/tree/loop"
    write_run 2 97 > "$TMP/expected.z"

    pzip_to_file "$TMP/tree"

    [ "$status" -eq 0 ]
    cmp "$TMP/out.z" "$TMP/expected.z"
}

@test "follows an explicit symlink argument" {
    printf 'aa' > "$TMP/target.txt"
    ln -s target.txt "$TMP/link.txt"
    write_run 2 97 > "$TMP/expected.z"

    pzip_to_file "$TMP/link.txt"

    [ "$status" -eq 0 ]
    cmp "$TMP/out.z" "$TMP/expected.z"
}

@test "does not create output when an input is missing" {
    run "$BIN" -o "$TMP/out.z" "$TMP/missing.txt"
    [ "$status" -eq 2 ]
    [ "$output" = "pzip: cannot open file '$TMP/missing.txt'" ]
    [ ! -e "$TMP/out.z" ]
}

@test "rejects a fifo input without blocking" {
    mkfifo "$TMP/fifo"
    run timeout 5 "$BIN" -o "$TMP/out.z" "$TMP/fifo"
    [ "$status" -eq 5 ]
    [ "$output" = "pzip: read failed" ]
    [ ! -e "$TMP/out.z" ]
}

@test "does not include an output file created inside a directory input" {
    mkdir -p "$TMP/tree"
    printf 'aa' > "$TMP/tree/a.bin"
    write_run 2 97 > "$TMP/expected.z"

    run timeout 5 "$BIN" -o "$TMP/tree/zzz.z" "$TMP/tree"

    [ "$status" -eq 0 ]
    cmp "$TMP/tree/zzz.z" "$TMP/expected.z"
}

@test "rejects -o naming an input file" {
    printf 'keep me\n' > "$TMP/in.txt"
    run "$BIN" -o "$TMP/in.txt" "$TMP/in.txt"
    [ "$status" -eq 8 ]
    [ "$output" = "pzip: input and output must differ" ]
    [ "$(cat "$TMP/in.txt")" = "keep me" ]
}

@test "rejects -o naming a file inside a directory input" {
    mkdir -p "$TMP/tree"
    printf 'keep me\n' > "$TMP/tree/a.txt"
    run "$BIN" -o "$TMP/tree/a.txt" "$TMP/tree"
    [ "$status" -eq 8 ]
    [ "$output" = "pzip: input and output must differ" ]
    [ "$(cat "$TMP/tree/a.txt")" = "keep me" ]
}

@test "rejects an unreadable root directory input" {
    if [ "$(id -u)" -eq 0 ]; then
        skip "root can read mode 000 directories"
    fi
    mkdir -p "$TMP/tree"
    printf 'aa' > "$TMP/tree/a.txt"
    chmod 000 "$TMP/tree"
    run timeout 5 "$BIN" -o "$TMP/out.z" "$TMP/tree"
    local rc="$status"
    chmod 755 "$TMP/tree"
    [ "$rc" -eq 5 ]
    [ "$output" = "pzip: read failed" ]
    [ ! -e "$TMP/out.z" ]
}

@test "rejects an unreadable subdirectory input" {
    if [ "$(id -u)" -eq 0 ]; then
        skip "root can read mode 000 directories"
    fi
    mkdir -p "$TMP/tree/sub"
    printf 'aa' > "$TMP/tree/a.txt"
    chmod 000 "$TMP/tree/sub"
    run timeout 5 "$BIN" -o "$TMP/out.z" "$TMP/tree"
    local rc="$status"
    chmod 755 "$TMP/tree/sub"
    [ "$rc" -eq 5 ]
    [ "$output" = "pzip: read failed" ]
    [ ! -e "$TMP/out.z" ]
}

@test "reports an unreadable file inside a directory" {
    if [ "$(id -u)" -eq 0 ]; then
        skip "root can read mode 000 files"
    fi
    mkdir -p "$TMP/tree"
    printf 'aa' > "$TMP/tree/a.txt"
    chmod 000 "$TMP/tree/a.txt"
    run timeout 5 "$BIN" -o "$TMP/out.z" "$TMP/tree"
    local rc="$status"
    chmod 644 "$TMP/tree/a.txt"
    [ "$rc" -eq 2 ]
    [ "$output" = "pzip: cannot open file '$TMP/tree/a.txt'" ]
    [ ! -e "$TMP/out.z" ]
}
