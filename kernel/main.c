#include "file.h"
#include "fs.h"
#include "gic.h"
#include "kheap.h"
#include "kprintf.h"
#include "memmap.h"
#include "mmu.h"
#include "panic.h"
#include "pmm.h"
#include "process.h"
#include "sched.h"
#include "sysreg.h"
#include "timer.h"
#include "uart.h"

#include <stddef.h>
#include <stdint.h>

#define TIMER_IRQ 30

extern char _start[];
extern char __kernel_end[];

void kernel_main(void) {
  kprintf("Hello from ARM Operating System.\n");
  kprintf("Current EL: %lu\n", READ_SYSREG(CurrentEL) >> 2);

  kprintf("Kernel start: %p\n", (void *)_start);
  kprintf("Kernel end:   %p\n", (void *)__kernel_end);
  kprintf("Heap:         %p - %p\n", (void *)HEAP_START, (void *)RAM_END);

  pmm_init((uintptr_t)__kernel_end, HEAP_START);
  kprintf("Free pages:   %lu\n", pmm_free_count());
  kheap_init(HEAP_START, HEAP_SIZE);
  mmu_init();

  extern char fs_image_start[], fs_image_end[];
  if (fs_init(fs_image_start, fs_image_end - fs_image_start) != 0) {
    panic("Kernel: Bad filesystem image.");
  }

  sched_init();
  const FSEntry *sh = fs_entry_lookup("sh");
  if (sh == NULL) {
    panic("Kernel: No 'sh' in the filesystem.");
  }
  const char *sh_argv[] = { "sh" };
  sched_add(process_create(fs_data(sh), sh->size, "sh", 1, sh_argv));

  File *a = file_alloc(FILE_FS, F_READ);
  kprintf("alloc: refs=%d offset=%lu\n", a->refs, (uint64_t)a->offset);

  File *b = file_dup(a);
  kprintf("dup: same=%d refs=%d\n", b == a, a->refs);

  file_close(b);
  kprintf("one close: refs=%d\n", a->refs);

  file_close(a);
  File *c = file_alloc(FILE_CONSOLE, F_WRITE);
  kprintf("reuse: same=%d refs=%d\n", c == a, c->refs);

  file_close(c);
  file_close(NULL);
  kprintf("dup(NULL)=%p\n", (void *)file_dup(NULL));

  gic_init();
  uart_rx_init();
  gic_route_to_cpu0(UART_IRQ);
  gic_enable_irq(UART_IRQ);
  gic_enable_irq(TIMER_IRQ);
  timer_start(timer_freq() / TICK_HZ);
  asm volatile("msr daifclr, #2");

  while (1) {
    sched_reap();
    asm volatile("wfi");
  }
}
