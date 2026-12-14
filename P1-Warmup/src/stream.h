#ifndef STREAM_H
#define STREAM_H

#include <stdio.h>
#include <sys/types.h>

/* Emit lines from a seekable stream in reverse using fixed 64 KiB buffers. */
void reverse_stream(FILE *input, FILE *output, off_t size);

#endif // STREAM_H
