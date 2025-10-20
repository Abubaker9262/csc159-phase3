/**
 * CPE/CSC 159 - Operating System Pragmatics
 * California State University, Sacramento
 *
 * TTY Definitions (Final Version - Phase 3)
 */

#ifndef TTY_H
#define TTY_H

#include "ringbuf.h"

/* -------------------------------------------------------------------------- */
/*  Configuration                                                             */
/* -------------------------------------------------------------------------- */

// Maximum number of virtual TTYs
#ifndef TTY_MAX
#define TTY_MAX 10
#endif

// Number of scrollback lines (extra credit)
#ifndef TTY_SCROLLBACK
#define TTY_SCROLLBACK 200
#endif

// VGA screen dimensions
#define TTY_WIDTH       80
#define TTY_HEIGHT      25
#define TTY_BUF_SIZE    (TTY_WIDTH * (TTY_HEIGHT + TTY_SCROLLBACK))

/* -------------------------------------------------------------------------- */
/*  Data Structure                                                            */
/* -------------------------------------------------------------------------- */

typedef struct tty_t {
    int id;                             // TTY number
    char buf[TTY_BUF_SIZE];             // Visible screen buffer
    ringbuf_t scrollback;               // Scrollback buffer

    int refresh;                        // Needs redraw?
    int color_bg;                       // Background color
    int color_fg;                       // Foreground color

    int pos_x;                          // Cursor X
    int pos_y;                          // Cursor Y
    int pos_scroll;                     // Scrollback offset
} tty_t;

/* -------------------------------------------------------------------------- */
/*  Function Prototypes                                                       */
/* -------------------------------------------------------------------------- */

// Initialization and management
void tty_init(void);
void tty_select(int tty);
int  tty_get_active(void);

// Character and screen handling
void tty_update(char c);
void tty_refresh(void);

// Scrollback controls (Extra Credit)
void tty_scroll_up(void);
void tty_scroll_down(void);
void tty_scroll_top(void);
void tty_scroll_bottom(void);

// Color controls (Extra Credit)
void tty_change_fg_color(void);
void tty_change_bg_color(void);

// Write string to active TTY
void tty_write(const char *msg);

#endif /* TTY_H */

