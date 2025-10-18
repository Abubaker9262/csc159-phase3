/**
 * CPE/CSC 159 - Operating System Pragmatics
 * California State University, Sacramento
 *
 * Simple ring buffer implementation
 */

#include <spede/stdbool.h>
#include <spede/stddef.h>
#include <spede/string.h>
#include "ringbuf.h"

/**
 * Initializes an empty ring buffer
 * Sets all data bytes to 0
 */
int ringbuf_init(ringbuf_t *buf) {
    if (!buf) return -1;

    memset(buf->data, 0, sizeof(buf->data));
    buf->head = 0;
    buf->tail = 0;
    buf->size = 0;

    return 0;
}

/**
 * Writes a single byte into the ring buffer
 */
int ringbuf_write(ringbuf_t *buf, char byte) {
    if (!buf) return -1;
    if (ringbuf_is_full(buf)) return -1;

    buf->data[buf->head] = byte;
    buf->head = (buf->head + 1) % RINGBUF_SIZE;
    buf->size++;

    return 0;
}

/**
 * Reads a single byte from the ring buffer
 */
int ringbuf_read(ringbuf_t *buf, char *byte) {
    if (!buf || !byte) return -1;
    if (ringbuf_is_empty(buf)) return -1;

    *byte = buf->data[buf->tail];
    buf->data[buf->tail] = 0;           // optional: clear slot
    buf->tail = (buf->tail + 1) % RINGBUF_SIZE;
    buf->size--;

    return 0;
}

/**
 * Writes multiple bytes from memory into the buffer
 */
int ringbuf_write_mem(ringbuf_t *buf, char *mem, size_t size) {
    if (!buf || !mem) return -1;
    if (buf->size + size > RINGBUF_SIZE) return -1;  // would overflow

    for (size_t i = 0; i < size; i++) {
        ringbuf_write(buf, mem[i]);
    }

    return 0;
}

/**
 * Reads multiple bytes from the buffer into memory
 */
int ringbuf_read_mem(ringbuf_t *buf, char *mem, size_t size) {
    if (!buf || !mem) return -1;
    if (ringbuf_is_empty(buf)) return 0;

    size_t count = 0;
    for (; count < size; count++) {
        if (ringbuf_read(buf, &mem[count]) != 0)
            break;
    }

    return (int)count;  // number of bytes actually read
}

/**
 * Flushes (empties) the buffer
 */
int ringbuf_flush(ringbuf_t *buf) {
    if (!buf) return -1;

    memset(buf->data, 0, sizeof(buf->data));
    buf->head = 0;
    buf->tail = 0;
    buf->size = 0;

    return 0;
}

/**
 * Returns true if buffer is empty
 */
bool ringbuf_is_empty(ringbuf_t *buf) {
    if (!buf) return true;
    return (buf->size == 0);
}

/**
 * Returns true if buffer is full
 */
bool ringbuf_is_full(ringbuf_t *buf) {
    if (!buf) return false;
    return (buf->size >= RINGBUF_SIZE);
}

