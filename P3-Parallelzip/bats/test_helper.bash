#!/usr/bin/env bash

setup()
{
    PROJECT_ROOT="$(cd "$(dirname "$BATS_TEST_FILENAME")/.." && pwd)"
    BIN="${BINARY_PATH:-$PROJECT_ROOT/../build/pzip}"
    BIN_PUNZIP="${PUNZIP_PATH:-$PROJECT_ROOT/../build/punzip}"
    TMP="$BATS_TEST_TMPDIR"
}

# Write one run: a 4-byte little-endian count followed by the byte value.
write_run()
{
    local count=$1
    local code=$2
    local b0=$((count & 255))
    local b1=$(((count >> 8) & 255))
    local b2=$(((count >> 16) & 255))
    local b3=$(((count >> 24) & 255))

    printf '%b' "$(printf '\\%03o\\%03o\\%03o\\%03o\\%03o' "$b0" "$b1" "$b2" "$b3" "$code")"
}

# Run pzip with stdout redirected to a file, since the output is binary.
pzip_to_file()
{
    run bash -c "\"$BIN\" \"\$@\" > \"$TMP/out.z\"" _ "$@"
}

# Run punzip with stdout redirected to a file, since the output is binary.
punzip_to_file()
{
    run bash -c "\"$BIN_PUNZIP\" \"\$@\" > \"$TMP/out.bin\"" _ "$@"
}
