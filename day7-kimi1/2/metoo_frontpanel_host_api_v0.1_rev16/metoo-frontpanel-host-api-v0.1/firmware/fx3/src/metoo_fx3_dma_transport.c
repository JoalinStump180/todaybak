#include "metoo_fx3_dma_transport.h"

#include <string.h>

#include "cyu3error.h"
#include "cyu3os.h"

static int IsPipeOperation(uint8_t op) {
    return op == METOO_OP_WRITE_TO_PIPE_IN ||
           op == METOO_OP_READ_FROM_PIPE_OUT ||
           op == METOO_OP_WRITE_TO_BT_PIPE_IN ||
           op == METOO_OP_READ_FROM_BT_PIPE_OUT;
}

static int EndpointEnabled(uint32_t mask, uint8_t endpoint, uint8_t base) {
    const uint8_t index = (uint8_t)(endpoint - base);
    return index < 32u && (mask & ((uint32_t)1u << index)) != 0u;
}

static metoo_status_t ValidateCapabilities(void* context,
                                            const metoo_command_t* command) {
    const metoo_fx3_dma_config_t* config = (const metoo_fx3_dma_config_t*)context;
    if (config == NULL || command == NULL) return METOO_STATUS_INVALID_ARGUMENT;

    switch (command->op) {
        case METOO_OP_SET_WIRE_IN:
            if (!EndpointEnabled(config->wire_in_mask, command->endpoint,
                                 METOO_EP_WIRE_IN_BASE)) return METOO_STATUS_UNSUPPORTED;
            break;
        case METOO_OP_GET_WIRE_OUT:
            if (!EndpointEnabled(config->wire_out_mask, command->endpoint,
                                 METOO_EP_WIRE_OUT_BASE)) return METOO_STATUS_UNSUPPORTED;
            break;
        case METOO_OP_ACTIVATE_TRIGGER_IN:
            if (!EndpointEnabled(config->trigger_in_mask, command->endpoint,
                                 METOO_EP_TRIGGER_IN_BASE)) return METOO_STATUS_UNSUPPORTED;
            break;
        case METOO_OP_GET_TRIGGER_OUT:
            if (!EndpointEnabled(config->trigger_out_mask, command->endpoint,
                                 METOO_EP_TRIGGER_OUT_BASE)) return METOO_STATUS_UNSUPPORTED;
            break;
        case METOO_OP_UPDATE_WIRE_INS:
        case METOO_OP_UPDATE_WIRE_OUTS:
        case METOO_OP_UPDATE_TRIGGER_OUTS:
            if (command->endpoint != 0u) return METOO_STATUS_INVALID_ARGUMENT;
            break;
        case METOO_OP_WRITE_REGISTER:
        case METOO_OP_READ_REGISTER:
            if (!config->register_enabled) return METOO_STATUS_UNSUPPORTED;
            break;
        case METOO_OP_WRITE_TO_PIPE_IN:
            if (!EndpointEnabled(config->pipe_in_mask, command->endpoint,
                                 METOO_EP_PIPE_IN_BASE)) return METOO_STATUS_UNSUPPORTED;
            break;
        case METOO_OP_READ_FROM_PIPE_OUT:
            if (!EndpointEnabled(config->pipe_out_mask, command->endpoint,
                                 METOO_EP_PIPE_OUT_BASE)) return METOO_STATUS_UNSUPPORTED;
            break;
        case METOO_OP_WRITE_TO_BT_PIPE_IN:
            if (!EndpointEnabled(config->bt_pipe_in_mask, command->endpoint,
                                 METOO_EP_PIPE_IN_BASE)) return METOO_STATUS_UNSUPPORTED;
            break;
        case METOO_OP_READ_FROM_BT_PIPE_OUT:
            if (!EndpointEnabled(config->bt_pipe_out_mask, command->endpoint,
                                 METOO_EP_PIPE_OUT_BASE)) return METOO_STATUS_UNSUPPORTED;
            break;
        default:
            /* Device-management operations never enter the four-bit core op. */
            return METOO_STATUS_UNSUPPORTED;
    }

    if (IsPipeOperation(command->op) &&
        command->length % METOO_PIPE_ALIGNMENT_BYTES != 0u)
        return METOO_STATUS_INVALID_ARGUMENT;
    return METOO_STATUS_OK;
}

