/**
 * CPE/CSC 159 - Operating System Pragmatics
 * California State University, Sacramento
 *
 * Simple circular queue implementation
 */

#include "queue.h"

/**
 * Initializes an empty queue
 * Sets the empty queue items to -1
 *
 * @param  queue - pointer to the queue
 * @return -1 on error; 0 on success
 */
int queue_init(queue_t *queue) {
    if (!queue) {
        return -1;
    }

    for (int i = 0; i < QUEUE_SIZE; i++) {
        queue->items[i] = -1;   // mark as empty
    }

    queue->head = 0;
    queue->tail = 0;
    queue->size = 0;

    return 0;
}

/**
 * Adds an item to the end of a queue
 * @param  queue - pointer to the queue
 * @param  item  - the item to add
 * @return -1 on error; 0 on success
 */
int queue_in(queue_t *queue, int item) {
    if (!queue) {
        return -1;
    }

    // Return an error if the queue is full
    if (queue->size == QUEUE_SIZE) {
        return -1;
    }

    // Add the item at the tail position
    queue->items[queue->tail] = item;

    // Move tail forward and wrap if needed
    queue->tail = (queue->tail + 1) % QUEUE_SIZE;

    // Increment size
    queue->size++;

    return 0;
}

/**
 * Removes an item from the front of the queue
 * @param  queue - pointer to the queue
 * @param  item  - pointer to store the removed item
 * @return -1 on error; 0 on success
 */
int queue_out(queue_t *queue, int *item) {
    if (!queue || !item) {
        return -1;
    }

    // Return -1 if the queue is empty
    if (queue->size == 0) {
        return -1;
    }

    // Retrieve the item from the head
    *item = queue->items[queue->head];

    // Mark the slot as empty
    queue->items[queue->head] = -1;

    // Move head forward and wrap if needed
    queue->head = (queue->head + 1) % QUEUE_SIZE;

    // Decrement size
    queue->size--;

    return 0;
}
/**
 * Checks if a queue is full
 * @param queue - pointer to the queue
 * @return 1 if full, 0 otherwise
 */
bool queue_is_full(queue_t *queue) {
    if (!queue) return false;
    return (queue->size == QUEUE_SIZE);
}

