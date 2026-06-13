#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

// Configuration constants
#define BUFFER_SIZE 8
#define BUFFER_MASK (BUFFER_SIZE - 1)

// Error codes
#define ERR_SUCCESS 0
#define ERR_FULL   -1
#define ERR_EMPTY  -2

// Ring buffer control structure
typedef struct {
    uint8_t storage[BUFFER_SIZE];
    uint16_t head;  // Index where the next write operation occurs
    uint16_t tail;  // Index where the next read operation occurs
    uint16_t count; // Current number of elements stored in the buffer
} ring_buffer_t;

// Function prototypes
void ringbuf_init(ring_buffer_t *buf);
bool ringbuf_is_full(const ring_buffer_t *buf);
bool ringbuf_is_empty(const ring_buffer_t *buf);
uint16_t ringbuf_get_count(const ring_buffer_t *buf);
int8_t ringbuf_write(ring_buffer_t *buf, uint8_t data);
int8_t ringbuf_read(ring_buffer_t *buf, uint8_t *data);

// Initialize the buffer to an empty state
void ringbuf_init(ring_buffer_t *buf) {
    if (buf != NULL) {
        buf->head = 0;
        buf->tail = 0;
        buf->count = 0;
    }
}

// Check whether the buffer is completely full
bool ringbuf_is_full(const ring_buffer_t *buf) {
    return (buf->count == BUFFER_SIZE);
}

// Check whether the buffer is completely empty
bool ringbuf_is_empty(const ring_buffer_t *buf) {
    return (buf->count == 0);
}

// Query how many bytes are currently stored in the buffer
uint16_t ringbuf_get_count(const ring_buffer_t *buf) {
    return buf->count;
}

// Write one byte into the buffer
int8_t ringbuf_write(ring_buffer_t *buf, uint8_t data) {
    if (ringbuf_is_full(buf)) {
        return ERR_FULL;
    }

    buf->storage[buf->head] = data;
    
    /* * BONUS TASK EXPLANATION:
     * Replacing 'buf->head = (buf->head + 1) % BUFFER_SIZE' with a bitwise AND operation.
     * * Why this is faster:
     * The modulo operator (%) requires a division instruction at the assembly level. 
     * Most modern low-power microcontrollers (such as ARM Cortex-M0 or basic microcontrollers) 
     * lack a dedicated hardware divider, meaning division must be simulated via an expensive 
     * software library routine taking multiple CPU cycles. A bitwise AND operation executes 
     * in a single CPU cycle, making it ideal for high-frequency Interrupt Service Routines (ISRs).
     * * Why it only works when BUFFER_SIZE is a power of 2:
     * When a number is a power of 2 (e.g., 8 = 0b00001000), subtracting 1 creates a perfect bitmask 
     * of all ones below that bit (7 = 0b00000111). Performing a bitwise AND with this mask keeps 
     * the lower bits intact and automatically forces a wrap-around to 0 when the count increments 
     * from 7 to 8 (since 8 & 7 results in 0). If the size is not a power of 2, the bit pattern 
     * will not map cleanly, causing improper indexing and data corruption.
     */
    buf->head = (buf->head + 1) & BUFFER_MASK;
    buf->count++;
    
    return ERR_SUCCESS;
}

// Read one byte from the buffer
int8_t ringbuf_read(ring_buffer_t *buf, uint8_t *data) {
    if (ringbuf_is_empty(buf) || data == NULL) {
        return ERR_EMPTY;
    }

    *data = buf->storage[buf->tail];
    buf->tail = (buf->tail + 1) & BUFFER_MASK;
    buf->count--;
    
    return ERR_SUCCESS;
}

int main(void) {
    ring_buffer_t my_buffer;
    ringbuf_init(&my_buffer);
    
    uint8_t test_data[8] = {0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48};
    uint8_t read_val = 0;
    int8_t status;

    // 1. Write 8 bytes sequentially
    for (int i = 0; i < 8; i++) {
        status = ringbuf_write(&my_buffer, test_data[i]);
        if (status == ERR_SUCCESS) {
            printf("[WRITE] 0x%02X -> OK (count=%d)", test_data[i], ringbuf_get_count(&my_buffer));
            if (ringbuf_is_full(&my_buffer)) {
                printf(" FULL");
            }
            printf("\n");
        }
    }

    // 2. Attempt overflow write
    status = ringbuf_write(&my_buffer, 0x99);
    if (status == ERR_FULL) {
        printf("[WRITE] 0x99 -> FAIL (buffer full)\n");
    }

    // 3. Read 3 bytes one at a time
    for (int i = 0; i < 3; i++) {
        status = ringbuf_read(&my_buffer, &read_val);
        if (status == ERR_SUCCESS) {
            printf("[READ] -> 0x%02X (count=%d)\n", read_val, ringbuf_get_count(&my_buffer));
        }
    }

    // 4. Write 3 new bytes to reuse freed slots
    uint8_t new_data[3] = {0x49, 0x4A, 0x4B};
    for (int i = 0; i < 3; i++) {
        status = ringbuf_write(&my_buffer, new_data[i]);
        if (status == ERR_SUCCESS) {
            printf("[WRITE] 0x%02X -> OK (count=%d)\n", new_data[i], ringbuf_get_count(&my_buffer));
        }
    }

    // 5. Read all remaining bytes to empty the buffer
    while (!ringbuf_is_empty(&my_buffer)) {
        status = ringbuf_read(&my_buffer, &read_val);
        if (status == ERR_SUCCESS) {
            printf("[READ] -> 0x%02X (count=%d)\n", read_val, ringbuf_get_count(&my_buffer));
        }
    }

    // 6. Attempt underflow read
    status = ringbuf_read(&my_buffer, &read_val);
    if (status == ERR_EMPTY) {
        printf("[READ] (empty) -> FAIL (buffer empty)\n");
    }

    return 0;
}