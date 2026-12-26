#include "syscall.h"

#include "aspace.h"
#include "elf.h"
#include "fs.h"
#include "kprintf.h"
#include "irq.h"
#include "memmap.h"
#include "sched.h"
#include "syscall_abi.h"
#include "sysreg.h"
#include "task.h"
#include "pipe.h"
#include "process.h"
#include "uart.h"

#define MAX_ARGS 8
#define ARG_LEN  64

static File *fd_lookup(long fd) {
  if (fd < 0 || fd >= MAX_FDS) {
    return NULL;
  }

  return sched_current()->fds[fd];
}

static long sys_write(long fd, const char *buf, uint64_t len) {
  File *file = fd_lookup(fd);
  if (file == NULL || !(file->flags & F_WRITE)) {
    return E_BADF;
  }

  if (len > 4096) {
    len = 4096;
  }

  if (!aspace_user_ok(sched_current()->aspace, (uint64_t)buf, len, 0)) {
    kprintf("Syscall: Bad user pointer from %s.\n", sched_current()->name);
    return E_FAULT;
  }

  switch (file->type) {
    case FILE_CONSOLE: {
      for (uint64_t i = 0; i < len; i++) {
        uart_putc(buf[i]);
      }

      return (long)len;
    }
    case FILE_PIPE: {
      return pipe_write(file->pipe, buf, len);
    }
    default: {
      return E_BADF;
    }
  }

  for (uint64_t i = 0; i < len; i++) {
    uart_putc(buf[i]);
  }

  return (long)len;
}

static long sys_read(long fd, char *buf, uint64_t len) {
  File *file = fd_lookup(fd);
  if (file == NULL || !(file->flags & F_READ)) {
    return E_BADF;
  }

  if (len > 4096) {
    len = 4096;
  }

  if (len == 0) {
    return 0;
  }

  if (!aspace_user_ok(sched_current()->aspace, (uint64_t)buf, len, 1)) {
    kprintf("Syscall: Bad user pointer from %s.\n", sched_current()->name);
    return E_FAULT;
  }

  switch (file->type) {
    case FILE_CONSOLE: {
      buf[0] = (char)uart_getc();
      uint64_t n = 1;
      while (n < len) {
        int c = uart_getc_nb();
        if (c < 0) {
          break;
        }
        buf[n++] = (char)c;
      }
      return (long)n;
    }
    case FILE_FS: {
      uint32_t left = file->entry->size - file->offset;
      uint64_t n = len < left ? len : left;
      memcpy(buf, fs_data(file->entry) + file->offset, (size_t)n);
      file->offset += (uint32_t)n;
      return (long)n;
    }
    case FILE_PIPE: {
      return pipe_read(file->pipe, buf, len);
    }
    default: {
      return E_BADF;
    }
  }
}

static long copy_user_str(char *dst, int max, const char *src) {
  ASpace *aspace = sched_current()->aspace;

  for (int i = 0; i < max; i++) {
    if (!aspace_user_ok(aspace, (uint64_t)src + i, 1, 0)) {
      return -1;
    }

    dst[i] = src[i];
    if (dst[i] == '\0') {
      return (long)i;
    }
  }

  return E_2BIG;
}

static long sys_spawn(uint64_t uargv, long in_fd, long out_fd) {
  char args[MAX_ARGS][ARG_LEN];
  const char *argv[MAX_ARGS];
  int argc = 0;
  ASpace *aspace = sched_current()->aspace;

  File *in = fd_lookup(in_fd);
  File *out = fd_lookup(out_fd);

  if (in == NULL || !(in->flags & F_READ) || out == NULL || !(out->flags & F_WRITE)) {
    return E_BADF;
  }

  while (1) {
    uint64_t slot = uargv + (uint64_t)argc * 8;
    if (!aspace_user_ok(aspace, slot, 8, 0)) {
      return E_FAULT;
    }

    uint64_t ptr = *(uint64_t *)slot;
    if (ptr == 0) {
      break;
    }

    if (argc == MAX_ARGS) {
      return E_2BIG;
    }

    long n = copy_user_str(args[argc], ARG_LEN, (const char *)ptr);
    if (n < 0) {
      return n;
    }

    argv[argc] = args[argc];
    argc++;
  }

  if (argc == 0) {
    kprintf("Syscall: empty argv.\n");
    return E_NOENT;
  }

  const FSEntry *entry = fs_entry_lookup(argv[0]);
  if (entry == NULL) {
    return E_NOENT;
  }
  
  if (elf_check(fs_data(entry), entry->size) != 0) {
    return E_NOEXEC;
  }

  Task *task = process_create(fs_data(entry), entry->size, entry->name, argc, argv);
  if (task == NULL) {
    return E_NOMEM;
  }

  task->parent_id = sched_current()->id;

  file_close(task->fds[0]);
  task->fds[0] = file_dup(in);

  file_close(task->fds[1]);
  task->fds[1] = file_dup(out);

  uint64_t id = task->id;
  sched_add(task);

  return (long)id;
}

