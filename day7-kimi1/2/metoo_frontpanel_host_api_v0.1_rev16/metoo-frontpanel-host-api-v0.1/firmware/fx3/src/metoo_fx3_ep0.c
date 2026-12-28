#include "metoo_fx3_ep0.h"

#include <string.h>

static int InRange(uint8_t value, uint8_t base, uint8_t limit) {
    return value >= base && value < limit;
}

static int IsBulkOutOperation(uint8_t op) {
    return op == METOO_OP_WRITE_TO_PIPE_IN ||
           op == METOO_OP_WRITE_TO_BT_PIPE_IN ||
           op == METOO_OP_CONFIGURE_BEGIN;
}

static int IsBulkInOperation(uint8_t op) {
    return op == METOO_OP_READ_FROM_PIPE_OUT ||
           op == METOO_OP_READ_FROM_BT_PIPE_OUT;
}

static int IsPipeOperation(uint8_t op) {
    return op == METOO_OP_WRITE_TO_PIPE_IN ||
           op == METOO_OP_READ_FROM_PIPE_OUT ||
           op == METOO_OP_WRITE_TO_BT_PIPE_IN ||
           op == METOO_OP_READ_FROM_BT_PIPE_OUT;
}

static metoo_status_t ValidateCommand(const metoo_command_t* command) {
    switch (command->op) {
        case METOO_OP_SET_WIRE_IN:
            if (!InRange(command->endpoint, METOO_EP_WIRE_IN_BASE, METOO_EP_WIRE_IN_LIMIT))
                return METOO_STATUS_INVALID_ARGUMENT;
            break;
        case METOO_OP_UPDATE_WIRE_INS:
        case METOO_OP_UPDATE_WIRE_OUTS:
        case METOO_OP_UPDATE_TRIGGER_OUTS:
            if (command->endpoint != 0u) return METOO_STATUS_INVALID_ARGUMENT;
            break;
        case METOO_OP_GET_WIRE_OUT:
            if (!InRange(command->endpoint, METOO_EP_WIRE_OUT_BASE, METOO_EP_WIRE_OUT_LIMIT))
                return METOO_STATUS_INVALID_ARGUMENT;
            break;
        case METOO_OP_ACTIVATE_TRIGGER_IN:
            if (!InRange(command->endpoint, METOO_EP_TRIGGER_IN_BASE, METOO_EP_TRIGGER_IN_LIMIT))
                return METOO_STATUS_INVALID_ARGUMENT;
            break;
        case METOO_OP_GET_TRIGGER_OUT:
            if (!InRange(command->endpoint, METOO_EP_TRIGGER_OUT_BASE, METOO_EP_TRIGGER_OUT_LIMIT))
                return METOO_STATUS_INVALID_ARGUMENT;
            break;
        case METOO_OP_WRITE_REGISTER:
        case METOO_OP_READ_REGISTER:
            break;
        case METOO_OP_WRITE_TO_PIPE_IN:
        case METOO_OP_WRITE_TO_BT_PIPE_IN:
            if (!InRange(command->endpoint, METOO_EP_PIPE_IN_BASE, METOO_EP_PIPE_IN_LIMIT))
                return METOO_STATUS_INVALID_ARGUMENT;
            break;
        case METOO_OP_READ_FROM_PIPE_OUT:
        case METOO_OP_READ_FROM_BT_PIPE_OUT:
            if (!InRange(command->endpoint, METOO_EP_PIPE_OUT_BASE, METOO_EP_PIPE_OUT_LIMIT))
                return METOO_STATUS_INVALID_ARGUMENT;
            break;
        case METOO_OP_GET_DEVICE_INFO:
        case METOO_OP_IS_FRONTPANEL_ENABLED:
        case METOO_OP_RESET_FPGA:
        case METOO_OP_CONFIGURE_END:
            break;
        case METOO_OP_CONFIGURE_BEGIN:
            if (command->length == 0u) return METOO_STATUS_INVALID_ARGUMENT;
            break;
        default:
            return METOO_STATUS_INVALID_COMMAND;
    }

    if (IsPipeOperation(command->op)) {
        if (command->length % METOO_PIPE_ALIGNMENT_BYTES != 0u)
            return METOO_STATUS_INVALID_ARGUMENT;
        if ((command->op == METOO_OP_WRITE_TO_BT_PIPE_IN ||
             command->op == METOO_OP_READ_FROM_BT_PIPE_OUT) &&
            command->length != 0u && command->data == 0u) {
            return METOO_STATUS_INVALID_ARGUMENT;
        }
    } else if (command->op != METOO_OP_CONFIGURE_BEGIN && command->length != 0u) {
        return METOO_STATUS_INVALID_ARGUMENT;
    }
    return METOO_STATUS_OK;
}

