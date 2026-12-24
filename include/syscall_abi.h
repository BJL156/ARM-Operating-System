#ifndef SYSCALL_ABI_H
#define SYSCALL_ABI_H

#include "fs_format.h"

#define SYS_WRITE   1
#define SYS_SLEEP   2
#define SYS_EXIT    3
#define SYS_GETPID  4
#define SYS_READ    5
#define SYS_SPAWN   6
#define SYS_WAIT    7
#define SYS_OPEN    8
#define SYS_CLOSE   9
#define SYS_READDIR 10
#define SYS_PIPE    11

#define E_FAULT  (-1)
#define E_NOENT  (-2)
#define E_2BIG   (-3)
#define E_NOMEM  (-4)
#define E_NOEXEC (-5)
#define E_BADF   (-6)
#define E_MFILE  (-7)
#define E_PIPE   (-8)

typedef struct {
  char name[FS_NAME_MAX];
  unsigned int size;
} DirEnt;

#endif
