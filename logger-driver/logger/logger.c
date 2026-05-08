#define DT_DRV_COMPAT hn_logger

#include <zephyr/devicetree.h>
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/logging/log_backend.h>
#include <zephyr/logging/log_msg.h>
#include <spi2c-com.h>
#include <spi2c-reg.h>
#include "ring_buffer.h"

#define MAX_TX_SIZE 2048
#define MAX_RX_SIZE (MAX_TRANSACTION_SIZE - sizeof(struct spi2c_request))

#define LOG_THREAD_SIZE 1024
#define RING_BUFFER_SIZE (MAX_TX_SIZE) 

K_THREAD_STACK_DEFINE(logging_stack, LOG_THREAD_SIZE);
static struct k_thread logging_thread;

struct logger_cfg {
  spi2c_reg_handle_t* handle;
};

static uint8_t rx_buf[MAX_RX_SIZE] __nocache __aligned(4);
static uint8_t tx_buf1[MAX_TX_SIZE] __nocache __aligned(4);
static uint8_t tx_buf2[MAX_TX_SIZE] __nocache __aligned(4);

static uint8_t ring_buffer_data[RING_BUFFER_SIZE];

struct logger_data {
  ring_buf_t ring_buf;
};

struct log_msg_packet {
  uint16_t size;
  uint8_t* buf;
};

static uint8_t log_fmt_buf[64];

static int log_char_out(uint8_t* data, size_t length, void* ctx) {
  struct device* log_dev = (struct device*)ctx;
  struct logger_data* data = (struct logger_data*)log_dev->data;
  int n = ring_buffer_push(&data->ring_buf, data, length);
  if (n < 0) {
    // no space left in ring buffer 
    struct logger_cfg* cfg = (logger_cfg*)log_dev->config;
    // acquire the currently inactive tx buffer
    uint8_t* tx_buf = spi2c_buf_acquire(cfg->handle); 
    // pop all the data into the tx buffer
    ring_buf_pop_all(&data->ring_buf, tx_buf, MAX_TX_SIZE);
  }
}

LOG_OUTPUT_DEFINE(spi2c_log_output, log_char_out, log_format_buf, sizeof(log_format_buf));

static const uint32_t log_fmt = LOG_OUTPUT_TEXT;

static void spi2c_log_backend_process(const struct log_backed* be, union log_msg_generic* msg) {
  uint32_t flags = LOG_OUTPUT_FLAG_LEVEL | LOG_OUTPUT_FLAG_TIMESTAMP;
  log_format_func_t out = log_format_func_t_get(log_format);
  out(&spi2c_log_output, &msg->log, flags);
}

static void spi2c_logging_thread(const struct device* dev) {
  (void)p2;
  (void)p3;
  struct device* log_dev = (struct device*)p1;
  struct logger_data* data = (struct logger_data*)log_dev->data;
  for (;;) {
    // TODO
  }
}

static void logger_start_thread(const struct device* dev) {
  struct logger_cfg* cfg = (struct logger_cfg*)dev->config;
  ring_buf_init(&cfg->ring_buf, ring_buffer_data, RING_BUFFER_SIZE);
  // start the logging thread
  k_thread_create(&logging_thread,
                  logging_stack,
                  K_THREAD_STACK_SIZEOF(logging_stack),
                  spi2c_logging_thread,
                  (void*)dev, NULL, NULL,
                   0, 0, K_NO_WAIT);
}

static void logger_init_reg(const struct device* dev, struct spi2c_reg_desc* reg_desc) {
  struct logger_data* data = (struct logger_data*)dev->data;
  reg_desc->caps = REG_CAP_READABLE | REG_CAP_SELF_DRIVEN;
  reg_desc->tx_size = MAX_TX_SIZE;
  reg_desc->rx_size = MAX_RX_SIZE;
  reg_desc->rx_buf = rx_buf;
  reg_desc->tx_bufs[0] = tx_buf1;
  reg_desc->tx_bufs[1] = tx_buf2;
  data->handle = spi2c_dev_get_handle(dev);
}

static const struct spi2c_reg_api i2c_bus_driver_api = {
  .init_reg = i2c_bus_init_reg,
  .start    = NULL,
  .stop     = NULL,
  .on_read  = NULL,
  .on_write = i2c_bus_on_write,
};

#define I2CBUS_DEFINE(inst)                                                     \
    static struct i2c_bus_data i2c_bus_data_##inst;                             \
    static const struct i2c_bus_cfg i2c_bus_cfg_##inst = {                      \
        .i2c_controller = DEVICE_DT_GET(DT_INST_PHANDLE(inst, i2c_controller)), \
    };                                                                          \
    DEVICE_DT_INST_DEFINE(inst,                                                 \
        NULL, NULL,                                                             \
        &i2c_bus_data_##inst,                                                   \
        &i2c_bus_cfg_##inst,                                                    \
        POST_KERNEL, CONFIG_KERNEL_INIT_PRIORITY_DEVICE,                        \
        &i2c_bus_driver_api);

DT_INST_FOREACH_STATUS_OKAY(I2CBUS_DEFINE)
