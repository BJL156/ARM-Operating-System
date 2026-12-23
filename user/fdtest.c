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

  long last = 0;
  for (int i = 0; i < 10; i++) {
    last = usys_open("hello.txt");
  }
  show("10th open", last);

  usys_exit(0);
}
