/**
 * CPE/CSC 159 - Operating System Pragmatics
 * California State University, Sacramento
 *
 * Kernel Process Management
 */

#ifndef _KPROC_H_
#define _KPROC_H_

#include "trapframe.h"

// --------------------------------------------------------------------------
// Process Constants
// --------------------------------------------------------------------------

#define PROC_MAX        32       // Maximum number of supported processes
#define PROC_STACK_SIZE 8192     // Stack size per process (8 KB)
#define PROC_NAME_LEN   32       // Max process name length

// --------------------------------------------------------------------------
// Process States
// --------------------------------------------------------------------------

typedef enum {
    STATE_NONE = 0,      // Unused / empty slot
    STATE_IDLE,          // ✅ Idle process (PID 0)
    STATE_READY,         // Ready to run
    STATE_RUNNING,       // Currently executing
    STATE_WAITING,       // Blocked / waiting on event
    STATE_STOPPED        // Terminated / cleaned up
} state_t;

// --------------------------------------------------------------------------
// Process Types
// --------------------------------------------------------------------------

typedef enum {
    PROC_TYPE_KERNEL = 0,
    PROC_TYPE_USER
} proc_type_t;

// --------------------------------------------------------------------------
// Process Control Block
// --------------------------------------------------------------------------

typedef struct proc_t {
    int pid;                            // Process ID
    state_t state;                      // Process state
    proc_type_t type;                   // Kernel or user process
    char name[PROC_NAME_LEN];           // Descriptive name
    int start_time;                     // System time when process started
    int run_time;                       // Total time process has run
    int cpu_time;                       // Time spent on CPU during timeslice
    unsigned char *stack;               // Stack pointer
    trapframe_t *trapframe;             // Pointer to saved CPU state
} proc_t;

// --------------------------------------------------------------------------
// Global Variables
// --------------------------------------------------------------------------

extern proc_t proc_table[PROC_MAX];
extern unsigned char proc_stack[PROC_MAX][PROC_STACK_SIZE];

// --------------------------------------------------------------------------
// Process API
// --------------------------------------------------------------------------

void kproc_init(void);
int  kproc_create(void *proc_ptr, char *proc_name, proc_type_t proc_type);
int  kproc_destroy(proc_t *proc);

proc_t *pid_to_proc(int pid);
proc_t *entry_to_proc(int entry);
int     proc_to_entry(proc_t *proc);

// Utility
void kproc_idle(void);
void kproc_test(void);
void print_process_table(void);
int  kproc_count(void);

#endif /* _KPROC_H_ */

