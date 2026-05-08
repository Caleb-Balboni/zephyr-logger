#include <zephyr/kernel.h>
#include <string.h>
#include "ring_buffer.h"

void ring_buf_init(ring_buf_t* ring_buf, uint8_t* buffer, uint16_t size) {
  ring_buf->buf = buffer;
  ring_buf->head = 0;
  ring_buf->tail = 0;
  ring_buf->max = size;
}

int ring_buf_push(ring_buf_t* ring_buf, uint8_t* push_data, uint16_t size) {
  uint16_t used = (ring_buf->head >= ring_buf->tail) ? 
                    (uint16_t)(ring_buf->head - ring_buf->tail) :
                    (uint16_t)(ring_buf->max - ring_buf->tail + ring_buf->head);
  uint16_t free = (uint16_t)(ring_buf->max - 1 - used);
  if (size > free) {
    return -1;
  }
  uint16_t first = (uint16_t)(ring_buf->max - ring_buf->head);
  if (first > size) {
    first = size;
  }
  memcpy(&ring_buf->buf[ring_buf->head], push_data, first);
  uint16_t remaining = (uint16_t)(size - first);
  if (remaining > 0) {
    memcpy(&ring_buf->buf[0], push_data + first, remaining);
  }
  ring_buf->head = (uint16_t)((ring_buf->head + size) % ring_buf->max);
  return size;
}

int ring_buf_pop(ring_buf_t* ring_buf, uint8_t* pop_data, uint16_t size) {
  uint16_t used = (ring_buf->head >= ring_buf->tail) ?
                    (uint16_t)(ring_buf->head - ring_buf->tail) :
                    (uint16_t)(ring_buf->max - ring_buf->tail + ring_buf->head);
  if (size > used) {
    return -1;
  }
  uint16_t first = (uint16_t)(ring_buf->max - ring_buf->tail);
  if (first > size) {
    first = size;
  }
  memcpy(pop_data, &ring_buf->buf[ring_buf->tail], first);
  uint16_t remaining = (uint16_t)(size - first);
  if (remaining > 0) {
    memcpy(pop_data + first, &ring_buf->buf[0], remaining);
  }
  ring_buf->tail = (uint16_t)((ring_buf->tail + size) % ring_buf->max);
  return size;
}

int ring_buf_pop_all(ring_buf_t* ring_buf, uint8_t* pop_data, uint16_t max_size) {
  uint16_t used = (ring_buf->head >= ring_buf->tail) ?
                    (uint16_t)(ring_buf->head - ring_buf->tail) :
                    (uint16_t)(ring_buf->max - ring_buf->tail + ring_buf->head);
  if (used > max_size) {
    return -1;
  }
  if (used > 0) {
    uint16_t first = (uint16_t)(ring_buf->max - ring_buf->tail);
    if (first > used) {
      first = used;
    }
    memcpy(pop_data, &ring_buf->buf[ring_buf->tail], first);
    uint16_t remaining = (uint16_t)(used - first);
    if (remaining > 0) {
      memcpy(pop_data + first, &ring_buf->buf[0], remaining);
    }
  }
  ring_buf->head = 0;
  ring_buf->tail = 0;
  return used;
}