static long sys_wait(uint64_t pid) {
  Task *me = sched_current();

  long ret = -1;
  uint64_t flags = irq_save();

  Task *task = sched_find(pid);
  if (task != NULL && task->parent_id == me->id && !task->collected) {
    while (task->state != TASK_DEAD) {
      sched_block(task);
    }

    ret = task->exit_code;
    task->collected = 1;
  }

  irq_restore(flags);

  return ret;
}

static long sys_open(const char *uname) {
  char name[FS_NAME_MAX];
  long n = copy_user_str(name, sizeof(name), uname);
  if (n < 0) {
    return n;
  }

  const FSEntry *entry = fs_entry_lookup(name);
  if (entry == NULL) {
    return E_NOENT;
  }

  Task *task = sched_current();
  for (int i = 0; i < MAX_FDS; i++) {
    if (task->fds[i] == NULL) {
      File *file = file_alloc(FILE_FS, F_READ);
      if (file == NULL) {
        return E_NOMEM;
      }

      file->entry = entry;
      task->fds[i] = file;
      return i;
    }
  }

  return E_MFILE;
}

static long sys_close(long fd) {
  File *file = fd_lookup(fd);
  if (file == NULL) {
    return E_BADF;
  }

  file_close(file);
  sched_current()->fds[fd] = NULL;

  return 0;
}

static long sys_readdir(uint64_t index, DirEnt *out) {
  if (!aspace_user_ok(sched_current()->aspace, (uint64_t)out, sizeof(*out), 1)) {
    return E_FAULT;
  }

  if (index >= fs_count()) {
    return E_NOENT;
  }

  const FSEntry *entry = fs_entry_at((uint32_t)index);
  memcpy(out->name, entry->name, FS_NAME_MAX);
  out->size = entry->size;

  return 0;
}

static long sys_pipe(int *ufds) {
  if (!aspace_user_ok(sched_current()->aspace, (uint64_t)ufds, 2 * sizeof(int), 1)) {
    return E_FAULT;
  }

  Task *task = sched_current();
  int a = -1;
  int b = -1;

  for (int i = 0; i < MAX_FDS; i++) {
    if (task->fds[i] == NULL) {
      if (a == -1) {
        a = i;
      } else if (b == -1) {
        b = i;
        break;
      }
    }
  }

  if (a == -1 || b == -1) {
    return E_MFILE;
  }

  File *read;
  File *write;
 
  if (pipe_alloc(&read, &write) != 0) {
    return E_NOMEM;
  }

  task->fds[a] = read;
  task->fds[b] = write;

  ufds[0] = a;
  ufds[1] = b;

  return 0;
}

void syscall_dispatch(TrapFrame *trap_frame) {
  uint64_t a0 = trap_frame->x[0];
  uint64_t a1 = trap_frame->x[1];
  uint64_t a2 = trap_frame->x[2];
  long ret = -1;

  switch (trap_frame->x[8]) {
    case SYS_WRITE: {
      ret = sys_write((long)a0, (const char *)a1, a2);
      break;
    }
    case SYS_SLEEP: {
      task_sleep_ms(a0);
      ret = 0;
      break;
    }
    case SYS_EXIT: {
      sched_current()->exit_code = (int)(a0 & 0xFF);
      kprintf("%s: exit(%ld)\n", sched_current()->name, (long)a0);
      task_exit();
    }
    case SYS_GETPID: {
      ret = (long)sched_current()->id;
      break;
    }
    case SYS_READ: {
      ret = sys_read((long)a0, (char *)a1, a2);
      break;
    }
    case SYS_SPAWN: {
      ret = sys_spawn(a0, (long)a1, (long)a2);
      break;
    }
    case SYS_WAIT: {
      ret = sys_wait(a0);
      break;
    }
    case SYS_OPEN: {
      ret = sys_open((const char *)a0);
      break;
    }
    case SYS_CLOSE: {
      ret = sys_close((long)a0);
      break;
    }
    case SYS_READDIR: {
      ret = sys_readdir(a0, (DirEnt *)a1);
      break;
    }
    case SYS_PIPE: {
      ret = sys_pipe((int *)a0);
      break;
    }
    default: {
      kprintf("Syscall: Unknown number %lu from %s.\n", trap_frame->x[8], sched_current()->name);
      break;
    }
  }

  trap_frame->x[0] = (uint64_t)ret;
}

void user_fault(TrapFrame *trap_frame, uint64_t esr) {
  kprintf("User fault in %s: class 0x%lx, ESR 0x%lx\n", sched_current()->name, (esr >> 26) & 0x3F, esr);
  kprintf("  ELR 0x%lx, FAR 0x%lx\n", trap_frame->elr, READ_SYSREG(far_el1));

  sched_current()->exit_code = 139;
  task_exit();
}
