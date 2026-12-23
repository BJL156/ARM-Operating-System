#ifndef SYSCALL_H
#define SYSCALL_H

#include "fs.h"
#include "mem.h"
#include "sched.h"
#include "syscall_abi.h"
#include "task.h"
#include "trap.h"

#include <stdint.h>

void syscall_dispatch(TrapFrame *trap_frame);
void user_fault(TrapFrame *trap_frame, uint64_t esr) __attribute__((noreturn));

#endif
