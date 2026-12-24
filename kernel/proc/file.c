#include "file.h"
#include "irq.h"
#include "kheap.h"
#include "kprintf.h"
#include "mem.h"
#include "panic.h"
#include "pipe.h"

File *file_alloc(enum FileType type, int flags) {
  File *file = kmalloc(sizeof(File));
  if (file == NULL) {
    kprintf("File: Failed to allocate file.\n");
    return NULL;
  }

  memset(file, 0, sizeof(*file));
  file->type = type;
  file->flags = flags;
  file->refs = 1;

  return file;
}

File *file_dup(File *file) {
  if (file == NULL) {
    return NULL;
  }

  uint64_t flags = irq_save();
  file->refs++;
  irq_restore(flags);

  return file;
}

void file_close(File *file) {
  if (file == NULL) {
    return;
  }

  uint64_t flags = irq_save();
  if (file->refs <= 0) {
    irq_restore(flags);
    panic("File: Already closed.");
  }

  int left = --file->refs;
  irq_restore(flags);

  if (left == 0) {
    if (file->type == FILE_PIPE && file->pipe != NULL) {
      pipe_close_end(file->pipe, file->flags);
    }

    kfree(file);
  }
}
