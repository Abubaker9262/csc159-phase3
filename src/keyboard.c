/**
 * CPE/CSC 159 - Operating System Pragmatics
 * California State University, Sacramento
 *
 * Keyboard driver
 */
#include <spede/stdio.h>
#include <spede/machine/io.h>

#include "kernel.h"
#include "keyboard.h"
#include "tty.h"
#include "interrupts.h"

/* -------------------------------------------------------------------------- */
/*  Constants                                                                 */
/* -------------------------------------------------------------------------- */
#define KBD_PORT_DATA 0x60
#define KBD_PORT_STAT 0x64

#define KEY_STATUS_CTRL    0x01
#define KEY_STATUS_ALT     0x02
#define KEY_STATUS_SHIFT   0x04
#define KEY_STATUS_CAPS    0x08
#define KEY_STATUS_NUMLOCK 0x10

#define KEY_CTRL_L   0x1D
#define KEY_CTRL_R   0xE01D
#define KEY_ALT_L    0x38
#define KEY_ALT_R    0xE038
#define KEY_SHIFT_L  0x2A
#define KEY_SHIFT_R  0x36
#define KEY_CAPS     0x3A
#define KEY_NUMLOCK  0x45

#define KEY_PRESSED(c)  (((c) & 0x80) == 0)
#define KEY_RELEASED(c) (((c) & 0x80) != 0)

/* -------------------------------------------------------------------------- */
/*  Globals / Keymaps                                                         */
/* -------------------------------------------------------------------------- */
static unsigned int kbd_status = 0;
static unsigned int esc_status = 0;

// Primary (lowercase)
static const char keyboard_map_primary[128] = {
    KEY_NULL, KEY_ESCAPE,
    '1','2','3','4','5','6','7','8','9','0','-','=', '\b','\t',
    'q','w','e','r','t','y','u','i','o','p','[',']','\n', KEY_NULL,
    'a','s','d','f','g','h','j','k','l',';','\'','`', KEY_NULL,
    '\\','z','x','c','v','b','n','m',',','.','/', KEY_NULL, KEY_NULL,
    KEY_NULL,' ', KEY_NULL, KEY_F1, KEY_F2, KEY_F3, KEY_F4, KEY_F5,
    KEY_F6,KEY_F7,KEY_F8,KEY_F9,KEY_F10,KEY_NULL,KEY_NULL,
    KEY_HOME,KEY_UP,KEY_PAGE_UP,'-',KEY_LEFT,KEY_NULL,KEY_RIGHT,'+',
    KEY_END,KEY_DOWN,KEY_PAGE_DOWN,KEY_INSERT,KEY_DELETE
};

// Secondary (uppercase/symbols)
static const char keyboard_map_secondary[128] = {
    KEY_NULL, KEY_ESCAPE,
    '!','@','#','$','%','^','&','*','(',')','_','+', '\b','\t',
    'Q','W','E','R','T','Y','U','I','O','P','{','}','\n', KEY_NULL,
    'A','S','D','F','G','H','J','K','L',':','"','~', KEY_NULL,
    '|','Z','X','C','V','B','N','M','<','>','?', KEY_NULL, KEY_NULL,
    KEY_NULL,' ', KEY_NULL, KEY_F1, KEY_F2, KEY_F3, KEY_F4, KEY_F5,
    KEY_F6,KEY_F7,KEY_F8,KEY_F9,KEY_F10,KEY_NULL,KEY_NULL,
    KEY_HOME,KEY_UP,KEY_PAGE_UP,'-',KEY_LEFT,KEY_NULL,KEY_RIGHT,'+',
    KEY_END,KEY_DOWN,KEY_PAGE_DOWN,KEY_INSERT,KEY_DELETE
};

/* -------------------------------------------------------------------------- */
/*  IRQ Handler & Initialization                                              */
/* -------------------------------------------------------------------------- */
void keyboard_irq_handler(void) {
    unsigned int c = keyboard_poll();
    if (c)
        tty_input(c); // send key to TTY
}

