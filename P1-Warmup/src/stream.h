#ifndef STREAM_H
#define STREAM_H

#include <stdio.h>
#include <sys/types.h>

/* Emit lines from a single 64 KiB block in reverse. */
void reverse_stream(FILE *input, FILE *output, off_t size);

#endif // STREAM_H
