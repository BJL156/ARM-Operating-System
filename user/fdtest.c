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
  char buf[8];

  show("close(99)", usys_close(99));
  long fd = usys_open("hello.txt");
  show("open", fd);
  show("read 5", usys_readfd(fd, buf, 5));
  u_puts("data: ");
  usys_write(buf, 5);
  u_puts("\r\n");
  show("write to file fd", usys_writefd(fd, buf, 1));
  show("read stdout fd", usys_readfd(1, buf, 1));
  show("close", usys_close(fd));
  show("close again", usys_close(fd));
  show("read closed", usys_readfd(fd, buf, 1));
  show("open nosuch", usys_open("nosuch"));
  show("open bad ptr", usys_open((const char *)0x1000));

  long opened = 0;
  long err = 0;
  for (int i = 0; i < 32; i++) {
    long r = usys_open("hello.txt");
    if (r < 0) {
      err = r;
      break;
    }
    opened++;
  }
  show("opens before full", opened);
  show("full error", err);

  static char *const bad_argv[] = { "echo", (char *)0x1000, NULL };
  show("spawn bad arg", usys_spawn(bad_argv));

  usys_exit(0);
}
