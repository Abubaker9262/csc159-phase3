

#include "interrupts.h"
#include "kernel.h"
#include "keyboard.h"
#include "timer.h"
#include "tty.h"
#include "vga.h"
#include "test.h"

int main(void) {
    // Always initialize the kernel
    kernel_init();

kernel_log_info("Initial log level: %d", kernel_get_log_level());


    // Initialize interrupts
    interrupts_init();

    // Initialize timers
    timer_init();

    // Initialize the TTY
    tty_init();

    // Initialize the VGA driver
    vga_init();

    // Initialize the keyboard driver
    keyboard_init();

    // Test initialization
    test_init();

 // Show current log level in terminal
    kernel_log_info("Current log level = %d", kernel_get_log_level());


    // Print a welcome message and test instructions
    vga_printf("Welcome to %s!\n", OS_NAME);
    vga_puts("Test keys:\n");
    vga_puts(" - Press ESC three times to exit\n");
    vga_puts(" - CTRL + + to increase log level\n");
    vga_puts(" - CTRL + - to decrease log level\n");
    vga_puts(" - Try typing to see VGA output\n");

    // ✅ Log info and trace level startup messages (host console only)
    kernel_log_info("Starting keyboard test...");
    kernel_log_trace("Initial log level: %d", kernel_get_log_level());

    // Wait for a key to be pressed
    keyboard_getc();

    // Clear the screen
    vga_clear();

    // Enable interrupts
    interrupts_enable();

    // Main loop to read and print keys
    while (1) {
        char c = keyboard_getc();
        vga_putc(c);
    }

kernel_log_info("Current log level = %d", kernel_get_log_level());

    return 0; // Should never get here
}

