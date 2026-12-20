# P3-Parallelzip

`pzip` and `punzip` compress and decompress files with run-length encoding, using a pool of worker threads.

```sh
pzip input... [-o output]
punzip input... [-o output]
```

At least one input is required. Output goes to stdout by default. `-o output` writes to a file, and `-o -` means stdout. An input named `-` is a literal filename, not stdin. `--` ends option parsing. Multiple inputs are treated as one continuous byte stream, so a run spanning two files is merged into a single record.

The archive format is a flat sequence of 5-byte records: a native-order 32-bit run count followed by one byte. There is no header, index or checksum, and counts are in host byte order, so archives are not portable across different endianness. Runs longer than `UINT32_MAX` are split into several records.

## How it works

### pzip

`pzip` checks all inputs before opening the output, so a bad input does not leave a truncated output file. It spawns one worker per online CPU, capped at 32 threads, and allocates one job slot per worker. Each slot holds a 64 KiB input buffer and a worst-case 320 KiB encoded buffer (RLE can expand data up to 5x).

The main thread reads input in 64 KiB chunks, copies each into the next ring slot and marks it ready. Workers encode ready slots in parallel with `rle_encode()`. The main thread drains finished chunks strictly in stream order into an `RleWriter`, which merges runs that continue across chunk or file boundaries and buffers the 5-byte records before writing. When the ring is full, the main thread waits for the oldest chunk before reusing it. Reading, merging and writing are single-threaded; only encoding is parallel.

### punzip

`punzip` parses compressed input in chunks aligned to whole 5-byte records (65535 bytes per chunk). When the output is a seekable regular file and not open in append mode, it decodes in parallel:

1. The main thread reads a compressed chunk and runs `rle_count()` to get its decoded size. It tracks a running decoded offset for each chunk and rejects totals that overflow `off_t`.
2. Workers expand their chunk with `rle_decode()` and write directly to the chunk's offset with `pwrite()`, so chunks finish out of order.
3. After draining, the output is truncated with `ftruncate()` to the exact total length, since an out-of-order write can extend the file beyond it.

For stdout, pipes, terminals and `O_APPEND` outputs, `punzip` uses a single-threaded path that decodes chunks in order and writes sequentially. Input validation checks that archives are regular files whose size is a multiple of 5 bytes.

## Files

| File | Purpose |
| --- | --- |
| `src/bin/pzip/main.c` | pzip entry point, input validation, chunk ring, ordered drain and merge |
| `src/bin/punzip/main.c` | punzip entry point, offset tracking, parallel `pwrite` decode, sequential fallback |
| `src/rle.c`, `src/rle.h` | Run encode, run count, decode, and the streaming `RleWriter` that merges boundary runs |
| `src/workers.c`, `src/workers.h` | pthread worker pool over fixed job slots, capped at 32 threads |
| `src/cli.c`, `src/cli.h` | Shared argument parsing for inputs, `-o` and `--` |
| `src/error.c`, `src/error.h` | Error messages and reporting |
| `src/codes.h` | Exit and error codes |
| `bats/pzip.bats`, `bats/punzip.bats`, `bats/roundtrip.bats` | Test suites run by `xmake test` |
