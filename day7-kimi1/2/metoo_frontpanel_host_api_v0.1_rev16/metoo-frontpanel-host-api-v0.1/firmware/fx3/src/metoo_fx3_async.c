#include "metoo_fx3_async.h"

#include <string.h>

static int IsTxOperation(uint8_t op) {
    return op == METOO_OP_WRITE_TO_PIPE_IN ||
           op == METOO_OP_WRITE_TO_BT_PIPE_IN ||
           op == METOO_OP_CONFIGURE_BEGIN;
}

static int IsRxOperation(uint8_t op) {
    return op == METOO_OP_READ_FROM_PIPE_OUT ||
           op == METOO_OP_READ_FROM_BT_PIPE_OUT;
}

static uint8_t ResponseStatus(metoo_status_t status) {
    return metoo_status_is_valid((uint8_t)status)
        ? (uint8_t)status : (uint8_t)METOO_STATUS_PROTOCOL_ERROR;
}

static void ClearJob(metoo_fx3_async_t* executor) {
    memset(&executor->command, 0, sizeof(executor->command));
    memset(&executor->response, 0, sizeof(executor->response));
    executor->tx_data = NULL;
    executor->tx_size = 0;
    executor->tx_offset = 0;
    executor->rx_data = NULL;
    executor->rx_size = 0;
    executor->rx_offset = 0;
    executor->start_ticks = 0;
    executor->started = 0;
}

static void Finish(metoo_fx3_async_t* executor, metoo_status_t status,
                   int cancel_transport) {
    if (cancel_transport && executor->started &&
        executor->transport.cancel != NULL) {
        executor->transport.cancel(executor->transport.context);
    }
    memset(&executor->response, 0, sizeof(executor->response));
    executor->response.status = ResponseStatus(status);
    executor->response.sequence = executor->command.sequence;
    executor->started = 0;
    executor->state = METOO_FX3_ASYNC_COMPLETE;
}

static int Expired(const metoo_fx3_async_t* executor, uint32_t now_ticks) {
    return (uint32_t)(now_ticks - executor->start_ticks) >=
           executor->timeout_ticks;
}

static metoo_status_t Begin(metoo_fx3_async_t* executor) {
    metoo_status_t status = executor->transport.begin(
        executor->transport.context, &executor->command);
    if (status == METOO_STATUS_BUSY) return METOO_STATUS_OK;
    if (status != METOO_STATUS_OK) {
        Finish(executor, status, 0);
        return METOO_STATUS_OK;
    }

    executor->started = 1;
    if (executor->tx_offset < executor->tx_size) {
        executor->state = METOO_FX3_ASYNC_TX;
    } else if (executor->rx_offset < executor->rx_size) {
        executor->state = METOO_FX3_ASYNC_RX;
    } else {
        executor->state = METOO_FX3_ASYNC_RESPONSE;
    }
    return METOO_STATUS_OK;
}

static metoo_status_t Transfer(metoo_fx3_async_t* executor, int transmit) {
    size_t actual = 0;
    size_t remaining;
    metoo_status_t status;

    if (transmit) {
        if (executor->transport.write == NULL) {
            Finish(executor, METOO_STATUS_INVALID_STATE, 1);
            return METOO_STATUS_OK;
        }
        remaining = executor->tx_size - executor->tx_offset;
        status = executor->transport.write(executor->transport.context,
            executor->tx_data + executor->tx_offset, remaining, &actual);
    } else {
        if (executor->transport.read == NULL) {
            Finish(executor, METOO_STATUS_INVALID_STATE, 1);
            return METOO_STATUS_OK;
        }
        remaining = executor->rx_size - executor->rx_offset;
        status = executor->transport.read(executor->transport.context,
            executor->rx_data + executor->rx_offset, remaining, &actual);
    }

    if (status == METOO_STATUS_BUSY) return METOO_STATUS_OK;
    if (status != METOO_STATUS_OK && status != METOO_STATUS_SHORT_TRANSFER) {
        Finish(executor, status, 1);
        return METOO_STATUS_OK;
    }
    if (actual > remaining) {
        Finish(executor, METOO_STATUS_PROTOCOL_ERROR, 1);
        return METOO_STATUS_OK;
    }

    if (transmit) executor->tx_offset += actual;
    else executor->rx_offset += actual;

    if (status == METOO_STATUS_SHORT_TRANSFER ||
        (transmit && executor->tx_offset == executor->tx_size) ||
        (!transmit && executor->rx_offset == executor->rx_size)) {
        executor->state = METOO_FX3_ASYNC_RESPONSE;
    }
    return METOO_STATUS_OK;
}

static metoo_status_t PollResponse(metoo_fx3_async_t* executor) {
    metoo_response_t response;
    metoo_status_t status;
    memset(&response, 0, sizeof(response));
    response.sequence = executor->command.sequence;

    status = executor->transport.poll_response(
        executor->transport.context, &response);
    if (status == METOO_STATUS_BUSY) return METOO_STATUS_OK;
    if (status != METOO_STATUS_OK) {
        Finish(executor, status, 1);
        return METOO_STATUS_OK;
    }
    if (!metoo_status_is_valid(response.status) ||
        (IsTxOperation(executor->command.op) &&
         response.transferred > executor->tx_offset) ||
        (IsRxOperation(executor->command.op) &&
         response.transferred > executor->rx_offset)) {
        Finish(executor, METOO_STATUS_PROTOCOL_ERROR, 1);
        return METOO_STATUS_OK;
    }

    response.sequence = executor->command.sequence;
    executor->response = response;
    executor->started = 0;
    executor->state = METOO_FX3_ASYNC_COMPLETE;
    return METOO_STATUS_OK;
}

