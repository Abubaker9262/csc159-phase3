/**
 * CPE/CSC 159 - Operating System Pragmatics
 * California State University, Sacramento
 *
 * Kernel Entry Point
 */

#include "interrupts.h"
#include "kernel.h"
#include "keyboard.h"
#include "timer.h"
#include "tty.h"
#include "vga.h"
#include "test.h"
#include "kproc.h"
#include "scheduler.h"

int main(void) {
    /* --- Initialization sequence --- */
    kernel_init();          // initialize kernel structures and defaults

    // ✅ Set log level (adjust as needed)
    kernel_set_log_level(KERNEL_LOG_LEVEL_INFO);

    interrupts_init();      // set up interrupt descriptors
    timer_init();           // initialize timer subsystem
    tty_init();             // initialize virtual TTY driver
    vga_init();             // initialize VGA hardware driver
    keyboard_init();        // initialize keyboard driver
    scheduler_init();       // initialize scheduler system
    kproc_init();           // initialize kernel process table
    test_init();            // initialize test routines (optional)

    /* --- Welcome message --- */
    vga_clear();
    vga_printf("Welcome to %s!\n", OS_NAME);
    vga_puts("System initialized. Starting multitasking...\n");
    vga_puts("Press ESC 3x to exit.\n");

    /* --- Enable interrupts globally --- */
    interrupts_enable();

    /* --- Main kernel loop --- */
    while (1) {
        scheduler_run(); // perform scheduling
        // CPU will switch to active process via trapframe/context switch
    }

    return 0; // should never reach
}

