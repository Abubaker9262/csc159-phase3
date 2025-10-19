/**
 * CPE/CSC 159 - Operating System Pragmatics
 * California State University, Sacramento
 *
 * Kernel Process Scheduler (Phase 3)
 */

#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "kproc.h"

// Default time slice for each process (in ticks)
#ifndef PROC_TIMESLICE
#define PROC_TIMESLICE 5
#endif

// Global: Currently running process
extern proc_t *active_proc;

/**
 * Initializes the scheduler.
 * - Sets up the run queue
 * - Registers scheduler_timer to run every tick
 */
void scheduler_init(void);

/**
 * Called on every timer tick to update time stats of active process.
 * - Increments cpu_time and run_time
 */
void scheduler_timer(void);

/**
 * Runs the scheduler.
 * - If the current process has exhausted its timeslice,
 *   it is rescheduled or replaced.
 * - A new process is selected from the run queue.
 * - Sets `active_proc` to the selected process.
 */
void scheduler_run(void);

/**
 * Adds a process to the run queue.
 * @param proc - pointer to process to add
 */
void scheduler_add(proc_t *proc);

/**
 * Removes a process from the run queue or active state.
 * @param proc - pointer to process to remove
 */
void scheduler_remove(proc_t *proc);

#endif // SCHEDULER_H

