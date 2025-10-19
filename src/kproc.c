/**
 * CPE/CSC 159 - Operating System Pragmatics
 * California State University, Sacramento
 *
 * Kernel Process Handling (Final Version - Phase 3)
 */

#include <spede/stdio.h>
#include <spede/string.h>
#include <spede/machine/proc_reg.h>

#include "kernel.h"
#include "trapframe.h"
#include "kproc.h"
#include "scheduler.h"
#include "timer.h"
#include "queue.h"
#include "vga.h"

// Process metadata
int next_pid;
queue_t proc_allocator;
proc_t proc_table[PROC_MAX];
unsigned char proc_stack[PROC_MAX][PROC_STACK_SIZE];

// --- PID/PTR conversions ---

proc_t *pid_to_proc(int pid) {
    for (int i = 0; i < PROC_MAX; i++) {
        if (proc_table[i].pid == pid && proc_table[i].state != STATE_NONE) {
            return &proc_table[i];
        }
    }
    return NULL;
}

int proc_to_entry(proc_t *proc) {
    if (!proc || proc < proc_table || proc >= proc_table + PROC_MAX) return -1;
    return proc - proc_table;
}

proc_t *entry_to_proc(int entry) {
    if (entry < 0 || entry >= PROC_MAX) return NULL;
    return &proc_table[entry];
}

// --- Process Creation/Destruction ---

int kproc_create(void *proc_ptr, char *proc_name, proc_type_t proc_type) {
    int entry;
    if (queue_out(&proc_allocator, &entry) != 0) {
        kernel_log_error("kproc: allocator full - cannot create %s", proc_name);
        return -1;
    }

    proc_t *proc = &proc_table[entry];
    memset(proc, 0, sizeof(proc_t));

    proc->pid = next_pid++;
    proc->state = (proc->pid == 0) ? STATE_IDLE : STATE_READY;
    proc->type = proc_type;
    proc->start_time = timer_get_ticks();
    strncpy(proc->name, proc_name, PROC_NAME_LEN - 1);

    proc->stack = proc_stack[entry];
    proc->trapframe = (trapframe_t *)(proc->stack + PROC_STACK_SIZE - sizeof(trapframe_t));
    memset(proc->trapframe, 0, sizeof(trapframe_t));

    proc->trapframe->eip = (unsigned int)proc_ptr;
    proc->trapframe->eflags = EF_DEFAULT_VALUE | EF_INTR;
    proc->trapframe->cs = get_cs();
    proc->trapframe->ds = get_ds();
    proc->trapframe->es = get_es();
    proc->trapframe->fs = get_fs();
    proc->trapframe->gs = get_gs();

    if (proc->pid != 0) scheduler_add(proc);

    kernel_log_info("Created process %s (pid=%d, entry=%d)", proc->name, proc->pid, entry);
    return proc->pid;
}

int kproc_destroy(proc_t *proc) {
    if (!proc || proc->pid == 0) return -1;
    int entry = proc_to_entry(proc);
    if (entry < 0) return -1;

    scheduler_remove(proc);
    memset(proc_stack[entry], 0, PROC_STACK_SIZE);
    memset(proc, 0, sizeof(proc_t));
    proc->state = STATE_NONE;
    queue_in(&proc_allocator, entry);

    kernel_log_info("Destroyed process (entry=%d)", entry);
    return 0;
}

// --- Core Processes ---

void kproc_idle(void) {
    while (1) {
        asm("sti");
        asm("hlt");
    }
}

void kproc_test(void) {
    while (1);
}

int kproc_count(void) {
    int count = 0;
    for (int i = 0; i < PROC_MAX; i++) {
        if (proc_table[i].state != STATE_NONE) count++;
    }
    return count;
}

void kproc_init(void) {
    kernel_log_info("Initializing process management");

    queue_init(&proc_allocator);
    next_pid = 0;

    for (int i = 0; i < PROC_MAX; i++) {
        memset(&proc_table[i], 0, sizeof(proc_t));
        proc_table[i].state = STATE_NONE;
        queue_in(&proc_allocator, i);
    }

    int idle_pid = kproc_create(kproc_idle, "idle", PROC_TYPE_KERNEL);
    if (idle_pid != 0) kernel_panic("Idle process must be PID 0");

    proc_t *idle = pid_to_proc(0);
    if (idle) idle->state = STATE_IDLE;

    kernel_log_info("Active processes: %d", kproc_count());
}

