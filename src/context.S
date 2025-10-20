/**
 * CPE/CSC 159 - Operating System Pragmatics
 * California State University, Sacramento
 *
 * Context Switch Assembly (Phase 3)
 */

#include <spede/machine/asmacros.h>
#include "kernel.h"
#include "interrupts.h"

#define KDATA_SEG   0x10          // Kernel data segment (flat)

.comm kstack, KSTACK_SIZE, 1      // Allocate kernel stack
.text

// -----------------------------------------------------------------------------
// Keyboard ISR Entry (IRQ 1)
ENTRY(isr_entry_keyboard)
    pushl $IRQ_KEYBOARD
    jmp kernel_enter

// -----------------------------------------------------------------------------
// Timer ISR Entry (IRQ 0)
ENTRY(isr_entry_timer)
    pushl $IRQ_TIMER
    jmp kernel_enter

// -----------------------------------------------------------------------------
// System Call Entry (future use)
ENTRY(isr_entry_syscall)
    pushl $0x80
    jmp kernel_enter

// -----------------------------------------------------------------------------
// Kernel Entry Point
//  - Saves registers
//  - Switches to kernel stack
//  - Calls kernel_context_enter()
// -----------------------------------------------------------------------------
kernel_enter:
    pusha                       // Save general-purpose registers
    pushl %ds
    pushl %es
    pushl %fs
    pushl %gs

    movl %esp, %edx             // Save old stack pointer (trapframe pointer)

    cld                         // Clear direction flag (important before C code)

    movw $(KDATA_SEG), %ax      // Load kernel segment into segment registers
    movw %ax, %ds
    movw %ax, %es

    leal kstack + KSTACK_SIZE, %esp  // Switch to top of kernel stack
    pushl %edx                  // Save trapframe pointer for kernel
    call CNAME(kernel_context_enter) // Enter kernel context

// -----------------------------------------------------------------------------
// Kernel Exit Point
//  - Restores registers
//  - Returns to previous process
// -----------------------------------------------------------------------------
ENTRY(kernel_context_exit)
    movl 4(%esp), %esp          // Restore process stack pointer

    popl %gs
    popl %fs
    popl %es
    popl %ds
    popa

    addl $4, %esp               // Skip pushed IRQ number
    iret                        // Return from interrupt

