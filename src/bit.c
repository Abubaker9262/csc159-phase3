// CPE/CSC 159 Operating System Pragmatics
// California State University, Sacramento
//
// Bit Utilities
#include <limits.h>
#include "bit.h"

#define UINT_BITS  ((int)(sizeof(unsigned int) * CHAR_BIT))
static inline int bit_in_range(int bit) { return bit >= 0 && bit < UINT_BITS; }

/**
 * Counts the number of bits that are set
 */
unsigned int bit_count(unsigned int value) {
    // Brian Kernighan’s algorithm: clears the lowest-set bit each loop
    unsigned int c = 0;
    while (value) {
        value &= (value - 1);
        c++;
    }
    return c;
}

/**
 * Checks if the given bit is set
 * @return 1 if set, 0 if not set
 */
unsigned int bit_test(unsigned int value, int bit) {
    if (!bit_in_range(bit)) return 0u;          // out of range -> not set
    return (value >> bit) & 1u;
}

/**
 * Sets the specified bit
 */
unsigned int bit_set(unsigned int value, int bit) {
    if (!bit_in_range(bit)) return value;       // no change if out of range
    return value | (1u << bit);
}

/**
 * Clears the specified bit
 */
unsigned int bit_clear(unsigned int value, int bit) {
    if (!bit_in_range(bit)) return value;
    return value & ~(1u << bit);
}

/**
 * Toggles the specified bit
 */
unsigned int bit_toggle(unsigned int value, int bit) {
    if (!bit_in_range(bit)) return value;
    return value ^ (1u << bit);
}

