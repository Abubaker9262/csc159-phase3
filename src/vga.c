
/**
 * CPE/CSC 159 - Operating System Pragmatics
 * California State University, Sacramento
 *
 * VGA Text Mode Driver (Enhanced)
 * --------------------------------
 * Features:
 *  - Hardware cursor control
 *  - Smooth scrolling
 *  - Scrollback buffer (512 lines)
 *  - Safe, modular, and TTY-compatible
 */

#include <spede/machine/io.h>
#include <spede/stdarg.h>
#include <spede/stdio.h>
#include <stdbool.h>
#include "bit.h"
#include "kernel.h"
#include "tty.h"
#include "vga.h"

// VGA ports
#define VGA_PORT_ADDR 0x3D4
#define VGA_PORT_DATA 0x3D5

// VGA text mode size
#define VGA_WIDTH  80
#define VGA_HEIGHT 25

// Base memory address for VGA text mode
#define VGA_BASE ((unsigned short *)(0xB8000))

// Scrollback configuration
#define VGA_SCROLLBACK_LINES 512

// Globals for VGA state
static unsigned int vga_pos_x;
static unsigned int vga_pos_y;
static unsigned int vga_color_bg;
static unsigned int vga_color_fg;
static bool vga_cursor_enabled_flag;

// Scrolling control
int vga_scroll = 1; // enabled by default

// Scrollback buffer
static unsigned short scrollback[VGA_SCROLLBACK_LINES][VGA_WIDTH];
static unsigned int scrollback_head = 0;   // next write index
static unsigned int scrollback_tail = 0;   // oldest line index
static unsigned int scrollback_count = 0;  // number of valid lines
static int scrollback_offset = 0;          // how far back user has scrolled

// Forward declaration
static void vga_cursor_update(int row, int col);
static void vga_scroll_buffer_push(const unsigned short *line);
static void vga_refresh_from_buffer(void);

/* -------------------------------------------------------------------------- */
/* Initialization                                                             */
/* -------------------------------------------------------------------------- */
void vga_init(void) {
    kernel_log_info("Initializing VGA driver (with scrollback)");

    vga_pos_x = 0;
    vga_pos_y = 0;
    vga_color_bg = VGA_COLOR_BLACK;
    vga_color_fg = VGA_COLOR_LIGHT_GREY;
    vga_cursor_enabled_flag = false;

    // Clear video memory and scrollback
    vga_clear();
    scrollback_head = scrollback_tail = scrollback_count = scrollback_offset = 0;

    vga_cursor_disable();
}

/* -------------------------------------------------------------------------- */
/* Clearing and color control                                                 */
/* -------------------------------------------------------------------------- */
void vga_clear(void) {
    for (unsigned int y = 0; y < VGA_HEIGHT; y++) {
        for (unsigned int x = 0; x < VGA_WIDTH; x++) {
            VGA_BASE[y * VGA_WIDTH + x] = VGA_CHAR(vga_color_bg, vga_color_fg, ' ');
        }
    }
    vga_pos_x = vga_pos_y = 0;
    vga_cursor_update(vga_pos_y, vga_pos_x);
}

void vga_clear_bg(int bg) {
    if (bg < 0 || bg > 0xF) return;
    volatile unsigned short *vga_ptr = VGA_BASE;
    unsigned short new_attr = VGA_ATTR(bg, vga_color_fg) << 8;

    for (unsigned int i = 0; i < VGA_WIDTH * VGA_HEIGHT; i++) {
        unsigned short ch = vga_ptr[i] & 0x00FF;
        vga_ptr[i] = new_attr | ch;
    }
    vga_color_bg = bg;
}

void vga_clear_fg(int fg) {
    if (fg < 0 || fg > 0xF) return;
    volatile unsigned short *vga_ptr = VGA_BASE;
    unsigned short new_attr = VGA_ATTR(vga_color_bg, fg) << 8;

    for (unsigned int i = 0; i < VGA_WIDTH * VGA_HEIGHT; i++) {
        unsigned short ch = vga_ptr[i] & 0x00FF;
        vga_ptr[i] = new_attr | ch;
    }
    vga_color_fg = fg;
}

