#include "pipe.h"
#include "irq.h"
#include "kheap.h"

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

  int unused = pipe->readers == 0 && pipe->writers == 0;

  irq_restore(irq);

  if (unused) {
    kfree(pipe);
  }
}