void keyboard_init(void) {
    kernel_log_info("Initializing keyboard");
    kbd_status = 0;
    esc_status = 0;
    interrupts_irq_register(IRQ_KEYBOARD, isr_entry_keyboard, keyboard_irq_handler);
}

/* -------------------------------------------------------------------------- */
/*  Keyboard I/O                                                              */
/* -------------------------------------------------------------------------- */
unsigned int keyboard_scan(void) {
    unsigned int c = inportb(KBD_PORT_DATA);
    kernel_log_trace("keyboard: raw data [0x%02x]", c);
    return c;
}

unsigned int keyboard_poll(void) {
    unsigned int c = KEY_NULL;
    if (inportb(KBD_PORT_STAT) & 0x1) {
        c = keyboard_scan();
        c = keyboard_decode(c);
    }
    return c;
}

unsigned int keyboard_getc(void) {
    unsigned int c;
    while ((c = keyboard_poll()) == KEY_NULL);
    return c;
}

/* -------------------------------------------------------------------------- */
/*  Decode Logic                                                              */
/* -------------------------------------------------------------------------- */
unsigned int keyboard_decode(unsigned int c) {
    unsigned int key_pressed = KEY_PRESSED(c);

    switch (c & ~0x80) {
        case KEY_CTRL_L:
        case KEY_CTRL_R:
            if (key_pressed) kbd_status |= KEY_STATUS_CTRL;
            else kbd_status &= ~KEY_STATUS_CTRL;
            break;

        case KEY_ALT_L:
        case KEY_ALT_R:
            if (key_pressed) kbd_status |= KEY_STATUS_ALT;
            else kbd_status &= ~KEY_STATUS_ALT;
            break;

        case KEY_SHIFT_L:
        case KEY_SHIFT_R:
            if (key_pressed) kbd_status |= KEY_STATUS_SHIFT;
            else kbd_status &= ~KEY_STATUS_SHIFT;
            break;

        case KEY_CAPS:
            if (key_pressed) kbd_status ^= KEY_STATUS_CAPS;
            break;

        case KEY_NUMLOCK:
            if (key_pressed) kbd_status ^= KEY_STATUS_NUMLOCK;
            break;

        default:
            if (!key_pressed) break;

            // Map to correct key layout
            if ((kbd_status & KEY_STATUS_SHIFT) ^ (kbd_status & KEY_STATUS_CAPS))
                c = keyboard_map_secondary[c];
            else
                c = keyboard_map_primary[c];

            /* ---- Special Combos ---- */

            // ALT + 0–9 → switch TTY
            if (kbd_status & KEY_STATUS_ALT && c >= '0' && c <= '9') {
                tty_select(c - '0');
                return KEY_NULL;
            }

            // ESC × 3 → exit kernel
            if (c == KEY_ESCAPE) {
                if (++esc_status == 3) kernel_exit();
                return KEY_NULL;
            } else {
                esc_status = 0;
            }

            // CTRL combos
            if (kbd_status & KEY_STATUS_CTRL) {
                if (c == '+' || c == '=') {
                    kernel_set_log_level(kernel_get_log_level() + 1);
                    return KEY_NULL;
                } else if (c == '-' || c == '_') {
                    kernel_set_log_level(kernel_get_log_level() - 1);
                    return KEY_NULL;
                } else if (c == 'p' || c == 'P') {
                    kernel_panic("CTRL+P pressed — triggering panic!");
                    return KEY_NULL;
                } else if (c == 'l' || c == 'L') {
                    kernel_log_info("Current log level: %d", kernel_get_log_level());
                    return KEY_NULL;
                }
            }

            // Scrolling keys
            if (c == KEY_HOME) {
                tty_scroll_top();
                return KEY_NULL;
            } else if (c == KEY_END) {
                tty_scroll_bottom();
                return KEY_NULL;
            } else if (c == KEY_PAGE_UP) {
                tty_scroll_up();
                return KEY_NULL;
            } else if (c == KEY_PAGE_DOWN) {
                tty_scroll_down();
                return KEY_NULL;
            }

            return c;
    }

    return KEY_NULL;
}