static void RecordError(metoo_fx3_dma_transport_t* transport,
                        CyU3PReturnStatus_t status) {
    if (status != CY_U3P_SUCCESS && transport->last_error == CY_U3P_SUCCESS)
        transport->last_error = status;
}

static metoo_status_t MapStatus(metoo_fx3_dma_transport_t* transport,
                                CyU3PReturnStatus_t status) {
    if (status == CY_U3P_SUCCESS) return METOO_STATUS_OK;
    if (status == CY_U3P_ERROR_TIMEOUT) return METOO_STATUS_BUSY;
    RecordError(transport, status);
    return METOO_STATUS_IO_ERROR;
}

static int Ready(metoo_fx3_dma_transport_t* transport) {
    return transport != NULL && transport->initialized &&
           transport->active_mask == METOO_FX3_DMA_ALL_CHANNELS &&
           transport->last_error == CY_U3P_SUCCESS;
}

static void FillChannelConfig(CyU3PDmaChannelConfig_t* dma_config,
                              const metoo_fx3_dma_config_t* config,
                              CyU3PDmaSocketId_t producer,
                              CyU3PDmaSocketId_t consumer,
                              int pipe_channel) {
    memset(dma_config, 0, sizeof(*dma_config));
    dma_config->size = pipe_channel ? config->pipe_buffer_size
                                    : config->command_buffer_size;
    dma_config->count = pipe_channel ? config->pipe_buffer_count
                                     : config->command_buffer_count;
    dma_config->prodSckId = producer;
    dma_config->consSckId = consumer;
    dma_config->dmaMode = CY_U3P_DMA_MODE_BYTE;
    if (pipe_channel) {
        dma_config->notification = config->pipe_event_notification;
        dma_config->cb = config->pipe_event_callback;
    }
}

static CyU3PReturnStatus_t CreateOne(metoo_fx3_dma_transport_t* transport,
                                     uint8_t channel_bit,
                                     CyU3PDmaChannel* channel,
                                     CyU3PDmaType_t type,
                                     CyU3PDmaSocketId_t producer,
                                     CyU3PDmaSocketId_t consumer,
                                     int pipe_channel) {
    CyU3PDmaChannelConfig_t config;
    CyU3PReturnStatus_t status;
    FillChannelConfig(&config, &transport->config, producer, consumer, pipe_channel);
    status = CyU3PDmaChannelCreate(channel, type, &config);
    if (status != CY_U3P_SUCCESS) {
        RecordError(transport, status);
        return status;
    }
    transport->created_mask |= channel_bit;
    status = CyU3PDmaChannelSetXfer(channel, 0);
    if (status != CY_U3P_SUCCESS) {
        RecordError(transport, status);
        return status;
    }
    transport->active_mask |= channel_bit;
    return CY_U3P_SUCCESS;
}

metoo_fx3_dma_config_t metoo_fx3_dma_default_config(void) {
    metoo_fx3_dma_config_t config;
    memset(&config, 0, sizeof(config));
    config.command_socket = CY_U3P_PIB_SOCKET_0;
    config.response_socket = CY_U3P_PIB_SOCKET_1;
    config.pipe_in_socket = CY_U3P_PIB_SOCKET_2;
    config.pipe_out_socket = CY_U3P_PIB_SOCKET_3;
    config.usb_out_socket = CY_U3P_UIB_SOCKET_PROD_1;
    config.usb_in_socket = CY_U3P_UIB_SOCKET_CONS_1;
    config.command_buffer_size = 64;
    config.command_buffer_count = 2;
    config.pipe_buffer_size = 1024;
    config.pipe_buffer_count = 4;
    return config;
}

