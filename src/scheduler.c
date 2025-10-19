
/**
 * CPE/CSC 159 - Operating System Pragmatics
 * California State University, Sacramento
 *
 * Kernel Process Scheduler (Phase 3)
 */

#include <spede/string.h>
#include <spede/stdio.h>
#include <spede/time.h>
#include <spede/machine/proc_reg.h>

#include "kernel.h"
#include "kproc.h"
#include "scheduler.h"
#include "timer.h"
#include "queue.h"

// Run queue for scheduled processes
queue_t run_queue;

// Currently active process
extern proc_t *active_proc;


/**
 * Scheduler timer callback (called every tick)
 */
void scheduler_timer(void) {
    if (!active_proc) {
        kernel_log_warn("scheduler_timer: active_proc is NULL");
        return;
    }

    active_proc->cpu_time++;
    active_proc->run_time++;
}

/**
 * Scheduler logic: switches processes when needed
 */
void scheduler_run(void) {
    // Check if current process has exceeded time slice
    if (active_proc && active_proc->cpu_time >= PROC_TIMESLICE) {
        active_proc->cpu_time = 0;

        if (active_proc->pid != 0) {
            active_proc->state = STATE_READY;
            scheduler_add(active_proc);
        }

        active_proc = NULL;
    }

    // Select next process if none running
    if (!active_proc) {
        int next_entry = -1;
        if (queue_out(&run_queue, &next_entry) == 0) {
            active_proc = entry_to_proc(next_entry);
        } else {
            active_proc = entry_to_proc(0); // Fallback to idle
        }
    }

    if (!active_proc) {
        kernel_panic("scheduler_run: no active process selected!");
    }

    active_proc->state = STATE_RUNNING;
}

/**
 * Add process to run queue
 */
void scheduler_add(proc_t *proc) {
    if (!proc || proc->pid == 0) return; // Never add idle

    int entry = proc_to_entry(proc);
    if (entry < 0) return;

    if (queue_is_full(&run_queue)) {
        kernel_log_warn("scheduler_add: run queue full");
        return;
    }

    queue_in(&run_queue, entry);
    proc->state = STATE_READY;
}

/**
 * Remove process from run queue or active
 */
void scheduler_remove(proc_t *proc) {
    if (!proc) return;

    int temp, size = run_queue.size;
    queue_t temp_queue;
    queue_init(&temp_queue);

    for (int i = 0; i < size; i++) {
        if (queue_out(&run_queue, &temp) == 0) {
            if (entry_to_proc(temp) != proc) {
                queue_in(&temp_queue, temp);
            }
        }
    }

    run_queue = temp_queue;

    if (active_proc == proc) {
        active_proc = NULL;
    }

    proc->state = STATE_NONE;
}

/**
 * Scheduler setup on boot
 */
void scheduler_init(void) {
    kernel_log_info("Initializing scheduler");

    queue_init(&run_queue);

    // Register scheduler timer callback (runs every tick)
    timer_callback_register(scheduler_timer, 1, -1);

    kernel_log_info("Scheduler initialized");
}