/* -------------------------------------------------------------------------- */
/* Cursor and position                                                        */
/* -------------------------------------------------------------------------- */
void vga_set_xy(int x, int y) {
    if (x < 0 || x >= VGA_WIDTH || y < 0 || y >= VGA_HEIGHT) return;
    vga_pos_x = (unsigned int)x;
    vga_pos_y = (unsigned int)y;
    vga_cursor_update(vga_pos_y, vga_pos_x);
}

int vga_get_x(void) { return (int)vga_pos_x; }
int vga_get_y(void) { return (int)vga_pos_y; }

void vga_set_bg(int bg) {
    if (bg >= 0 && bg <= 0xF) vga_color_bg = (unsigned int)bg;
}

void vga_set_fg(int fg) {
    if (fg >= 0 && fg <= 0xF) vga_color_fg = (unsigned int)fg;
}

int vga_get_bg(void) { return (int)vga_color_bg; }
int vga_get_fg(void) { return (int)vga_color_fg; }

/* -------------------------------------------------------------------------- */
/* Cursor hardware control                                                    */
/* -------------------------------------------------------------------------- */
void vga_cursor_enable(void) {
    outportb(VGA_PORT_ADDR, 0x09);
    unsigned char max_scan = inportb(VGA_PORT_DATA) & 0x1F;

    outportb(VGA_PORT_ADDR, 0x0A);
    unsigned char start_reg = inportb(VGA_PORT_DATA);
    start_reg &= ~0x20; // clear disable bit
    start_reg = (start_reg & 0xE0) | 0x00;

    outportb(VGA_PORT_ADDR, 0x0A);
    outportb(VGA_PORT_DATA, start_reg);

    outportb(VGA_PORT_ADDR, 0x0B);
    outportb(VGA_PORT_DATA, max_scan);

    vga_cursor_enabled_flag = true;
    tty_update(0);
}

void vga_cursor_disable(void) {
    outportb(VGA_PORT_ADDR, 0x0A);
    unsigned char start_reg = inportb(VGA_PORT_DATA);
    outportb(VGA_PORT_ADDR, 0x0A);
    outportb(VGA_PORT_DATA, start_reg | 0x20);
    vga_cursor_enabled_flag = false;
}

bool vga_cursor_enabled(void) {
 return vga_cursor_enabled_flag; 
}

static void vga_cursor_update(int row, int col) {
    if (!vga_cursor_enabled_flag) return;
    unsigned short pos = (row * VGA_WIDTH) + col;
    outportb(VGA_PORT_ADDR, 0x0E);
    outportb(VGA_PORT_DATA, (unsigned char)((pos >> 8) & 0xFF));
    outportb(VGA_PORT_ADDR, 0x0F);
    outportb(VGA_PORT_DATA, (unsigned char)(pos & 0xFF));
}

/* -------------------------------------------------------------------------- */
/* Scrollback buffer helpers                                                  */
/* -------------------------------------------------------------------------- */

// Push a line (80 chars) into the scrollback ring buffer
static void vga_scroll_buffer_push(const unsigned short *line) {
    for (unsigned int i = 0; i < VGA_WIDTH; i++) {
        scrollback[scrollback_head][i] = line[i];
    }
    scrollback_head = (scrollback_head + 1) % VGA_SCROLLBACK_LINES;
    if (scrollback_count < VGA_SCROLLBACK_LINES)
        scrollback_count++;
    else
        scrollback_tail = (scrollback_tail + 1) % VGA_SCROLLBACK_LINES;
}