metoo_status_t metoo_fx3_dma_init(
    metoo_fx3_dma_transport_t* transport,
    const metoo_fx3_dma_config_t* config) {
    if (transport == NULL || config == NULL) return METOO_STATUS_INVALID_ARGUMENT;
    if (config->command_buffer_size < 32u ||
        config->command_buffer_size % 16u != 0u ||
        config->pipe_buffer_size < 16u || config->pipe_buffer_size % 16u != 0u ||
        config->command_buffer_count == 0u || config->pipe_buffer_count == 0u ||
        config->command_socket == config->response_socket ||
        config->command_socket == config->pipe_in_socket ||
        config->command_socket == config->pipe_out_socket ||
        config->response_socket == config->pipe_in_socket ||
        config->response_socket == config->pipe_out_socket ||
        config->pipe_in_socket == config->pipe_out_socket) {
        return METOO_STATUS_INVALID_ARGUMENT;
    }
    memset(transport, 0, sizeof(*transport));
    transport->config = *config;
    transport->last_error = CY_U3P_SUCCESS;
    transport->initialized = 1;
    return METOO_STATUS_OK;
}

CyU3PReturnStatus_t metoo_fx3_dma_start(metoo_fx3_dma_transport_t* transport) {
    CyU3PReturnStatus_t status;
    if (transport == NULL || !transport->initialized)
        return CY_U3P_ERROR_BAD_ARGUMENT;
    if (transport->created_mask != 0u || transport->active_mask != 0u)
        return CY_U3P_ERROR_FAILURE;
    transport->last_error = CY_U3P_SUCCESS;

    status = CreateOne(transport, METOO_FX3_DMA_COMMAND_CHANNEL,
        &transport->command_channel, CY_U3P_DMA_TYPE_MANUAL_OUT,
        CY_U3P_CPU_SOCKET_PROD, transport->config.command_socket, 0);
    if (status == CY_U3P_SUCCESS)
        status = CreateOne(transport, METOO_FX3_DMA_RESPONSE_CHANNEL,
            &transport->response_channel, CY_U3P_DMA_TYPE_MANUAL_IN,
            transport->config.response_socket, CY_U3P_CPU_SOCKET_CONS, 0);
    if (status == CY_U3P_SUCCESS)
        status = CreateOne(transport, METOO_FX3_DMA_TX_CHANNEL,
            &transport->tx_channel, CY_U3P_DMA_TYPE_MANUAL,
            transport->config.usb_out_socket, transport->config.pipe_in_socket, 1);
    if (status == CY_U3P_SUCCESS)
        status = CreateOne(transport, METOO_FX3_DMA_RX_CHANNEL,
            &transport->rx_channel, CY_U3P_DMA_TYPE_MANUAL,
            transport->config.pipe_out_socket, transport->config.usb_in_socket, 1);
    if (status != CY_U3P_SUCCESS) metoo_fx3_dma_stop(transport);
    return status;
}

void metoo_fx3_dma_stop(metoo_fx3_dma_transport_t* transport) {
    CyU3PDmaChannel* channels[4];
    uint8_t bits[4];
    size_t index;
    if (transport == NULL) return;
    channels[0] = &transport->command_channel;
    channels[1] = &transport->response_channel;
    channels[2] = &transport->tx_channel;
    channels[3] = &transport->rx_channel;
    bits[0] = METOO_FX3_DMA_COMMAND_CHANNEL;
    bits[1] = METOO_FX3_DMA_RESPONSE_CHANNEL;
    bits[2] = METOO_FX3_DMA_TX_CHANNEL;
    bits[3] = METOO_FX3_DMA_RX_CHANNEL;

    for (index = 0; index < 4; ++index) {
        if ((transport->active_mask & bits[index]) != 0u)
            RecordError(transport, CyU3PDmaChannelReset(channels[index]));
        if ((transport->created_mask & bits[index]) != 0u)
            RecordError(transport, CyU3PDmaChannelDestroy(channels[index]));
    }
    transport->created_mask = 0;
    transport->active_mask = 0;
}

