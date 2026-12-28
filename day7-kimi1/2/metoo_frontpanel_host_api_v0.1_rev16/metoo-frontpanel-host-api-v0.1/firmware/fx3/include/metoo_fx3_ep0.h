#ifndef METOO_FX3_EP0_H_INCLUDED
#define METOO_FX3_EP0_H_INCLUDED

#include <stddef.h>
#include <stdint.h>

#include "metoo/protocol_codec.h"
#include "metoo_fx3_async.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum metoo_fx3_state {
    METOO_FX3_STATE_IDLE = 0,
    METOO_FX3_STATE_AWAIT_BULK_OUT = 1,
    METOO_FX3_STATE_AWAIT_BULK_IN = 2,
    METOO_FX3_STATE_RESPONSE_READY = 3,
    METOO_FX3_STATE_EXECUTING = 4
} metoo_fx3_state_t;

/*
 * Backend execution is synchronous and must not retain data pointers.
 * Return OK after filling response. Any other status is converted into a
 * device error response by the EP0 handler.
 */
typedef metoo_status_t (*metoo_fx3_execute_fn)(
    void* context,
    const metoo_command_t* command,
    const uint8_t* tx_data,
    size_t tx_size,
    uint8_t* rx_data,
    size_t rx_size,
    metoo_response_t* response);

typedef struct metoo_fx3_backend {
    void* context;
    metoo_fx3_execute_fn execute;
} metoo_fx3_backend_t;

typedef struct metoo_fx3_ep0 {
    metoo_fx3_backend_t backend;
    metoo_fx3_async_t async;
    metoo_fx3_state_t state;
    metoo_command_t command;
    metoo_response_t response;
    uint8_t* async_rx_data;
    size_t async_rx_size;
    size_t async_tx_size;
    int async_mode;
    int async_rx_pending;
} metoo_fx3_ep0_t;

void metoo_fx3_init(metoo_fx3_ep0_t* handler, const metoo_fx3_backend_t* backend);
metoo_status_t metoo_fx3_init_async(
    metoo_fx3_ep0_t* handler,
    const metoo_fx3_async_transport_t* transport,
    uint32_t timeout_ticks);
int metoo_fx3_is_async(const metoo_fx3_ep0_t* handler);
metoo_status_t metoo_fx3_poll(metoo_fx3_ep0_t* handler, uint32_t now_ticks);
metoo_fx3_state_t metoo_fx3_get_state(const metoo_fx3_ep0_t* handler);
int metoo_fx3_response_ready(const metoo_fx3_ep0_t* handler);

metoo_status_t metoo_fx3_submit_command(metoo_fx3_ep0_t* handler,
                                        const uint8_t* packet,
                                        size_t packet_size);
metoo_status_t metoo_fx3_submit_command_at(metoo_fx3_ep0_t* handler,
                                           const uint8_t* packet,
                                           size_t packet_size,
                                           uint32_t now_ticks);
metoo_status_t metoo_fx3_bulk_out(metoo_fx3_ep0_t* handler,
                                  const uint8_t* data,
                                  size_t size,
                                  size_t* actual);
metoo_status_t metoo_fx3_bulk_out_at(metoo_fx3_ep0_t* handler,
                                     const uint8_t* data,
                                     size_t size,
                                     size_t* actual,
                                     uint32_t now_ticks);
metoo_status_t metoo_fx3_bulk_in(metoo_fx3_ep0_t* handler,
                                 uint8_t* data,
                                 size_t capacity,
                                 size_t* actual);
/* Async Pipe-Out: the first call starts work and returns Busy. Once the worker
 * completes, repeat with the same buffer to retrieve the produced byte count. */
metoo_status_t metoo_fx3_bulk_in_at(metoo_fx3_ep0_t* handler,
                                    uint8_t* data,
                                    size_t capacity,
                                    size_t* actual,
                                    uint32_t now_ticks);
metoo_status_t metoo_fx3_get_response(metoo_fx3_ep0_t* handler,
                                      uint8_t* output,
                                      size_t output_capacity,
                                      size_t* actual);
void metoo_fx3_cancel(metoo_fx3_ep0_t* handler);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* METOO_FX3_EP0_H_INCLUDED */
