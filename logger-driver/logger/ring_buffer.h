#include <zephyr/kernel.h>

typedef struct ring_buf {
  uint8_t* buf;
  uint16_t head;
  uint16_t tail;
  uint16_t max;
} ring_buf_t;

// initalizes the ring buffer. Uses the passed buffer and size 
// as the data for the ring buffer.
// @param ring_buf - the ring buffer that will be initalized
// @param buffer - the buffer the ring buffer will use
// @param size - the size of the ring buffer, should match the size of the buffer
void ring_buf_init(ring_buf_t* ring_buf, uint8_t* buffer, uint16_t size);

// pushes data to the ring buffer. will return the number of bytes pushes onto the buffer.
// if the number of bytes is greater than the amount of space left in the ring buffer, will return -1.
// @param ring_buf - the ring buffer to act upon
// @param push_data - the data to push onto the ring buffer
// @param size - the size of the data to push onto the ring buffer
// @return - the amount of bytes pushed onto the buffer, else -1 if there is not enough space in the buffer
int ring_buf_push(ring_buf_t* ring_buf, uint8_t* push_data, uint16_t size);

// pops data off of the ring buffer. will return the number of bytes pushes off the ring buffer.
// if the number of bytes to pop is greater than the amount of data currently in the ring buffer will return -1.
// @param ring_buf - the ring buffer to act upon
// @param pop_data - the data that will be popped of the ring buffer
// @param size - the size of the data to be popped off the ring buffer
// @return - the amount of bytes popped off the ring buffer, else -1 if the requested amount is larger than the ring buffer
int ring_buf_pop(ring_buf_t* ring_buf, uint8_t* pop_data, uint16_t size);

// pops every byte currently in the ring buffer and resets head/tail back to the initial empty state.
// returns the number of bytes popped. if max_size is smaller than the amount of data currently
// in the ring buffer, nothing is popped and -1 is returned.
// @param ring_buf - the ring buffer to act upon
// @param pop_data - the buffer that will receive all the data
// @param max_size - the capacity of pop_data
// @return - the number of bytes popped, 0 if the ring buffer was empty, or -1 if max_size is too small
int ring_buf_pop_all(ring_buf_t* ring_buf, uint8_t* pop_data, uint16_t max_size);
