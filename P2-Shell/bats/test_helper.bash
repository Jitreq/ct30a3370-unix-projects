#!/usr/bin/env bash

setup()
{
    PROJECT_ROOT="$(cd "$(dirname "$BATS_TEST_FILENAME")/.." && pwd)"
    BIN="${BINARY_PATH:-$PROJECT_ROOT/../build/wish}"
    TMP="$BATS_TEST_TMPDIR"
}

# Write a one-line shell script and make it executable.
make_script()
{
    printf '#!/bin/sh\n%s\n' "$2" > "$1"
    chmod +x "$1"
}
