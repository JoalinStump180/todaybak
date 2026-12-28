#include "metoo_fx3_mock_core.h"

#include <string.h>

static uint8_t PipeInIndex(uint8_t endpoint) {
    return (uint8_t)(endpoint - METOO_EP_PIPE_IN_BASE);
}

static uint8_t PipeOutIndex(uint8_t endpoint) {
    return (uint8_t)(endpoint - METOO_EP_PIPE_OUT_BASE);
}

void metoo_fx3_mock_init(metoo_fx3_mock_core_t* core) {
    if (core == NULL) return;
    memset(core, 0, sizeof(*core));
    core->front_panel_enabled = 1;
}

metoo_fx3_backend_t metoo_fx3_mock_backend(metoo_fx3_mock_core_t* core) {
    metoo_fx3_backend_t backend;
    backend.context = core;
    backend.execute = metoo_fx3_mock_execute;
    return backend;
}

metoo_status_t metoo_fx3_mock_set_pipe_out(metoo_fx3_mock_core_t* core,
                                           uint8_t endpoint,
                                           const uint8_t* data,
                                           size_t size) {
    uint8_t index;
    if (core == NULL || endpoint < METOO_EP_PIPE_OUT_BASE ||
        endpoint >= METOO_EP_PIPE_OUT_LIMIT || (size != 0u && data == NULL) ||
        size > METOO_FX3_MOCK_MAX_DATA_BYTES) {
        return METOO_STATUS_INVALID_ARGUMENT;
    }
    index = PipeOutIndex(endpoint);
    if (size != 0u) memcpy(core->pipe_out_data[index], data, size);
    core->pipe_out_size[index] = size;
    return METOO_STATUS_OK;
}

void metoo_fx3_mock_inject_error(metoo_fx3_mock_core_t* core, metoo_status_t status) {
    if (core != NULL) core->injected_execute_error = (uint8_t)status;
}

