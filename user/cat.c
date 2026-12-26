#include "ulib.h"

static void copy_fd(long fd) {
  char buf[128];
  long n;
  while ((n = usys_readfd(fd, buf, sizeof(buf))) > 0) {
    usys_write(buf, (size_t)n);
  }
}

static inline void u_eputs(const char *s) {
  usys_writefd(2, s, u_strlen(s));
}

void _start(long argc, char **argv) {
  if (argc < 2) {
    copy_fd(0);
    usys_exit(0);
  }

  long status = 0;
  for (long i = 1; i < argc; i++) {
    long fd = usys_open(argv[i]);
    if (fd < 0) {
      u_eputs("Can't open file: ");
      u_eputs(argv[i]);
      u_eputs("\r\n");

      status = 1;

      continue;
    }

    copy_fd(fd);

    usys_close(fd);
  }

  usys_exit(status);
}
