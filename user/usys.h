#ifndef USYS_H
#define USYS_H

#include <stddef.h>

#include "syscall_abi.h"

#define USER_INLINE static inline __attribute__((always_inline))

USER_INLINE long usys_call3(long n, long a, long b, long c) {
  register long x8 asm("x8") = n;
  register long x0 asm("x0") = a;
  register long x1 asm("x1") = b;
  register long x2 asm("x2") = c;
  
  asm volatile("svc #0" : "+r"(x0) : "r"(x8), "r"(x1), "r"(x2) : "memory");
  
  return x0;
}

USER_INLINE long usys_readfd(long fd, char *buf, size_t len) {
  return usys_call3(SYS_READ, fd, (long)buf, (long)len);
}

USER_INLINE long usys_writefd(long fd, const char *buf, size_t len) {
  return usys_call3(SYS_WRITE, fd, (long)buf, (long)len);
}

USER_INLINE long usys_write(const char *buf, size_t len) {
  return usys_writefd(1, buf, len);
}

USER_INLINE long usys_sleep(long ms) {
  return usys_call3(SYS_SLEEP, ms, 0, 0);
}

USER_INLINE void usys_exit(long code) {
  usys_call3(SYS_EXIT, code, 0, 0);
  
  while (1) {

  }
}

USER_INLINE long usys_getpid(void) {
  return usys_call3(SYS_GETPID, 0, 0, 0);
}

USER_INLINE long usys_read(char *buf, size_t len) {
  return usys_readfd(0, buf, len);
}

USER_INLINE long usys_spawn_io(char *const *argv, long in_fd, long out_fd) {
  return usys_call3(SYS_SPAWN, (long)argv, in_fd, out_fd);
}

USER_INLINE long usys_spawn(char *const *argv) {
  return usys_spawn_io(argv, 0, 1);
}

USER_INLINE long usys_wait(long pid) {
  return usys_call3(SYS_WAIT, pid, 0, 0);
}

USER_INLINE long usys_open(const char *name) {
  return usys_call3(SYS_OPEN, (long)name, 0, 0);
}

USER_INLINE long usys_close(long fd) {
  return usys_call3(SYS_CLOSE, fd, 0, 0);
}

USER_INLINE long usys_readdir(long index, DirEnt *out) {
  return usys_call3(SYS_READDIR, index, (long)out, 0);
}

USER_INLINE long usys_pipe(int *fds) {
  return usys_call3(SYS_PIPE, (long)fds, 0, 0);
}

#endif
