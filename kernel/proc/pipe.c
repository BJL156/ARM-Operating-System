#include "pipe.h"
#include "irq.h"
#include "kheap.h"
#include "sched.h"
#include "syscall_abi.h"

int pipe_alloc(File **read_end, File **write_end) {
  Pipe *pipe = kmalloc(sizeof(Pipe));
  File *read = file_alloc(FILE_PIPE, F_READ);
  File *write = file_alloc(FILE_PIPE, F_WRITE);

  if (pipe == NULL || read == NULL || write == NULL) {
    kfree(pipe);

    file_close(read);
    file_close(write);

    return -1;
  }

  pipe->head = 0;
  pipe->count = 0;
  pipe->readers = 1;
  pipe->writers = 1;

  read->pipe = pipe;
  write->pipe = pipe;

  *read_end = read;
  *write_end = write;

  return 0;
}

void pipe_close_end(Pipe *pipe, int flags) {
  uint64_t irq = irq_save();

  if (flags & F_READ) {
    pipe->readers--;
  }

  if (flags & F_WRITE) {
    pipe->writers--;
  }

  if (pipe->readers == 0 && pipe->writers == 0) {
    kfree(pipe);
  } else {
    sched_wake(&pipe->readers);
    sched_wake(&pipe->writers);
  }

  irq_restore(irq);
}

long pipe_read(Pipe *pipe, char *buf, uint64_t len) {
  if (len == 0) {
    return 0;
  }

  uint64_t flags = irq_save();

  while (pipe->count == 0 && pipe->writers > 0) {
    sched_block(&pipe->readers);
  }

  uint64_t n = 0;
  while (n < len && pipe->count > 0) {
    buf[n++] = pipe->data[pipe->head];
    pipe->head = (pipe->head + 1) % PIPE_SIZE;
    pipe->count--;
  }

  sched_wake(&pipe->writers);
  irq_restore(flags);

  return (long)n;
}

long pipe_write(Pipe *pipe, const char *buf, uint64_t len) {
  uint64_t flags = irq_save();

  uint64_t written = 0;
  while (written < len) {
    while (pipe->count == PIPE_SIZE && pipe->readers > 0) {
      sched_wake(&pipe->readers);
      sched_block(&pipe->writers);
    }

    if (pipe->readers == 0) {
      break;
    }

    pipe->data[(pipe->head + pipe->count) % PIPE_SIZE] = buf[written++];
    pipe->count++;
  }

  sched_wake(&pipe->readers);
  irq_restore(flags);

  if (written == 0 && len > 0) {
    return E_PIPE;
  }

  return (long)written;
}
