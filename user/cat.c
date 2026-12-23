#include "ulib.h"

void _start(long argc, char **argv) {
  if (argc < 2) {
    u_puts("Usage: cat <file>\r\n");
    usys_exit(1);
  }

  long status = 0;
  for (long i = 1; i < argc; i++) {
    long fd = usys_open(argv[i]);
    if (fd < 0) {
      u_puts("Can't open file: ");
      u_puts(argv[i]);
      u_puts("\r\n");

      status = 1;

      continue;
    }

    char buf[128];
    long n;
    while ((n = usys_readfd(fd, buf, sizeof(buf))) > 0) {
      usys_write(buf, (size_t)n);
    }

    usys_close(fd);
  }

  usys_exit(status);
}