static void PrepareResponse(metoo_fx3_ep0_t* handler, uint8_t status) {
    memset(&handler->response, 0, sizeof(handler->response));
    handler->response.status = status;
    handler->response.sequence = handler->command.sequence;
    handler->state = METOO_FX3_STATE_RESPONSE_READY;
}

static metoo_status_t Execute(metoo_fx3_ep0_t* handler,
                              const uint8_t* tx_data,
                              size_t tx_size,
                              uint8_t* rx_data,
                              size_t rx_size) {
    metoo_status_t status;
    memset(&handler->response, 0, sizeof(handler->response));
    handler->response.sequence = handler->command.sequence;

    if (handler->backend.execute == NULL) {
        PrepareResponse(handler, METOO_STATUS_INVALID_STATE);
        return METOO_STATUS_INVALID_STATE;
    }

    status = handler->backend.execute(handler->backend.context,
                                      &handler->command,
                                      tx_data, tx_size,
                                      rx_data, rx_size,
                                      &handler->response);
    if (status != METOO_STATUS_OK) {
        const uint8_t response_status = metoo_status_is_valid((uint8_t)status)
            ? (uint8_t)status : (uint8_t)METOO_STATUS_PROTOCOL_ERROR;
        PrepareResponse(handler, response_status);
        return METOO_STATUS_OK;
    }
    if (!metoo_status_is_valid(handler->response.status)) {
        PrepareResponse(handler, METOO_STATUS_PROTOCOL_ERROR);
        return METOO_STATUS_OK;
    }
    handler->response.sequence = handler->command.sequence;
    handler->state = METOO_FX3_STATE_RESPONSE_READY;
    return METOO_STATUS_OK;
}

static void ClearAsyncTransfer(metoo_fx3_ep0_t* handler) {
    handler->async_rx_data = NULL;
    handler->async_rx_size = 0;
    handler->async_tx_size = 0;
    handler->async_rx_pending = 0;
}

static metoo_status_t StartAsync(metoo_fx3_ep0_t* handler,
                                 const uint8_t* tx_data,
                                 size_t tx_size,
                                 uint8_t* rx_data,
                                 size_t rx_size,
                                 uint32_t now_ticks) {
    metoo_status_t status = metoo_fx3_async_submit(&handler->async,
        &handler->command, tx_data, tx_size, rx_data, rx_size, now_ticks);
    if (status != METOO_STATUS_OK) return status;
    handler->async_tx_size = tx_size;
    handler->async_rx_data = rx_data;
    handler->async_rx_size = rx_size;
    handler->async_rx_pending = rx_size != 0u || IsBulkInOperation(handler->command.op);
    handler->state = METOO_FX3_STATE_EXECUTING;
    return METOO_STATUS_OK;
}

static metoo_status_t CollectAsync(metoo_fx3_ep0_t* handler) {
    metoo_response_t response;
    metoo_status_t status;
    if (!metoo_fx3_async_response_ready(&handler->async)) return METOO_STATUS_OK;
    status = metoo_fx3_async_get_response(&handler->async, &response);
    if (status != METOO_STATUS_OK) return status;

    if (IsBulkOutOperation(handler->command.op) &&
        response.transferred != handler->async_tx_size) {
        if (response.status == METOO_STATUS_OK ||
            response.status == METOO_STATUS_SHORT_TRANSFER) {
            response.status = METOO_STATUS_PROTOCOL_ERROR;
        }
        response.transferred = (uint32_t)handler->async_tx_size;
    }
    handler->response = response;
    handler->state = METOO_FX3_STATE_RESPONSE_READY;
    return METOO_STATUS_OK;
}

void metoo_fx3_init(metoo_fx3_ep0_t* handler, const metoo_fx3_backend_t* backend) {
    if (handler == NULL) return;
    memset(handler, 0, sizeof(*handler));
    if (backend != NULL) handler->backend = *backend;
    handler->state = METOO_FX3_STATE_IDLE;
}

metoo_status_t metoo_fx3_init_async(
    metoo_fx3_ep0_t* handler,
    const metoo_fx3_async_transport_t* transport,
    uint32_t timeout_ticks) {
    metoo_status_t status;
    if (handler == NULL) return METOO_STATUS_INVALID_ARGUMENT;
    memset(handler, 0, sizeof(*handler));
    status = metoo_fx3_async_init(&handler->async, transport, timeout_ticks);
    if (status != METOO_STATUS_OK) return status;
    handler->async_mode = 1;
    handler->state = METOO_FX3_STATE_IDLE;
    return METOO_STATUS_OK;
}

