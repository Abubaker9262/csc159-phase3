/**
 * CPE/CSC 159 - Operating System Pragmatics
 * California State University, Sacramento
 *
 * TTY Definitions (with scrollback support)
 */

#ifndef _TTY_H_
#define _TTY_H_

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
#define TTY_SCROLLBACK 24
#endif

// Match VGA display dimension (used for TTY)
#define VGA_WIDTH  80
#define VGA_HEIGHT 25
#define TTY_WIDTH  VGA_WIDTH
#define TTY_HEIGHT VGA_HEIGHT
#define TTY_BUF_SIZE (TTY_WIDTH * TTY_HEIGHT)

/* -------------------------------------------------------------------------- */
/*  Data Structure                                                            */
/* -------------------------------------------------------------------------- */

typedef struct tty_t {
    int id;                             // TTY number
    char buf[TTY_BUF_SIZE];             // Visible screen buffer
    ringbuf_t scrollback;               // Scrollback buffer (extra credit)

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

// Initializes all TTYs and registers periodic refresh
void tty_init(void);

// Select the active TTY
void tty_select(int n);

// Input character from keyboard or program
void tty_input(char c);

// Update buffer with one character
void tty_update(char c);

// Refresh the VGA display from the TTY buffer
void tty_refresh(void);

// Scrollback controls (Extra Credit)
void tty_scroll_up(void);
void tty_scroll_down(void);
void tty_scroll_top(void);
void tty_scroll_bottom(void);

// Color controls (Extra Credit)
void tty_change_fg_color(void);
void tty_change_bg_color(void);

#endif /* _TTY_H_ */

