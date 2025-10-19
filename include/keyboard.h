/**
 * CPE/CSC 159 - Operating System Pragmatics
 * California State University, Sacramento
 *
 * Keyboard Functions
 */
#ifndef KEYBOARD_H
#define KEYBOARD_H

// Keyboard I/O ports
#define KBD_PORT_DATA           0x60
#define KBD_PORT_STAT           0x64

// Special key definitions
#define KEY_NULL                0x00
#define KEY_ESCAPE              0x1B

// Directional Keys
#define KEY_HOME                0xE0
#define KEY_END                 0xE1
#define KEY_UP                  0xE2
#define KEY_DOWN                0xE3
#define KEY_LEFT                0xE4
#define KEY_RIGHT               0xE5
#define KEY_PAGE_UP             0xE6
#define KEY_PAGE_DOWN           0xE7
#define KEY_INSERT              0xE8
#define KEY_DELETE              0xE9

// Function Keys
#define KEY_F1                  0xF1
#define KEY_F2                  0xF2
#define KEY_F3                  0xF3
#define KEY_F4                  0xF4
#define KEY_F5                  0xF5
#define KEY_F6                  0xF6
#define KEY_F7                  0xF7
#define KEY_F8                  0xF8
#define KEY_F9                  0xF9
#define KEY_F10                 0xFA
#define KEY_F11                 0xFB
#define KEY_F12                 0xFC

// Modifier/Special Keys
#define KEY_LEFT_CTRL           0xFC
#define KEY_RIGHT_CTRL          0xFD
#define KEY_LEFT_SHIFT          0xFE
#define KEY_RIGHT_SHIFT         0xFF
#define KEY_LEFT_ALT            0xFA
#define KEY_RIGHT_ALT           0xFB
#define KEY_CAPS_LOCK           0xF0
#define KEY_NUM_LOCK            0xF1
#define KEY_SCROLL_LOCK         0xF2

// Extended Keys
#define KEY_KP_ENTER            0xE1
#define KEY_KP_FORWARD_SLASH    0xE2
#define KEY_KP_ASTERISK         0xE3
#define KEY_KP_MINUS            0xE4
#define KEY_KP_PLUS             0xE5
#define KEY_KP_0                0xE6
#define KEY_KP_1                0xE7
#define KEY_KP_2                0xE8
#define KEY_KP_3                0xE9
#define KEY_KP_4                0xEA
#define KEY_KP_5                0xEB
#define KEY_KP_6                0xEC
#define KEY_KP_7                0xED
#define KEY_KP_8                0xEE
#define KEY_KP_9                0xEF
#define KEY_KP_PERIOD           0xF3

// Fake shift / debug
#define KEY_FAKE_LEFT_SHIFT     0xF4
#define KEY_FAKE_RIGHT_SHIFT    0xF5
#define KEY_CTRL_PRINT_SCREEN   0xF6
#define KEY_CTRL_BREAK          0xF7
#define KEY_LEFT_WINDOWS        0xF8
#define KEY_RIGHT_WINDOWS       0xF9
#define KEY_MENU                0xFA

#ifndef ASSEMBLER

// Initialization
void keyboard_init(void);

// Polling / Reading
unsigned int keyboard_scan(void);
unsigned int keyboard_poll(void);
unsigned int keyboard_getc(void);

// Decoding
unsigned int keyboard_decode(unsigned int c);

#endif
#endif

