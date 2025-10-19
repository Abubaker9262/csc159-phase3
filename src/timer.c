/**
 * CPE/CSC 159 - Operating System Pragmatics
 * California State University, Sacramento
 *
 * Timer Implementation
 */
#include <spede/string.h>

#include "interrupts.h"
#include "kernel.h"
#include "queue.h"
#include "timer.h"
#include "scheduler.h"  // ✅ Phase 3: Added for scheduler_run()

/* -------------------------------------------------------------------------- */
/*  Data Structures                                                           */
/* -------------------------------------------------------------------------- */
typedef struct timer_t {
    void (*callback)();  // Function to call when interval occurs
    int interval;        // Interval in ticks
    int repeat;          // -1 repeats forever
    int counter;         // Counts elapsed ticks
} timer_t;

/* -------------------------------------------------------------------------- */
/*  Globals                                                                   */
/* -------------------------------------------------------------------------- */
static volatile int timer_ticks = 0;
static timer_t timers[TIMERS_MAX];
static queue_t timer_allocator;

/* -------------------------------------------------------------------------- */
/*  Timer Callback Registration                                               */
/* -------------------------------------------------------------------------- */
int timer_callback_register(void (*func_ptr)(), int interval, int repeat) {
    int timer_id = -1;

    if (!func_ptr) {
        kernel_log_error("timer: invalid function pointer");
        return -1;
    }

    if (queue_out(&timer_allocator, &timer_id) != 0) {
        kernel_log_error("timer: unable to allocate a timer");
        return -1;
    }

    timers[timer_id].callback = func_ptr;
    timers[timer_id].interval = interval;
    timers[timer_id].repeat = repeat;
    timers[timer_id].counter = 0;

    kernel_log_info("timer: registered callback (id=%d, interval=%d, repeat=%d)",
                    timer_id, interval, repeat);
    return timer_id;
}

/* -------------------------------------------------------------------------- */
int timer_callback_unregister(int id) {
    if (id < 0 || id >= TIMERS_MAX) {
        kernel_log_error("timer: callback id out of range: %d", id);
        return -1;
    }

    memset(&timers[id], 0, sizeof(timer_t));

    if (queue_in(&timer_allocator, id) != 0) {
        kernel_log_error("timer: unable to queue timer entry back to allocator");
        return -1;
    }

    kernel_log_info("timer: unregistered callback (id=%d)", id);
    return 0;
}

/* -------------------------------------------------------------------------- */
int timer_get_ticks(void) {
    return timer_ticks;
}

/* -------------------------------------------------------------------------- */
/*  IRQ Handler                                                               */
/* -------------------------------------------------------------------------- */
void timer_irq_handler(void) {
    timer_ticks++;

    for (int i = 0; i < TIMERS_MAX; i++) {
        timer_t *t = &timers[i];

        if (!t->callback)
            continue;

        t->counter++;

        if (t->counter >= t->interval) {
            t->callback();
            t->counter = 0;

            if (t->repeat > 0) {
                t->repeat--;
                if (t->repeat == 0)
                    timer_callback_unregister(i);
            }
        }
    }

    // ✅ Phase 3 addition: invoke scheduler each tick
    scheduler_run();
}

/* -------------------------------------------------------------------------- */
/*  Initialization                                                            */
/* -------------------------------------------------------------------------- */
void timer_init(void) {
    kernel_log_info("Initializing timer");

    timer_ticks = 0;
    memset(timers, 0, sizeof(timers));
    queue_init(&timer_allocator);

    for (int i = 0; i < TIMERS_MAX; i++)
        queue_in(&timer_allocator, i);

    // Register IRQ0 (Timer) → interrupt 0x20
    interrupts_irq_register(IRQ_TIMER, isr_entry_timer, timer_irq_handler);

    kernel_log_info("Timer initialized and IRQ registered");
}