int metoo_fx3_is_async(const metoo_fx3_ep0_t* handler) {
    return handler != NULL && handler->async_mode;
}

metoo_status_t metoo_fx3_poll(metoo_fx3_ep0_t* handler, uint32_t now_ticks) {
    metoo_status_t status;
    if (handler == NULL) return METOO_STATUS_INVALID_ARGUMENT;
    if (!handler->async_mode || handler->state != METOO_FX3_STATE_EXECUTING)
        return METOO_STATUS_OK;
    status = metoo_fx3_async_poll(&handler->async, now_ticks);
    if (status != METOO_STATUS_OK) return status;
    return CollectAsync(handler);
}

metoo_fx3_state_t metoo_fx3_get_state(const metoo_fx3_ep0_t* handler) {
    return handler == NULL ? METOO_FX3_STATE_IDLE : handler->state;
}

int metoo_fx3_response_ready(const metoo_fx3_ep0_t* handler) {
    return handler != NULL && handler->state == METOO_FX3_STATE_RESPONSE_READY;
}

metoo_status_t metoo_fx3_submit_command_at(metoo_fx3_ep0_t* handler,
                                           const uint8_t* packet,
                                           size_t packet_size,
                                           uint32_t now_ticks) {
    metoo_status_t status;
    if (handler == NULL) return METOO_STATUS_INVALID_ARGUMENT;
    if (handler->state != METOO_FX3_STATE_IDLE) return METOO_STATUS_BUSY;

    status = metoo_command_decode(packet, packet_size, &handler->command);
    if (status != METOO_STATUS_OK) return status;

    status = ValidateCommand(&handler->command);
    if (status != METOO_STATUS_OK) {
        PrepareResponse(handler, (uint8_t)status);
        return METOO_STATUS_OK;
    }

    if (IsBulkOutOperation(handler->command.op) && handler->command.length != 0u) {
        handler->state = METOO_FX3_STATE_AWAIT_BULK_OUT;
        return METOO_STATUS_OK;
    }
    if (IsBulkInOperation(handler->command.op) && handler->command.length != 0u) {
        handler->state = METOO_FX3_STATE_AWAIT_BULK_IN;
        return METOO_STATUS_OK;
    }
    if (handler->async_mode)
        return StartAsync(handler, NULL, 0, NULL, 0, now_ticks);
    return Execute(handler, NULL, 0, NULL, 0);
}

metoo_status_t metoo_fx3_submit_command(metoo_fx3_ep0_t* handler,
                                        const uint8_t* packet,
                                        size_t packet_size) {
    return metoo_fx3_submit_command_at(handler, packet, packet_size, 0);
}

metoo_status_t metoo_fx3_bulk_out_at(metoo_fx3_ep0_t* handler,
                                     const uint8_t* data,
                                     size_t size,
                                     size_t* actual,
                                     uint32_t now_ticks) {
    metoo_status_t status;
    if (handler == NULL || actual == NULL) return METOO_STATUS_INVALID_ARGUMENT;
    *actual = 0;
    if (handler->state != METOO_FX3_STATE_AWAIT_BULK_OUT) return METOO_STATUS_INVALID_STATE;
    if ((size != 0u && data == NULL) || size > handler->command.length)
        return METOO_STATUS_INVALID_ARGUMENT;

    if (handler->async_mode) {
        status = StartAsync(handler, data, size, NULL, 0, now_ticks);
        if (status == METOO_STATUS_OK) *actual = size;
        return status;
    }

    status = Execute(handler, data, size, NULL, 0);
    if (status != METOO_STATUS_OK) return status;
    if (handler->response.transferred != size) {
        if (handler->response.status == METOO_STATUS_OK ||
            handler->response.status == METOO_STATUS_SHORT_TRANSFER) {
            handler->response.status = METOO_STATUS_PROTOCOL_ERROR;
        }
        handler->response.transferred = (uint32_t)size;
    }
    *actual = size;
    return METOO_STATUS_OK;
}

metoo_status_t metoo_fx3_bulk_out(metoo_fx3_ep0_t* handler,
                                  const uint8_t* data,
                                  size_t size,
                                  size_t* actual) {
    return metoo_fx3_bulk_out_at(handler, data, size, actual, 0);
}

