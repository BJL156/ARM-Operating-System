#ifndef FILE_H
#define FILE_H

#include "fs_format.h"

#include <stdint.h>

struct Pipe;

enum FileType {
  FILE_NONE,
  FILE_CONSOLE,
  FILE_FS,
  FILE_PIPE,
};

#define F_READ  1
#define F_WRITE 2

typedef struct {
  enum FileType type;
  int flags;
  int refs;
  const FSEntry *entry;
  uint32_t offset;
  struct Pipe *pipe;
} File;

File *file_alloc(enum FileType type, int flags);
File *file_dup(File *file);
void file_close(File *file);

#endif
