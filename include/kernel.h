/**
 * CPE/CSC 159 - Operating System Pragmatics
 * California State University, Sacramento
 *
 * Kernel Functions and Helpers
 */
#ifndef KERNEL_H
#define KERNEL_H

#include <spede/machine/asmacros.h>

#define KSTACK_SIZE 16384      // Kernel stack size (16KB)
#define KCODE_SEG   0x08       // Kernel code segment
#define KDATA_SEG   0x10       // Kernel data segment

#ifndef ASSEMBLER

#include "trapframe.h"
#include "kproc.h"

#ifndef OS_NAME
#define OS_NAME "MyOS"
#endif

#define KERNEL_LOG_LEVEL_DEFAULT KERNEL_LOG_LEVEL_INFO

// Kernel log levels
typedef enum log_level {
    KERNEL_LOG_LEVEL_NONE,
    KERNEL_LOG_LEVEL_ERROR,
    KERNEL_LOG_LEVEL_WARN,
    KERNEL_LOG_LEVEL_INFO,
    KERNEL_LOG_LEVEL_DEBUG,
    KERNEL_LOG_LEVEL_TRACE,
    KERNEL_LOG_LEVEL_ALL
} log_level_t;

// Global pointer to the currently active process
extern proc_t *active_proc;

/* --- Initialization --- */
void kernel_init(void);

/* --- Logging --- */
void kernel_log_error(char *msg, ...);
void kernel_log_warn(char *msg, ...);
void kernel_log_info(char *msg, ...);
void kernel_log_debug(char *msg, ...);
void kernel_log_trace(char *msg, ...);

/* --- Panic / Exit --- */
void kernel_panic(char *msg, ...);
void kernel_exit(void);

/* --- Debugging --- */
int kernel_get_log_level(void);
int kernel_set_log_level(log_level_t level);
void kernel_command(char c);
void kernel_break(void);

/* --- Context Switching --- */
void kernel_context_enter(trapframe_t *trapframe);
extern void kernel_context_exit(unsigned int trapframe_ptr);

#endif // ASSEMBLER
#endif // KERNEL_H

