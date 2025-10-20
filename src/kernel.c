

/**
 * CPE/CSC 159 - Operating System Pragmatics
 * California State University, Sacramento
 *
 * Kernel Functions (Phase 3 Final - Fixed Build)
 */

#include <spede/flames.h>
#include <spede/stdarg.h>
#include <spede/stdio.h>
#include <spede/string.h>

#include "kernel.h"
#include "vga.h"
#include "trapframe.h"
#include "kproc.h"
#include "scheduler.h"
#include "interrupts.h"
#include "keyboard.h"

#ifndef KERNEL_LOG_LEVEL_DEFAULT
#define KERNEL_LOG_LEVEL_DEFAULT KERNEL_LOG_LEVEL_TRACE
#endif




// -----------------------------------------------------------------------------
// Globals
// -----------------------------------------------------------------------------
proc_t *active_proc = NULL;   // Pointer to currently active process

int kernel_log_level = KERNEL_LOG_LEVEL_DEFAULT;

// -----------------------------------------------------------------------------
// Kernel Initialization
// -----------------------------------------------------------------------------
void kernel_init(void) {
    kernel_log_info("Welcome to %s!", OS_NAME);
    kernel_log_info("Initializing kernel...");
}

// -----------------------------------------------------------------------------
// Logging Functions
// -----------------------------------------------------------------------------
void kernel_log_error(char *msg, ...) {
    if (kernel_log_level < KERNEL_LOG_LEVEL_ERROR) return;
    va_list args;
    va_start(args, msg);
    printf("error: "); vprintf(msg, args); va_end(args); printf("\n");
}

void kernel_log_warn(char *msg, ...) {
    if (kernel_log_level < KERNEL_LOG_LEVEL_WARN) return;
    va_list args;
    va_start(args, msg);
    printf("warn: "); vprintf(msg, args); va_end(args);
    printf("\n");
}

void kernel_log_info(char *msg, ...) {
    if (kernel_log_level < KERNEL_LOG_LEVEL_INFO) return;
    va_list args;
    va_start(args, msg);
    printf("info: "); vprintf(msg, args); va_end(args);
    printf("\n");
}

void kernel_log_debug(char *msg, ...) {
    if (kernel_log_level < KERNEL_LOG_LEVEL_DEBUG) return;
    va_list args;
    va_start(args, msg);
    printf("debug: "); vprintf(msg, args); va_end(args);
    printf("\n");
}

void kernel_log_trace(char *msg, ...) {
    if (kernel_log_level < KERNEL_LOG_LEVEL_TRACE) return;
    va_list args;
    va_start(args, msg);
    printf("trace: "); vprintf(msg, args); va_end(args);
    printf("\n");
}

// -----------------------------------------------------------------------------
// Panic / Break / Exit
// -----------------------------------------------------------------------------
void kernel_panic(char *msg, ...) {
    va_list args;

    va_start(args, msg);

    printf("KERNEL PANIC: ");
    vprintf(msg, args);
    printf("\n");

    vga_set_bg(VGA_COLOR_RED);
    vga_set_fg(VGA_COLOR_WHITE);
    vga_set_xy(0, 0);
    vga_printf("KERNEL PANIC!\n");

    va_end(args);

    kernel_break();
    exit(1);
}

void kernel_break(void) {
    breakpoint();  // SPede intrinsic for triggering GDB break
}

void kernel_exit(void) {
    printf("Exiting %s...\n", OS_NAME);
    vga_set_bg(VGA_COLOR_BLACK);
    vga_set_fg(VGA_COLOR_LIGHT_GREY);
    vga_set_xy(0, 0);
    vga_printf("Exiting %s...\n", OS_NAME);
    exit(0);
}

// -----------------------------------------------------------------------------
// Kernel Config / State Helpers
// -----------------------------------------------------------------------------
int kernel_get_log_level(void) {
    return kernel_log_level;
}

int kernel_set_log_level(log_level_t level) {
    if (level < KERNEL_LOG_LEVEL_NONE)
        kernel_log_level = KERNEL_LOG_LEVEL_NONE;
    else if (level > KERNEL_LOG_LEVEL_ALL)
        kernel_log_level = KERNEL_LOG_LEVEL_ALL;
    else
        kernel_log_level = level;

    kernel_log_info("kernel log level set to %d", kernel_log_level);
    return kernel_log_level;
}

// -----------------------------------------------------------------------------
// Kernel Debug Command Handler
// -----------------------------------------------------------------------------
void kernel_command(char c) {
    switch (c) {
        case 'p': case 'P':
            kernel_panic("CTRL+P triggered panic!");
            break;
        case 'b': case 'B':
            kernel_log_info("CTRL+B breakpoint triggered");
            kernel_break();
            break;
        case 't': case 'T':
            kernel_log_info("CTRL+T - toggle cursor");
            vga_cursor_disable();
            break;
        case 'k': case 'K':
            kernel_log_info("CTRL+K - clear screen");
            vga_clear();
            break;
        default:
            kernel_log_info("Unknown kernel command: %c", c);
            break;
    }
}

// -----------------------------------------------------------------------------
// Context Switching
// -----------------------------------------------------------------------------
void kernel_context_enter(trapframe_t *trapframe) {
    if (active_proc) {
        active_proc->trapframe = trapframe;
    }

    interrupts_irq_handler(trapframe->interrupt);
    scheduler_run();

    if (!active_proc || !active_proc->trapframe) {
        kernel_panic("No active process after scheduling!");
    }

    kernel_context_exit( (unsigned int) active_proc->trapframe );
}

