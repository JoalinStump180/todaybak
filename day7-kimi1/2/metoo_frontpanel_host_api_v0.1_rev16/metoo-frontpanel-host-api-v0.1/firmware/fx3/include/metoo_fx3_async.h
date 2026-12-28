#ifndef METOO_FX3_ASYNC_H_INCLUDED
#define METOO_FX3_ASYNC_H_INCLUDED

#include <stddef.h>
#include <stdint.h>

#include "metoo/protocol_codec.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Nonblocking transport contract for mock and production DMA/GPIF/okCore backends.
 *
 * submit() only records a job. Hardware work starts in poll(), which is called
 * from the firmware worker context rather than a Cypress USB callback.
 * Transfer buffers remain owned by the caller and must stay valid until the
 * response is collected or the transaction is cancelled. No heap is used.
 *
 * A transport write/read returns OK with a zero count when no progress is
 * possible. It may return SHORT_TRANSFER with a final partial count. begin()
 * and poll_response() return BUSY while the hardware is not ready. Other
 * non-OK statuses finish the transaction with a device-visible error.
 */
typedef metoo_status_t (*metoo_fx3_async_validate_fn)(
    void* context, const metoo_command_t* command);
typedef metoo_status_t (*metoo_fx3_async_begin_fn)(
    void* context, const metoo_command_t* command);
typedef metoo_status_t (*metoo_fx3_async_write_fn)(
    void* context, const uint8_t* data, size_t size, size_t* actual);
typedef metoo_status_t (*metoo_fx3_async_read_fn)(
    void* context, uint8_t* data, size_t capacity, size_t* actual);
typedef metoo_status_t (*metoo_fx3_async_poll_response_fn)(
    void* context, metoo_response_t* response);
typedef void (*metoo_fx3_async_cancel_fn)(void* context);

typedef struct metoo_fx3_async_transport {
    void* context;
    metoo_fx3_async_validate_fn validate;
    metoo_fx3_async_begin_fn begin;
    metoo_fx3_async_write_fn write;
    metoo_fx3_async_read_fn read;
    metoo_fx3_async_poll_response_fn poll_response;
    metoo_fx3_async_cancel_fn cancel;
} metoo_fx3_async_transport_t;

typedef enum metoo_fx3_async_state {
    METOO_FX3_ASYNC_IDLE = 0,
    METOO_FX3_ASYNC_BEGIN = 1,
    METOO_FX3_ASYNC_TX = 2,
    METOO_FX3_ASYNC_RX = 3,
    METOO_FX3_ASYNC_RESPONSE = 4,
    METOO_FX3_ASYNC_COMPLETE = 5
} metoo_fx3_async_state_t;

typedef struct metoo_fx3_async {
    metoo_fx3_async_transport_t transport;
    metoo_fx3_async_state_t state;
    metoo_command_t command;
    metoo_response_t response;
    const uint8_t* tx_data;
    size_t tx_size;
    size_t tx_offset;
    uint8_t* rx_data;
    size_t rx_size;
    size_t rx_offset;
    uint32_t start_ticks;
    uint32_t timeout_ticks;
    int started;
} metoo_fx3_async_t;

/* timeout_ticks is nonzero and uses the caller's monotonic 32-bit tick unit. */
metoo_status_t metoo_fx3_async_init(
    metoo_fx3_async_t* executor,
    const metoo_fx3_async_transport_t* transport,
    uint32_t timeout_ticks);

/* The executor is single-owner. External serialization is required if USB
 * callbacks and the worker can enter it concurrently. */
metoo_status_t metoo_fx3_async_submit(
    metoo_fx3_async_t* executor,
    const metoo_command_t* command,
    const uint8_t* tx_data,
    size_t tx_size,
    uint8_t* rx_data,
    size_t rx_size,
    uint32_t now_ticks);

/* Perform at most one nonblocking transport action. */
metoo_status_t metoo_fx3_async_poll(
    metoo_fx3_async_t* executor, uint32_t now_ticks);

int metoo_fx3_async_response_ready(const metoo_fx3_async_t* executor);
metoo_fx3_async_state_t metoo_fx3_async_get_state(
    const metoo_fx3_async_t* executor);
size_t metoo_fx3_async_tx_offset(const metoo_fx3_async_t* executor);
size_t metoo_fx3_async_rx_offset(const metoo_fx3_async_t* executor);

/* Collection releases the retained transfer buffers and returns to IDLE. */
metoo_status_t metoo_fx3_async_get_response(
    metoo_fx3_async_t* executor, metoo_response_t* response);

/* Teardown cancellation: stop hardware, discard any response, return to IDLE. */
void metoo_fx3_async_cancel(metoo_fx3_async_t* executor);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* METOO_FX3_ASYNC_H_INCLUDED */
