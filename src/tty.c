
/**
 * CPE/CSC 159 - Operating System Pragmatics
 * California State University, Sacramento
 *
 * Virtual TTY Implementation ( Phase 3 updates)
 */

#include <spede/string.h>
#include "kernel.h"
#include "timer.h"
#include "tty.h"
#include "vga.h"
#include "ringbuf.h"

#define TTY_LINE_BYTES VGA_WIDTH
#define TTY_LINE_COUNT VGA_HEIGHT

// TTY table and active TTY pointer
struct tty_t tty_table[TTY_MAX];
struct tty_t *active_tty = NULL;

/**
 * Selects the active TTY
 */
void tty_select(int n) {
    if (n < 0 || n >= TTY_MAX) {
        kernel_log_warn("tty: invalid TTY %d", n);
        return;
    }

    active_tty = &tty_table[n];
    active_tty->refresh = 1;
    kernel_log_info("tty: switched to TTY %d", n);
}

/**
 * Initializes all TTYs
 */
void tty_init(void) {
    kernel_log_info("tty: initializing driver");

    for (int i = 0; i < TTY_MAX; i++) {
        memset(tty_table[i].buf, ' ', sizeof(tty_table[i].buf));
        tty_table[i].id          = i;
        tty_table[i].refresh     = 1;
        tty_table[i].color_bg    = VGA_COLOR_BLACK;
        tty_table[i].color_fg    = VGA_COLOR_LIGHT_GREY;
        tty_table[i].pos_x       = 0;
        tty_table[i].pos_y       = 0;
        tty_table[i].pos_scroll  = 0;
        ringbuf_init(&tty_table[i].scrollback);
    }

    tty_select(0);
    timer_callback_register(tty_refresh, 10, -1);
    kernel_log_info("tty: initialized");
}

/**
 * Updates the active TTY with a character
 */
void tty_update(char c) {
    if (!active_tty) return;

    int idx = active_tty->pos_y * VGA_WIDTH + active_tty->pos_x;

    switch (c) {
        case '\n':
            active_tty->pos_y++;
            active_tty->pos_x = 0;
            break;
        case '\r':
            active_tty->pos_x = 0;
            break;
        case '\b':
            if (active_tty->pos_x > 0)
                active_tty->pos_x--;
            active_tty->buf[active_tty->pos_y * VGA_WIDTH + active_tty->pos_x] = ' ';
            break;
        case '\t':
            for (int i = 0; i < 4; i++) tty_update(' ');
            return;
        default:
            active_tty->buf[idx] = c;
            active_tty->pos_x++;
            break;
    }

    if (active_tty->pos_x >= VGA_WIDTH) {
        active_tty->pos_x = 0;
        active_tty->pos_y++;
    }

    if (active_tty->pos_y >= VGA_HEIGHT) {
        // Scroll up and save scrolled-off line
        ringbuf_write_mem(&active_tty->scrollback, &active_tty->buf[0], VGA_WIDTH);
        memmove(active_tty->buf, active_tty->buf + VGA_WIDTH, (VGA_HEIGHT - 1) * VGA_WIDTH);
        memset(active_tty->buf + (VGA_HEIGHT - 1) * VGA_WIDTH, ' ', VGA_WIDTH);
        active_tty->pos_y = VGA_HEIGHT - 1;
    }

   if (active_tty->pos_scroll == 0)
    active_tty->refresh = 1;
}

/**
 * Accepts input (normally from keyboard) and routes to TTY
 */
void tty_input(char c) {
    tty_update(c);
}

/**
 * Refreshes VGA output from active TTY
 */
void tty_refresh(void) {
    if (!active_tty) {
        kernel_panic("tty: no active TTY!");
        return;
    }

    if (!active_tty->refresh) return;

    if (active_tty->pos_scroll == 0) {
        for (int y = 0; y < VGA_HEIGHT; y++) {
            for (int x = 0; x < VGA_WIDTH; x++) {
                char c = active_tty->buf[y * VGA_WIDTH + x];
                vga_putc_at(x, y, active_tty->color_bg, active_tty->color_fg, c);
            }
        }
    }
 else {
    char temp_line[VGA_WIDTH];
    int total_lines = TTY_SCROLLBACK;
    int lines = (active_tty->pos_scroll > total_lines)
                ? total_lines
                : active_tty->pos_scroll;

    int skip = total_lines - lines;

    // ✅ Save scrollback read head before rendering
    int saved_head = active_tty->scrollback.head;

    // Skip lines we don't want to draw
    for (int i = 0; i < skip; i++)
        ringbuf_read_mem(&active_tty->scrollback, temp_line, VGA_WIDTH);

    // Draw visible portion of scrollback
    for (int y = 0; y < VGA_HEIGHT; y++) {
        int read = ringbuf_read_mem(&active_tty->scrollback, temp_line, VGA_WIDTH);
        for (int x = 0; x < VGA_WIDTH; x++) {
            char c = (x < read) ? temp_line[x] : ' ';
            vga_putc_at(x, y, active_tty->color_bg, active_tty->color_fg, c);
        }
    }

    // ✅ Restore scrollback read head so data isn't lost
    active_tty->scrollback.head = saved_head;
}


    active_tty->refresh = 0;
}

/* Scrollback Controls (for PageUp/PageDown/Home/End keys) */
void tty_scroll_up(void) {
    if (active_tty->pos_scroll < TTY_SCROLLBACK) {
        active_tty->pos_scroll++;
        active_tty->refresh = 1;
    }
}

void tty_scroll_down(void) {
    if (active_tty->pos_scroll > 0) {
        active_tty->pos_scroll--;
        active_tty->refresh = 1;
    }
}

void tty_scroll_top(void) {
    active_tty->pos_scroll = TTY_SCROLLBACK;
    active_tty->refresh = 1;
}

void tty_scroll_bottom(void) {
    active_tty->pos_scroll = 0;
    active_tty->refresh = 1;
}

/* Color controls (Alt+F / Alt+B) */
void tty_change_fg_color(void) {
    if (!active_tty) return;
    active_tty->color_fg = (active_tty->color_fg + 1) % 16;
    active_tty->refresh = 1;
}

void tty_change_bg_color(void) {
    if (!active_tty) return;
    active_tty->color_bg = (active_tty->color_bg + 1) % 8;
    active_tty->refresh = 1;
}

/* Write a message to the active TTY */
void tty_write(const char *msg) {
    while (*msg) {
        tty_update(*msg++);
    }
}