CyU3PReturnStatus_t metoo_fx3_dma_last_error(
    const metoo_fx3_dma_transport_t* transport) {
    return transport == NULL ? CY_U3P_ERROR_BAD_ARGUMENT : transport->last_error;
}

static metoo_status_t Begin(void* context, const metoo_command_t* command) {
    metoo_fx3_dma_transport_t* transport = (metoo_fx3_dma_transport_t*)context;
    metoo_command_t core_command;
    CyU3PDmaBuffer_t buffer;
    metoo_status_t status;
    if (command == NULL) return METOO_STATUS_INVALID_ARGUMENT;
    if (!Ready(transport)) return METOO_STATUS_INVALID_STATE;

    core_command = *command;
    if (IsPipeOperation(command->op)) core_command.length /= METOO_PIPE_ALIGNMENT_BYTES;
    status = MapStatus(transport, CyU3PDmaChannelGetBuffer(
        &transport->command_channel, &buffer, CYU3P_NO_WAIT));
    if (status != METOO_STATUS_OK) return status;
    if (buffer.size < METOO_COMMAND_BYTES) {
        (void)CyU3PDmaChannelDiscardBuffer(&transport->command_channel);
        return METOO_STATUS_PROTOCOL_ERROR;
    }
    status = metoo_command_encode(&core_command, buffer.buffer, METOO_COMMAND_BYTES);
    if (status != METOO_STATUS_OK) {
        (void)CyU3PDmaChannelDiscardBuffer(&transport->command_channel);
        return status;
    }
    status = MapStatus(transport, CyU3PDmaChannelCommitBuffer(
        &transport->command_channel, METOO_COMMAND_BYTES, 0));
    if (status != METOO_STATUS_OK)
        (void)CyU3PDmaChannelDiscardBuffer(&transport->command_channel);
    return status;
}

static metoo_status_t Write(void* context, const uint8_t* data, size_t size,
                            size_t* actual) {
    metoo_fx3_dma_transport_t* transport = (metoo_fx3_dma_transport_t*)context;
    CyU3PDmaBuffer_t buffer;
    metoo_status_t status;
    (void)data; /* Zero-copy: the USB producer owns the DMA buffer. */
    if (actual == NULL || (size != 0u && data == NULL))
        return METOO_STATUS_INVALID_ARGUMENT;
    *actual = 0;
    if (!Ready(transport)) return METOO_STATUS_INVALID_STATE;
    status = MapStatus(transport, CyU3PDmaChannelGetBuffer(
        &transport->tx_channel, &buffer, CYU3P_NO_WAIT));
    if (status != METOO_STATUS_OK) return status;
    if ((size_t)buffer.count > size) {
        (void)CyU3PDmaChannelDiscardBuffer(&transport->tx_channel);
        return METOO_STATUS_PROTOCOL_ERROR;
    }
    status = MapStatus(transport, CyU3PDmaChannelCommitBuffer(
        &transport->tx_channel, buffer.count,
        buffer.status & CY_U3P_DMA_BUFFER_STATUS_WRITE_MASK));
    if (status != METOO_STATUS_OK) return status;
    *actual = buffer.count;
    return (size_t)buffer.count < size &&
           (buffer.status & CY_U3P_DMA_BUFFER_EOP) != 0u
        ? METOO_STATUS_SHORT_TRANSFER : METOO_STATUS_OK;
}

