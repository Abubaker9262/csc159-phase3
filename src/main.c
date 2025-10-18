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

int main(void) {
    /* --- Initialization sequence --- */
    kernel_init();          // initialize kernel structures and defaults

    // ✅ Set log level to reduce spam (TRACE is too verbose)
    // Options: NONE, ERROR, WARN, INFO, DEBUG, TRACE, ALL
    kernel_set_log_level(KERNEL_LOG_LEVEL_INFO);

    interrupts_init();      // set up interrupt descriptors
    timer_init();           // initialize timer subsystem
    tty_init();             // initialize virtual TTY driver
    vga_init();             // initialize VGA hardware driver
    keyboard_init();        // initialize keyboard driver
    test_init();            // initialize any test routines

    /* --- Welcome messages --- */
    vga_printf("Welcome to %s!\n", OS_NAME);
    vga_puts("Press a key to continue...\n");
    vga_puts("Test keys:\n");
    vga_puts(" - Press ESC three times to exit\n");
    vga_puts(" - CTRL + + to increase log level\n");
    vga_puts(" - CTRL + - to decrease log level\n");
    vga_puts(" - Try typing to see VGA output\n");

    /* Wait for user input before continuing */
    keyboard_getc();

    /* Clear screen before starting kernel loop */
    vga_clear();

    /* Enable interrupts globally */
    interrupts_enable();

    /* --- Main kernel loop --- */
    while (1) {
 
 char c = keyboard_getc();  // blocks until key
        vga_putc(c);               // print it to screen
       // Idle loop — the system now runs via interrupts
        // System processes timer + keyboard interrupts in background
    }

    /* Should never reach this point */
    return 0;
}

