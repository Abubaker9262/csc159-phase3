

/**
 * CPE/CSC 159 - Operating System Pragmatics
 * California State University, Sacramento
 *
 * Kernel functions
 */
#include <spede/flames.h>
#include <spede/stdarg.h>
#include <spede/stdio.h>
#include <spede/string.h>

#include "kernel.h"
#include "vga.h"

#ifndef KERNEL_LOG_LEVEL_DEFAULT
#define KERNEL_LOG_LEVEL_DEFAULT KERNEL_LOG_LEVEL_TRACE
#endif

int kernel_log_level = KERNEL_LOG_LEVEL_DEFAULT;

void kernel_init(void) {
    kernel_log_info("Welcome to %s!", OS_NAME);
    kernel_log_info("Initializing kernel...");
}

void kernel_log_error(char *msg, ...) {
    if (kernel_log_level < KERNEL_LOG_LEVEL_ERROR) return;
    va_list args; va_start(args, msg);
    printf("error: "); vprintf(msg, args); va_end(args);
    printf("\n");
}

void kernel_log_warn(char *msg, ...) {
    if (kernel_log_level < KERNEL_LOG_LEVEL_WARN) return;
    va_list args; va_start(args, msg);
    printf("warn: "); vprintf(msg, args); va_end(args);
    printf("\n");
}

void kernel_log_info(char *msg, ...) {
    if (kernel_log_level < KERNEL_LOG_LEVEL_INFO) return;
    va_list args; va_start(args, msg);
    printf("info: "); vprintf(msg, args); va_end(args);
    printf("\n");
}

void kernel_log_debug(char *msg, ...) {
    if (kernel_log_level < KERNEL_LOG_LEVEL_DEBUG) return;
    va_list args; va_start(args, msg);
    printf("debug: "); vprintf(msg, args); va_end(args);
    printf("\n");
}

void kernel_log_trace(char *msg, ...) {
    if (kernel_log_level < KERNEL_LOG_LEVEL_TRACE) return;
    va_list args; va_start(args, msg);
    printf("trace: "); vprintf(msg, args); va_end(args);
    printf("\n");
}

void kernel_panic(char *msg, ...) {
    va_list args;
    printf("panic: ");
    va_start(args, msg); vprintf(msg, args); va_end(args);
    printf("\n");

    // VGA panic output
    vga_set_bg(VGA_COLOR_RED);
    vga_set_fg(VGA_COLOR_WHITE);
    vga_set_xy(0, 0);
    vga_printf("KERNEL PANIC: %s\n", msg);

    breakpoint();
    exit(1);
}

int kernel_set_log_level(int level) {
    if (level < KERNEL_LOG_LEVEL_NONE)
        kernel_log_level = KERNEL_LOG_LEVEL_NONE;
    else if (level > KERNEL_LOG_LEVEL_ALL)
        kernel_log_level = KERNEL_LOG_LEVEL_ALL;
    else
        kernel_log_level = level;

    kernel_log_info("kernel log level set to %d", kernel_log_level);
    return kernel_log_level;
}

int kernel_get_log_level(void) {
    return kernel_log_level;
}

void kernel_exit(void) {
    printf("Exiting %s...\n", OS_NAME);
    vga_set_bg(VGA_COLOR_RED);
    vga_set_fg(VGA_COLOR_WHITE);
    vga_set_xy(0, 0);
    vga_printf("%*s", 80, "");
    vga_set_xy(0, 0);
    vga_printf("Exiting %s...\n", OS_NAME);
    exit(0);
}