static metoo_status_t Read(void* context, uint8_t* data, size_t capacity,
                           size_t* actual) {
    metoo_fx3_dma_transport_t* transport = (metoo_fx3_dma_transport_t*)context;
    CyU3PDmaBuffer_t buffer;
    metoo_status_t status;
    (void)data; /* Zero-copy: commit the GPIF buffer directly to the USB consumer. */
    if (actual == NULL || (capacity != 0u && data == NULL))
        return METOO_STATUS_INVALID_ARGUMENT;
    *actual = 0;
    if (!Ready(transport)) return METOO_STATUS_INVALID_STATE;
    status = MapStatus(transport, CyU3PDmaChannelGetBuffer(
        &transport->rx_channel, &buffer, CYU3P_NO_WAIT));
    if (status != METOO_STATUS_OK) return status;

    /* No USB buffer is committed until the GPIF producer has supplied data. */
    if ((size_t)buffer.count > capacity) {
        (void)CyU3PDmaChannelDiscardBuffer(&transport->rx_channel);
        return METOO_STATUS_PROTOCOL_ERROR;
    }
    status = MapStatus(transport, CyU3PDmaChannelCommitBuffer(
        &transport->rx_channel, buffer.count,
        buffer.status & CY_U3P_DMA_BUFFER_STATUS_WRITE_MASK));
    if (status != METOO_STATUS_OK) return status;
    *actual = buffer.count;
    return (size_t)buffer.count < capacity &&
           (buffer.status & CY_U3P_DMA_BUFFER_EOP) != 0u
        ? METOO_STATUS_SHORT_TRANSFER : METOO_STATUS_OK;
}

static metoo_status_t PollResponse(void* context, metoo_response_t* response) {
    metoo_fx3_dma_transport_t* transport = (metoo_fx3_dma_transport_t*)context;
    CyU3PDmaBuffer_t buffer;
    metoo_status_t status;
    if (response == NULL) return METOO_STATUS_INVALID_ARGUMENT;
    if (!Ready(transport)) return METOO_STATUS_INVALID_STATE;
    status = MapStatus(transport, CyU3PDmaChannelGetBuffer(
        &transport->response_channel, &buffer, CYU3P_NO_WAIT));
    if (status != METOO_STATUS_OK) return status;
    if (buffer.count != METOO_RESPONSE_BYTES) {
        (void)CyU3PDmaChannelDiscardBuffer(&transport->response_channel);
        return METOO_STATUS_PROTOCOL_ERROR;
    }
    status = metoo_response_decode(buffer.buffer, buffer.count, response);
    if (status != METOO_STATUS_OK) {
        (void)CyU3PDmaChannelDiscardBuffer(&transport->response_channel);
        return status;
    }
    return MapStatus(transport,
        CyU3PDmaChannelDiscardBuffer(&transport->response_channel));
}

static void Cancel(void* context) {
    metoo_fx3_dma_transport_t* transport = (metoo_fx3_dma_transport_t*)context;
    CyU3PDmaChannel* channels[4];
    uint8_t bits[4];
    size_t index;
    if (transport == NULL) return;
    channels[0] = &transport->command_channel;
    channels[1] = &transport->response_channel;
    channels[2] = &transport->tx_channel;
    channels[3] = &transport->rx_channel;
    bits[0] = METOO_FX3_DMA_COMMAND_CHANNEL;
    bits[1] = METOO_FX3_DMA_RESPONSE_CHANNEL;
    bits[2] = METOO_FX3_DMA_TX_CHANNEL;
    bits[3] = METOO_FX3_DMA_RX_CHANNEL;
    for (index = 0; index < 4; ++index) {
        if ((transport->active_mask & bits[index]) == 0u) continue;
        RecordError(transport, CyU3PDmaChannelReset(channels[index]));
        RecordError(transport, CyU3PDmaChannelSetXfer(channels[index], 0));
    }
}

metoo_fx3_async_transport_t metoo_fx3_dma_async_transport(
    metoo_fx3_dma_transport_t* transport) {
    metoo_fx3_async_transport_t async_transport;
    memset(&async_transport, 0, sizeof(async_transport));
    async_transport.context = transport;
    async_transport.validate = ValidateCapabilities;
    async_transport.begin = Begin;
    async_transport.write = Write;
    async_transport.read = Read;
    async_transport.poll_response = PollResponse;
    async_transport.cancel = Cancel;
    return async_transport;
}