// Redraw visible VGA area from the scrollback + screen window
static void vga_refresh_from_buffer(void) {
    int visible_start = (int)scrollback_head - scrollback_offset - VGA_HEIGHT;
    if (visible_start < 0)
        visible_start += VGA_SCROLLBACK_LINES;

    for (unsigned int y = 0; y < VGA_HEIGHT; y++) {
        int src_line = (visible_start + y) % VGA_SCROLLBACK_LINES;
        unsigned short *dst = &VGA_BASE[y * VGA_WIDTH];
        for (unsigned int x = 0; x < VGA_WIDTH; x++) {
            dst[x] = scrollback[src_line][x];
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Scrollback navigation                                                      */
/* -------------------------------------------------------------------------- */

void vga_scroll_up(void) {
    if (scrollback_count <= VGA_HEIGHT) return;
    if (scrollback_offset + 1 < (int)(scrollback_count - VGA_HEIGHT)) {
        scrollback_offset++;
        vga_refresh_from_buffer();
    }
}

void vga_scroll_down(void) {
    if (scrollback_offset > 0) {
        scrollback_offset--;
        vga_refresh_from_buffer();
    }
}

/* -------------------------------------------------------------------------- */
/* Character output                                                           */
/* -------------------------------------------------------------------------- */

void vga_setc(char c) {
    VGA_BASE[vga_pos_y * VGA_WIDTH + vga_pos_x] =
        VGA_CHAR(vga_color_bg, vga_color_fg, c);
}

void vga_putc(char c) {
    bool printable = (c >= 0x20 && c <= 0x7E);

    switch (c) {
        case '\b':
            if (vga_pos_x > 0) vga_pos_x--;
            else if (vga_pos_y > 0) {
                vga_pos_y--;
                vga_pos_x = VGA_WIDTH - 1;
            }
            vga_setc(' ');
            break;

        case '\t':
            vga_pos_x = (vga_pos_x + 4) & ~3;
            if (vga_pos_x >= VGA_WIDTH) {
                vga_pos_x = 0;
                vga_pos_y++;
            }
            break;

        case '\r':
            vga_pos_x = 0;
            break;

        case '\n':
            vga_pos_x = 0;
            vga_pos_y++;
            break;

        default:
            if (printable) {
                vga_setc(c);
                vga_pos_x++;
            }
            break;
    }

    if (vga_pos_x >= VGA_WIDTH) {
        vga_pos_x = 0;
        vga_pos_y++;
    }

    if (vga_pos_y >= VGA_HEIGHT) {
        // Push the top line into scrollback
        vga_scroll_buffer_push(VGA_BASE);

        // Scroll screen memory up
        for (unsigned int i = 0; i < VGA_HEIGHT - 1; i++) {
            for (unsigned int j = 0; j < VGA_WIDTH; j++) {
                VGA_BASE[i * VGA_WIDTH + j] = VGA_BASE[(i + 1) * VGA_WIDTH + j];
            }
        }

        // Clear bottom line
        for (unsigned int j = 0; j < VGA_WIDTH; j++) {
            VGA_BASE[(VGA_HEIGHT - 1) * VGA_WIDTH + j] =
                VGA_CHAR(vga_color_bg, vga_color_fg, ' ');
        }

        vga_pos_y = VGA_HEIGHT - 1;
        scrollback_offset = 0; // reset scrollback view to bottom
    }

    vga_cursor_update(vga_pos_y, vga_pos_x);
}

void vga_puts(char *s) {
    if (!s) return;
    while (*s) vga_putc(*s++);
}

/* -------------------------------------------------------------------------- */
/* Direct coordinate output                                                   */
/* -------------------------------------------------------------------------- */
void vga_putc_at(int x, int y, int bg, int fg, char c) {
    if (x < 0 || x >= VGA_WIDTH || y < 0 || y >= VGA_HEIGHT) return;
    VGA_BASE[y * VGA_WIDTH + x] = VGA_CHAR(bg & 0x7, fg & 0xF, c);
}

void vga_puts_at(int x, int y, int bg, int fg, char *s) {
    if (!s || x < 0 || x >= VGA_WIDTH || y < 0 || y >= VGA_HEIGHT) return;
    unsigned int col = x;
    while (*s && col < VGA_WIDTH) {
        vga_putc_at(col++, y, bg, fg, *s++);
    }
}