metoo_status_t metoo_fx3_bulk_in_at(metoo_fx3_ep0_t* handler,
                                    uint8_t* data,
                                    size_t capacity,
                                    size_t* actual,
                                    uint32_t now_ticks) {
    metoo_status_t status;
    if (handler == NULL || actual == NULL) return METOO_STATUS_INVALID_ARGUMENT;
    *actual = 0;
    if (handler->async_mode) {
        if ((capacity != 0u && data == NULL) || capacity != handler->command.length)
            return METOO_STATUS_INVALID_ARGUMENT;
        if (handler->state == METOO_FX3_STATE_RESPONSE_READY &&
            handler->async_rx_pending) {
            if (data != handler->async_rx_data || capacity != handler->async_rx_size)
                return METOO_STATUS_INVALID_ARGUMENT;
            *actual = (size_t)handler->response.transferred;
            handler->async_rx_pending = 0;
            handler->async_rx_data = NULL;
            handler->async_rx_size = 0;
            return METOO_STATUS_OK;
        }
        if (handler->state == METOO_FX3_STATE_EXECUTING &&
            handler->async_rx_pending) return METOO_STATUS_BUSY;
        if (handler->state != METOO_FX3_STATE_AWAIT_BULK_IN)
            return METOO_STATUS_INVALID_STATE;
        status = StartAsync(handler, NULL, 0, data, capacity, now_ticks);
        if (status == METOO_STATUS_OK) return METOO_STATUS_BUSY;
        return status;
    }
    if (handler->state != METOO_FX3_STATE_AWAIT_BULK_IN) return METOO_STATUS_INVALID_STATE;
    if ((capacity != 0u && data == NULL) || capacity != handler->command.length)
        return METOO_STATUS_INVALID_ARGUMENT;

    status = Execute(handler, NULL, 0, data, capacity);
    if (status != METOO_STATUS_OK) return status;
    if (handler->response.transferred > capacity) {
        memset(&handler->response, 0, sizeof(handler->response));
        handler->response.status = METOO_STATUS_PROTOCOL_ERROR;
        handler->response.sequence = handler->command.sequence;
        handler->state = METOO_FX3_STATE_RESPONSE_READY;
        return METOO_STATUS_OK;
    }
    *actual = (size_t)handler->response.transferred;
    return METOO_STATUS_OK;
}

metoo_status_t metoo_fx3_bulk_in(metoo_fx3_ep0_t* handler,
                                 uint8_t* data,
                                 size_t capacity,
                                 size_t* actual) {
    return metoo_fx3_bulk_in_at(handler, data, capacity, actual, 0);
}

metoo_status_t metoo_fx3_get_response(metoo_fx3_ep0_t* handler,
                                      uint8_t* output,
                                      size_t output_capacity,
                                      size_t* actual) {
    metoo_status_t status;
    if (handler == NULL || actual == NULL) return METOO_STATUS_INVALID_ARGUMENT;
    *actual = 0;
    if (handler->async_mode && handler->state == METOO_FX3_STATE_EXECUTING) {
        metoo_response_t pending;
        memset(&pending, 0, sizeof(pending));
        pending.status = METOO_STATUS_BUSY;
        pending.sequence = handler->command.sequence;
        status = metoo_response_encode(&pending, output, output_capacity);
        if (status != METOO_STATUS_OK) return status;
        *actual = METOO_RESPONSE_BYTES;
        return METOO_STATUS_OK;
    }
    if (handler->state == METOO_FX3_STATE_AWAIT_BULK_IN ||
        handler->state == METOO_FX3_STATE_AWAIT_BULK_OUT) {
        return METOO_STATUS_BUSY;
    }
    if (handler->state != METOO_FX3_STATE_RESPONSE_READY)
        return METOO_STATUS_INVALID_STATE;

    status = metoo_response_encode(&handler->response, output, output_capacity);
    if (status != METOO_STATUS_OK) return status;
    *actual = METOO_RESPONSE_BYTES;
    handler->state = METOO_FX3_STATE_IDLE;
    memset(&handler->command, 0, sizeof(handler->command));
    memset(&handler->response, 0, sizeof(handler->response));
    ClearAsyncTransfer(handler);
    return METOO_STATUS_OK;
}

void metoo_fx3_cancel(metoo_fx3_ep0_t* handler) {
    if (handler == NULL) return;
    if (handler->async_mode) metoo_fx3_async_cancel(&handler->async);
    handler->state = METOO_FX3_STATE_IDLE;
    memset(&handler->command, 0, sizeof(handler->command));
    memset(&handler->response, 0, sizeof(handler->response));
    ClearAsyncTransfer(handler);
}
