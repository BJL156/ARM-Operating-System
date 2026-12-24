#ifndef PIPE_H
#define PIPE_H

#include "file.h"

#include <stdint.h>

#define PIPE_SIZE 512

typedef struct Pipe {
  char data[PIPE_SIZE];
  uint32_t head;
  uint32_t count;
  int readers;
  int writers;
} Pipe;

int pipe_alloc(File **read_end, File **write_end);
void pipe_close_end(Pipe *pipe, int flags);

long pipe_read(Pipe *pipe, char *buf, uint64_t len);
long pipe_write(Pipe *pipe, const char *buf, uint64_t len);

#endif
