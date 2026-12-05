#include "ulib.h"

void _start(void) {
  u_puts("Hi! I was loaded in from the filesystem.\n");
  usys_exit(0);
}