metoo_status_t metoo_fx3_async_init(
    metoo_fx3_async_t* executor,
    const metoo_fx3_async_transport_t* transport,
    uint32_t timeout_ticks) {
    if (executor == NULL || transport == NULL || transport->begin == NULL ||
        transport->poll_response == NULL || timeout_ticks == 0u) {
        return METOO_STATUS_INVALID_ARGUMENT;
    }
    memset(executor, 0, sizeof(*executor));
    executor->transport = *transport;
    executor->timeout_ticks = timeout_ticks;
    executor->state = METOO_FX3_ASYNC_IDLE;
    return METOO_STATUS_OK;
}

metoo_status_t metoo_fx3_async_submit(
    metoo_fx3_async_t* executor,
    const metoo_command_t* command,
    const uint8_t* tx_data,
    size_t tx_size,
    uint8_t* rx_data,
    size_t rx_size,
    uint32_t now_ticks) {
    metoo_status_t status;

    if (executor == NULL || command == NULL) return METOO_STATUS_INVALID_ARGUMENT;
    if (executor->state != METOO_FX3_ASYNC_IDLE) return METOO_STATUS_BUSY;
    if ((tx_size != 0u && tx_data == NULL) ||
        (rx_size != 0u && rx_data == NULL) ||
        (!IsTxOperation(command->op) && tx_size != 0u) ||
        (!IsRxOperation(command->op) && rx_size != 0u) ||
        tx_size > command->length || rx_size > command->length) {
        return METOO_STATUS_INVALID_ARGUMENT;
    }

    ClearJob(executor);
    executor->command = *command;
    executor->response.sequence = command->sequence;
    executor->tx_data = tx_data;
    executor->tx_size = tx_size;
    executor->rx_data = rx_data;
    executor->rx_size = rx_size;
    executor->start_ticks = now_ticks;
    executor->state = METOO_FX3_ASYNC_BEGIN;

    if (executor->transport.validate != NULL) {
        status = executor->transport.validate(
            executor->transport.context, &executor->command);
        if (status != METOO_STATUS_OK) Finish(executor, status, 0);
    }
    return METOO_STATUS_OK;
}

metoo_status_t metoo_fx3_async_poll(
    metoo_fx3_async_t* executor, uint32_t now_ticks) {
    if (executor == NULL) return METOO_STATUS_INVALID_ARGUMENT;
    if (executor->state == METOO_FX3_ASYNC_IDLE)
        return METOO_STATUS_INVALID_STATE;
    if (executor->state == METOO_FX3_ASYNC_COMPLETE) return METOO_STATUS_OK;

    if (Expired(executor, now_ticks)) {
        Finish(executor, METOO_STATUS_TIMEOUT, 1);
        return METOO_STATUS_OK;
    }

    switch (executor->state) {
        case METOO_FX3_ASYNC_BEGIN:
            return Begin(executor);
        case METOO_FX3_ASYNC_TX:
            return Transfer(executor, 1);
        case METOO_FX3_ASYNC_RX:
            return Transfer(executor, 0);
        case METOO_FX3_ASYNC_RESPONSE:
            return PollResponse(executor);
        default:
            Finish(executor, METOO_STATUS_INVALID_STATE, 1);
            return METOO_STATUS_OK;
    }
}

int metoo_fx3_async_response_ready(const metoo_fx3_async_t* executor) {
    return executor != NULL && executor->state == METOO_FX3_ASYNC_COMPLETE;
}

metoo_fx3_async_state_t metoo_fx3_async_get_state(
    const metoo_fx3_async_t* executor) {
    return executor == NULL ? METOO_FX3_ASYNC_IDLE : executor->state;
}

size_t metoo_fx3_async_tx_offset(const metoo_fx3_async_t* executor) {
    return executor == NULL ? 0u : executor->tx_offset;
}

size_t metoo_fx3_async_rx_offset(const metoo_fx3_async_t* executor) {
    return executor == NULL ? 0u : executor->rx_offset;
}

metoo_status_t metoo_fx3_async_get_response(
    metoo_fx3_async_t* executor, metoo_response_t* response) {
    if (executor == NULL || response == NULL) return METOO_STATUS_INVALID_ARGUMENT;
    if (executor->state != METOO_FX3_ASYNC_COMPLETE)
        return METOO_STATUS_INVALID_STATE;
    *response = executor->response;
    ClearJob(executor);
    executor->state = METOO_FX3_ASYNC_IDLE;
    return METOO_STATUS_OK;
}

void metoo_fx3_async_cancel(metoo_fx3_async_t* executor) {
    if (executor == NULL) return;
    if (executor->started && executor->transport.cancel != NULL)
        executor->transport.cancel(executor->transport.context);
    ClearJob(executor);
    executor->state = METOO_FX3_ASYNC_IDLE;
}