metoo_status_t metoo_fx3_mock_execute(void* context,
                                      const metoo_command_t* command,
                                      const uint8_t* tx_data,
                                      size_t tx_size,
                                      uint8_t* rx_data,
                                      size_t rx_size,
                                      metoo_response_t* response) {
    metoo_fx3_mock_core_t* core = (metoo_fx3_mock_core_t*)context;
    uint8_t index;
    size_t actual;
    if (core == NULL || command == NULL || response == NULL)
        return METOO_STATUS_INVALID_ARGUMENT;
    if (core->injected_execute_error != METOO_STATUS_OK) {
        const uint8_t status = core->injected_execute_error;
        core->injected_execute_error = METOO_STATUS_OK;
        return (metoo_status_t)status;
    }

    memset(response, 0, sizeof(*response));
    response->status = METOO_STATUS_OK;
    response->sequence = command->sequence;

    switch (command->op) {
        case METOO_OP_SET_WIRE_IN:
            core->wire_in_staging[command->endpoint - METOO_EP_WIRE_IN_BASE] = command->data;
            break;
        case METOO_OP_UPDATE_WIRE_INS:
            memcpy(core->wire_in_committed, core->wire_in_staging, sizeof(core->wire_in_committed));
            ++core->wire_in_commit_count;
            break;
        case METOO_OP_UPDATE_WIRE_OUTS:
            memcpy(core->wire_out_snapshot, core->wire_out_live, sizeof(core->wire_out_snapshot));
            break;
        case METOO_OP_GET_WIRE_OUT:
            response->value = core->wire_out_snapshot[command->endpoint - METOO_EP_WIRE_OUT_BASE];
            break;
        case METOO_OP_ACTIVATE_TRIGGER_IN:
            core->trigger_in_last[command->endpoint - METOO_EP_TRIGGER_IN_BASE] = command->data;
            break;
        case METOO_OP_UPDATE_TRIGGER_OUTS:
            memcpy(core->trigger_out_snapshot, core->trigger_out_live, sizeof(core->trigger_out_snapshot));
            break;
        case METOO_OP_GET_TRIGGER_OUT:
            response->value = core->trigger_out_snapshot[command->endpoint - METOO_EP_TRIGGER_OUT_BASE];
            break;
        case METOO_OP_WRITE_REGISTER:
            core->register_address = command->address;
            core->register_value = command->data;
            break;
        case METOO_OP_READ_REGISTER:
            if (core->register_address == command->address)
                response->value = core->register_value;
            break;
        case METOO_OP_WRITE_TO_PIPE_IN:
        case METOO_OP_WRITE_TO_BT_PIPE_IN:
            index = PipeInIndex(command->endpoint);
            if (tx_size > METOO_FX3_MOCK_MAX_DATA_BYTES) {
                response->status = METOO_STATUS_UNSUPPORTED;
                break;
            }
            if (tx_size != 0u) memcpy(core->pipe_in_data[index], tx_data, tx_size);
            core->pipe_in_size[index] = tx_size;
            response->transferred = (uint32_t)tx_size;
            if (tx_size != command->length) response->status = METOO_STATUS_SHORT_TRANSFER;
            break;
        case METOO_OP_READ_FROM_PIPE_OUT:
        case METOO_OP_READ_FROM_BT_PIPE_OUT:
            index = PipeOutIndex(command->endpoint);
            actual = core->pipe_out_size[index] < rx_size ? core->pipe_out_size[index] : rx_size;
            if (actual != 0u) memcpy(rx_data, core->pipe_out_data[index], actual);
            response->transferred = (uint32_t)actual;
            if (actual != rx_size) response->status = METOO_STATUS_SHORT_TRANSFER;
            break;
        case METOO_OP_GET_DEVICE_INFO:
            response->value = (METOO_PROTOCOL_VERSION_MAJOR << 8) |
                              METOO_PROTOCOL_VERSION_MINOR;
            break;
        case METOO_OP_IS_FRONTPANEL_ENABLED:
            response->value = core->front_panel_enabled ? 1u : 0u;
            break;
        case METOO_OP_RESET_FPGA:
            ++core->reset_count;
            memset(core->wire_in_staging, 0, sizeof(core->wire_in_staging));
            memset(core->wire_in_committed, 0, sizeof(core->wire_in_committed));
            memset(core->wire_out_snapshot, 0, sizeof(core->wire_out_snapshot));
            memset(core->trigger_in_last, 0, sizeof(core->trigger_in_last));
            memset(core->trigger_out_snapshot, 0, sizeof(core->trigger_out_snapshot));
            break;
        case METOO_OP_CONFIGURE_BEGIN:
            if (tx_size > METOO_FX3_MOCK_MAX_DATA_BYTES) {
                response->status = METOO_STATUS_UNSUPPORTED;
                break;
            }
            if (tx_size != 0u) memcpy(core->configured_bitstream, tx_data, tx_size);
            core->configured_size = tx_size;
            core->fpga_configured = 0;
            response->transferred = (uint32_t)tx_size;
            if (tx_size != command->length) response->status = METOO_STATUS_SHORT_TRANSFER;
            break;
        case METOO_OP_CONFIGURE_END:
            if (core->configured_size == 0u) response->status = METOO_STATUS_INVALID_STATE;
            else core->fpga_configured = 1;
            break;
        default:
            response->status = METOO_STATUS_INVALID_COMMAND;
            break;
    }
    return METOO_STATUS_OK;
}


static int MockAsyncIsTx(uint8_t op) {
    return op == METOO_OP_WRITE_TO_PIPE_IN ||
           op == METOO_OP_WRITE_TO_BT_PIPE_IN ||
           op == METOO_OP_CONFIGURE_BEGIN;
}

static int MockAsyncIsRx(uint8_t op) {
    return op == METOO_OP_READ_FROM_PIPE_OUT ||
           op == METOO_OP_READ_FROM_BT_PIPE_OUT;
}

static metoo_status_t MockAsyncBegin(void* context,
                                     const metoo_command_t* command) {
    metoo_fx3_mock_core_t* core = (metoo_fx3_mock_core_t*)context;
    if (core == NULL || command == NULL) return METOO_STATUS_INVALID_ARGUMENT;
    ++core->async_begin_calls;
    if (core->async_begin_delay != 0u) {
        --core->async_begin_delay;
        return METOO_STATUS_BUSY;
    }
    core->async_command = *command;
    core->async_tx_size = 0;
    core->async_rx_size = 0;
    return METOO_STATUS_OK;
}

