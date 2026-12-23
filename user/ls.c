#include "ulib.h"

void _start(void) {
  DirEnt dirent;
  for (long i = 0; usys_readdir(i, &dirent) == 0; i++) {
    u_puts(dirent.name);
    u_puts(" ");
    u_putnum(dirent.size);
    u_puts("\r\n");
  }

  usys_exit(0);
}
