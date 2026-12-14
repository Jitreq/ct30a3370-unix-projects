#!/usr/bin/env bash

setup()
{
    PROJECT_ROOT="$(cd "$(dirname "$BATS_TEST_FILENAME")/.." && pwd)"
    BIN="${BINARY_PATH:-$PROJECT_ROOT/../build/reverse}"
    TMP="$BATS_TEST_TMPDIR"
}
