#include "ulib.h"

void _start(void) {
  int p[2];
  char buf[64];
  static char *const argv[] = { "hello", NULL };

  usys_pipe(p);
  long pid = usys_spawn_io(argv, 0, p[1]);
  usys_close(p[1]);

  long n;
  while ((n = usys_readfd(p[0], buf, sizeof(buf))) > 0) {
    usys_write("got: ", 5);
    usys_write(buf, n);
  }

  usys_close(p[0]);
  usys_wait(pid);
  usys_exit(0);
}
