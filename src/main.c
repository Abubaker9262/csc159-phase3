#include "interrupts.h"
#include "kernel.h"
#include "keyboard.h"
#include "timer.h"
#include "tty.h"
#include "tty.h"
#include "vga.h"
#include "test.h"
#include "kproc.h"
#include "scheduler.h"

// Dummy test processes
void proc_A(void) {
    while (1) {
        tty_write("A\n");
        for (volatile int i = 0; i < 8000000; i++);
    }
}

void proc_B(void) {
    while (1) {
        tty_write("B\n");
        for (volatile int i = 0; i < 8000000; i++);
    }
}

int main(void) {
    kernel_init();
    kernel_set_log_level(KERNEL_LOG_LEVEL_INFO);

    interrupts_init();
    timer_init();
    tty_init();
    vga_init();
    keyboard_init();

    scheduler_init();       // Must come before kproc_create
    kproc_init();           // Creates idle process (PID 0)
    test_init();

    vga_clear();
    vga_printf("Welcome to %s!\n", OS_NAME);
    vga_puts("System initialized. Starting multitasking...\n");
    vga_puts("Press ESC 3x to exit.\n");

    // Create two dummy test processes
    kproc_create(proc_A, "ProcA", PROC_TYPE_KERNEL);
    kproc_create(proc_B, "ProcB", PROC_TYPE_KERNEL);

    interrupts_enable ();

    while (1) {
        asm("sti");
    asm("hlt");
    }

    return 0;
}