static metoo_status_t MockAsyncWrite(void* context, const uint8_t* data,
                                     size_t size, size_t* actual) {
    metoo_fx3_mock_core_t* core = (metoo_fx3_mock_core_t*)context;
    if (core == NULL || actual == NULL || (size != 0u && data == NULL))
        return METOO_STATUS_INVALID_ARGUMENT;
    *actual = 0;
    if (size > METOO_FX3_MOCK_MAX_DATA_BYTES - core->async_tx_size)
        return METOO_STATUS_INVALID_ARGUMENT;
    if (size != 0u) memcpy(core->async_tx + core->async_tx_size, data, size);
    core->async_tx_size += size;
    *actual = size;
    return METOO_STATUS_OK;
}

static metoo_status_t MockAsyncRead(void* context, uint8_t* data,
                                    size_t capacity, size_t* actual) {
    metoo_fx3_mock_core_t* core = (metoo_fx3_mock_core_t*)context;
    const uint8_t* source;
    size_t available;
    size_t count;
    if (core == NULL || actual == NULL || (capacity != 0u && data == NULL))
        return METOO_STATUS_INVALID_ARGUMENT;
    *actual = 0;
    if (!MockAsyncIsRx(core->async_command.op)) return METOO_STATUS_INVALID_STATE;
    source = core->pipe_out_data[PipeOutIndex(core->async_command.endpoint)];
    available = core->pipe_out_size[PipeOutIndex(core->async_command.endpoint)];
    if (core->async_rx_size > available) return METOO_STATUS_PROTOCOL_ERROR;
    available -= core->async_rx_size;
    count = capacity < available ? capacity : available;
    if (count > METOO_FX3_MOCK_MAX_DATA_BYTES - core->async_rx_size)
        return METOO_STATUS_INVALID_ARGUMENT;
    if (count != 0u) {
        memcpy(data, source + core->async_rx_size, count);
        memcpy(core->async_rx + core->async_rx_size,
               source + core->async_rx_size, count);
    }
    core->async_rx_size += count;
    *actual = count;
    return count < capacity ? METOO_STATUS_SHORT_TRANSFER : METOO_STATUS_OK;
}

static metoo_status_t MockAsyncPollResponse(void* context,
                                            metoo_response_t* response) {
    metoo_fx3_mock_core_t* core = (metoo_fx3_mock_core_t*)context;
    const uint8_t* tx_data = NULL;
    uint8_t* rx_data = NULL;
    size_t tx_size = 0;
    size_t rx_size = 0;
    if (core == NULL || response == NULL) return METOO_STATUS_INVALID_ARGUMENT;
    if (core->async_response_delay != 0u) {
        --core->async_response_delay;
        return METOO_STATUS_BUSY;
    }
    if (MockAsyncIsTx(core->async_command.op)) {
        tx_data = core->async_tx;
        tx_size = core->async_tx_size;
    }
    if (MockAsyncIsRx(core->async_command.op)) {
        rx_data = core->async_rx;
        /* Preserve the requested length so the logical mock reports a short
         * transfer when fewer bytes were available from the endpoint. */
        rx_size = core->async_command.length;
    }
    ++core->async_execute_calls;
    return metoo_fx3_mock_execute(core, &core->async_command,
        tx_data, tx_size, rx_data, rx_size, response);
}

static void MockAsyncCancel(void* context) {
    metoo_fx3_mock_core_t* core = (metoo_fx3_mock_core_t*)context;
    if (core == NULL) return;
    ++core->async_cancel_calls;
    core->async_tx_size = 0;
    core->async_rx_size = 0;
}

metoo_fx3_async_transport_t metoo_fx3_mock_async_transport(
    metoo_fx3_mock_core_t* core) {
    metoo_fx3_async_transport_t transport;
    memset(&transport, 0, sizeof(transport));
    transport.context = core;
    transport.begin = MockAsyncBegin;
    transport.write = MockAsyncWrite;
    transport.read = MockAsyncRead;
    transport.poll_response = MockAsyncPollResponse;
    transport.cancel = MockAsyncCancel;
    return transport;
}
