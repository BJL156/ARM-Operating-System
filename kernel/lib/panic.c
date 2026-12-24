#include "panic.h"

#include "irq.h"
#include "kprintf.h"

void panic(const char *msg) {
  (void)irq_save();
  kprintf("PANIC: %s\n", msg);

  while (1) {
    asm volatile("wfe");
  }
}
