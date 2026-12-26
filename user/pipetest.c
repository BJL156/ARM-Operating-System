#include "ulib.h"

static void show(const char *label, long v) {
  u_puts(label);
  u_puts(": ");
  if (v < 0) {
    u_puts("-");
    v = -v;
  }
  u_putnum((unsigned long)v);
  u_puts("\r\n");
}

void _start(void) {
  int p[2];
  char buf[8];

  show("pipe", usys_pipe(p));
  show("write", usys_writefd(p[1], "hi", 2));
  show("read", usys_readfd(p[0], buf, sizeof(buf)));
  show("close write", usys_close(p[1]));
  show("read eof", usys_readfd(p[0], buf, sizeof(buf)));
  show("close read", usys_close(p[0]));

  show("pipe", usys_pipe(p));
  usys_close(p[0]);
  show("write no reader", usys_writefd(p[1], "x", 1));
  show("bad ptr", usys_pipe((int *)0x1000));

  usys_exit(0);
}
