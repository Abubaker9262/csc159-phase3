/**
 * CPE/CSC 159 - Operating System Pragmatics
 * California State University, Sacramento
 *
 * Trapframe Structure — CPU register state at interrupt time
 */
#ifndef TRAPFRAME_H
#define TRAPFRAME_H

#ifndef ASSEMBLER

// 16-bit segment register type
typedef unsigned short seg_type_t;

/**
 * Represents the CPU register state at the time of a trap or interrupt.
 * This structure must match the layout expected in `context.S` for correct
 * stack handling during context switches.
 */
typedef struct trapframe_t {
    // Segment registers (each followed by 16-bit padding)
    seg_type_t gs;     seg_type_t _notgs;
    seg_type_t fs;     seg_type_t _notfs;
    seg_type_t es;     seg_type_t _notes;
    seg_type_t ds;     seg_type_t _notds;

    // General-purpose registers (pushed by pusha)
    unsigned int edi;
    unsigned int esi;
    unsigned int ebp;
    unsigned int esp;  // skipped by popa
    unsigned int ebx;
    unsigned int edx;
    unsigned int ecx;
    unsigned int eax;

    // Interrupt number (pushed manually in context.S)
    unsigned int interrupt;

    // Instruction pointer, code segment, and flags (pushed automatically by CPU)
    unsigned int eip;
    unsigned int cs;
    unsigned int eflags;
} trapframe_t;

#endif  // ASSEMBLER
#endif  // TRAPFRAME_H

