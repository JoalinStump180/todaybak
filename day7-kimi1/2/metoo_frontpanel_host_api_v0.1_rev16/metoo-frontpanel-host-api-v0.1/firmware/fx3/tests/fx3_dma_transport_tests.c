#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "cyu3dma.h"
#include "metoo_fx3_dma_transport.h"

#define CHECK(expression) do { \
    if (!(expression)) { \
        printf("CHECK failed at line %d: %s\n", __LINE__, #expression); \
        return 1; \
    } \
} while (0)

#define ARRAY_SIZE(a) (sizeof(a) / sizeof((a)[0]))

typedef struct Fixture {
    metoo_fx3_dma_transport_t dma;
    metoo_fx3_dma_config_t config;
    metoo_fx3_async_transport_t transport;
    metoo_fx3_async_t executor;
} Fixture;

static Fixture fixture;

static metoo_command_t Command(uint8_t op, uint8_t endpoint, uint32_t length) {
    metoo_command_t command;
    memset(&command, 0, sizeof(command));
    command.op = op;
    command.endpoint = endpoint;
    command.length = length;
    command.sequence = 0x12345678u;
    return command;
}

static void EnableAll(metoo_fx3_dma_config_t* config) {
    config->wire_in_mask = UINT32_MAX;
    config->wire_out_mask = UINT32_MAX;
    config->trigger_in_mask = UINT32_MAX;
    config->trigger_out_mask = UINT32_MAX;
    config->pipe_in_mask = UINT32_MAX;
    config->pipe_out_mask = UINT32_MAX;
    config->bt_pipe_in_mask = UINT32_MAX;
    config->bt_pipe_out_mask = UINT32_MAX;
    config->register_enabled = 1;
}

static int Setup(int start) {
    memset(&fixture, 0, sizeof(fixture));
    fake_cypress_dma_reset();
    fixture.config = metoo_fx3_dma_default_config();
    EnableAll(&fixture.config);
    if (metoo_fx3_dma_init(&fixture.dma, &fixture.config) != METOO_STATUS_OK)
        return 1;
    fixture.transport = metoo_fx3_dma_async_transport(&fixture.dma);
    if (metoo_fx3_async_init(&fixture.executor, &fixture.transport, 100) !=
        METOO_STATUS_OK) return 1;
    if (start && metoo_fx3_dma_start(&fixture.dma) != CY_U3P_SUCCESS)
        return 1;
    return 0;
}

static metoo_status_t Submit(const metoo_command_t* command,
                             const uint8_t* tx_data, size_t tx_size,
                             uint8_t* rx_data, size_t rx_size) {
    return metoo_fx3_async_submit(&fixture.executor, command,
        tx_data, tx_size, rx_data, rx_size, 0);
}

static metoo_status_t Poll(void) {
    return metoo_fx3_async_poll(&fixture.executor, 0);
}

static void OfferResponse(uint8_t status, uint32_t transferred) {
    metoo_response_t response;
    uint8_t packet[METOO_RESPONSE_BYTES];
    memset(&response, 0, sizeof(response));
    response.status = status;
    response.sequence = fixture.executor.command.sequence;
    response.value = 0xA1B2C3D4u;
    response.transferred = transferred;
    if (metoo_response_encode(&response, packet, sizeof(packet)) == METOO_STATUS_OK)
        fake_cypress_dma_offer(&fixture.dma.response_channel, packet,
                               METOO_RESPONSE_BYTES, CY_U3P_DMA_BUFFER_EOP);
}

static int TestDefaultConfigAndInit(void) {
    metoo_fx3_dma_config_t config = metoo_fx3_dma_default_config();
    metoo_fx3_dma_transport_t dma;
    CHECK(config.command_socket == CY_U3P_PIB_SOCKET_0);
    CHECK(config.response_socket == CY_U3P_PIB_SOCKET_1);
    CHECK(config.pipe_in_socket == CY_U3P_PIB_SOCKET_2);
    CHECK(config.pipe_out_socket == CY_U3P_PIB_SOCKET_3);
    CHECK(config.usb_out_socket == CY_U3P_UIB_SOCKET_PROD_1);
    CHECK(config.usb_in_socket == CY_U3P_UIB_SOCKET_CONS_1);
    CHECK(config.command_buffer_size == 64 && config.command_buffer_count == 2);
    CHECK(config.pipe_buffer_size == 1024 && config.pipe_buffer_count == 4);
    CHECK(config.wire_in_mask == 0 && config.wire_out_mask == 0);
    CHECK(config.trigger_in_mask == 0 && config.trigger_out_mask == 0);
    CHECK(config.pipe_in_mask == 0 && config.pipe_out_mask == 0);
    CHECK(config.bt_pipe_in_mask == 0 && config.bt_pipe_out_mask == 0);
    CHECK(!config.register_enabled);
    CHECK(metoo_fx3_dma_init(NULL, &config) == METOO_STATUS_INVALID_ARGUMENT);
    CHECK(metoo_fx3_dma_init(&dma, NULL) == METOO_STATUS_INVALID_ARGUMENT);
    CHECK(metoo_fx3_dma_start(NULL) == CY_U3P_ERROR_BAD_ARGUMENT);
    CHECK(metoo_fx3_dma_last_error(NULL) == CY_U3P_ERROR_BAD_ARGUMENT);

    config.command_buffer_size = 16;
    CHECK(metoo_fx3_dma_init(&dma, &config) == METOO_STATUS_INVALID_ARGUMENT);
    config = metoo_fx3_dma_default_config();
    config.command_buffer_size = 48;
    config.command_buffer_count = 0;
    CHECK(metoo_fx3_dma_init(&dma, &config) == METOO_STATUS_INVALID_ARGUMENT);
    config = metoo_fx3_dma_default_config();
    config.pipe_buffer_size = 20;
    CHECK(metoo_fx3_dma_init(&dma, &config) == METOO_STATUS_INVALID_ARGUMENT);
    config = metoo_fx3_dma_default_config();
    config.pipe_buffer_count = 0;
    CHECK(metoo_fx3_dma_init(&dma, &config) == METOO_STATUS_INVALID_ARGUMENT);
    config = metoo_fx3_dma_default_config();
    config.pipe_out_socket = config.command_socket;
    CHECK(metoo_fx3_dma_init(&dma, &config) == METOO_STATUS_INVALID_ARGUMENT);
    CHECK(Setup(0) == 0);
    CHECK(fixture.dma.initialized && fixture.dma.created_mask == 0);
    CHECK(fixture.transport.context == &fixture.dma);
    CHECK(fixture.transport.validate != NULL && fixture.transport.begin != NULL);
    CHECK(fixture.transport.write != NULL && fixture.transport.read != NULL);
    CHECK(fixture.transport.poll_response != NULL && fixture.transport.cancel != NULL);
    return 0;
}

static int TestChannelLifecycle(void) {
    CHECK(Setup(1) == 0);
    CHECK(fixture.dma.created_mask == METOO_FX3_DMA_ALL_CHANNELS);
    CHECK(fixture.dma.active_mask == METOO_FX3_DMA_ALL_CHANNELS);
    CHECK(fake_cypress_dma_create_calls() == 4);
    CHECK(fixture.dma.command_channel.type == CY_U3P_DMA_TYPE_MANUAL_OUT);
    CHECK(fixture.dma.response_channel.type == CY_U3P_DMA_TYPE_MANUAL_IN);
    CHECK(fixture.dma.tx_channel.type == CY_U3P_DMA_TYPE_MANUAL);
    CHECK(fixture.dma.rx_channel.type == CY_U3P_DMA_TYPE_MANUAL);
    CHECK(fixture.dma.command_channel.config.prodSckId == CY_U3P_CPU_SOCKET_PROD);
    CHECK(fixture.dma.command_channel.config.consSckId == CY_U3P_PIB_SOCKET_0);
    CHECK(fixture.dma.response_channel.config.prodSckId == CY_U3P_PIB_SOCKET_1);
    CHECK(fixture.dma.response_channel.config.consSckId == CY_U3P_CPU_SOCKET_CONS);
    CHECK(fixture.dma.tx_channel.config.prodSckId == CY_U3P_UIB_SOCKET_PROD_1);
    CHECK(fixture.dma.tx_channel.config.consSckId == CY_U3P_PIB_SOCKET_2);
    CHECK(fixture.dma.rx_channel.config.prodSckId == CY_U3P_PIB_SOCKET_3);
    CHECK(fixture.dma.rx_channel.config.consSckId == CY_U3P_UIB_SOCKET_CONS_1);
    CHECK(fixture.dma.command_channel.config.size == 64);
    CHECK(fixture.dma.command_channel.config.count == 2);
    CHECK(fixture.dma.tx_channel.config.size == 1024);
    CHECK(fixture.dma.tx_channel.config.count == 4);
    CHECK(fixture.dma.command_channel.config.dmaMode == CY_U3P_DMA_MODE_BYTE);
    CHECK(fixture.dma.command_channel.last_xfer_count == 0);
    CHECK(fixture.dma.response_channel.last_xfer_count == 0);
    CHECK(fixture.dma.tx_channel.last_xfer_count == 0);
    CHECK(fixture.dma.rx_channel.last_xfer_count == 0);
    CHECK(fixture.dma.command_channel.set_xfer_calls == 1);
    CHECK(fixture.dma.response_channel.set_xfer_calls == 1);
    CHECK(fixture.dma.tx_channel.set_xfer_calls == 1);
    CHECK(fixture.dma.rx_channel.set_xfer_calls == 1);
    CHECK(metoo_fx3_dma_start(&fixture.dma) == CY_U3P_ERROR_FAILURE);
    metoo_fx3_dma_stop(&fixture.dma);
    CHECK(fixture.dma.created_mask == 0 && fixture.dma.active_mask == 0);
    CHECK(fixture.dma.command_channel.reset_calls == 1);
    CHECK(fixture.dma.response_channel.reset_calls == 1);
    CHECK(fixture.dma.tx_channel.reset_calls == 1);
    CHECK(fixture.dma.rx_channel.reset_calls == 1);
    CHECK(fixture.dma.command_channel.destroy_calls == 1);
    CHECK(fixture.dma.response_channel.destroy_calls == 1);
    CHECK(fixture.dma.tx_channel.destroy_calls == 1);
    CHECK(fixture.dma.rx_channel.destroy_calls == 1);
    metoo_fx3_dma_stop(&fixture.dma);
    CHECK(fixture.dma.command_channel.destroy_calls == 1);
    metoo_fx3_dma_stop(NULL);
    return 0;
}

static int TestStartFailureCleanup(void) {
    size_t failure_index;
    size_t channel_index;
    CyU3PDmaChannel* channels[4];
    for (failure_index = 0; failure_index < 4; ++failure_index) {
        CHECK(Setup(0) == 0);
        fake_cypress_dma_fail_create_at(failure_index, CY_U3P_ERROR_FAILURE);
        CHECK(metoo_fx3_dma_start(&fixture.dma) == CY_U3P_ERROR_FAILURE);
        CHECK(fake_cypress_dma_create_calls() == failure_index + 1u);
        CHECK(fixture.dma.created_mask == 0 && fixture.dma.active_mask == 0);
        CHECK(metoo_fx3_dma_last_error(&fixture.dma) == CY_U3P_ERROR_FAILURE);
        channels[0] = &fixture.dma.command_channel;
        channels[1] = &fixture.dma.response_channel;
        channels[2] = &fixture.dma.tx_channel;
        channels[3] = &fixture.dma.rx_channel;
        for (channel_index = 0; channel_index < 4; ++channel_index) {
            CHECK(channels[channel_index]->destroy_calls ==
                  (channel_index < failure_index ? 1u : 0u));
        }
    }

    CHECK(Setup(0) == 0);
    fixture.dma.response_channel.set_xfer_error = CY_U3P_ERROR_FAILURE;
    CHECK(metoo_fx3_dma_start(&fixture.dma) == CY_U3P_ERROR_FAILURE);
    CHECK(fixture.dma.command_channel.destroy_calls == 1);
    CHECK(fixture.dma.response_channel.destroy_calls == 1);
    CHECK(fixture.dma.command_channel.reset_calls == 1);
    CHECK(fixture.dma.response_channel.reset_calls == 0);
    CHECK(fake_cypress_dma_create_calls() == 2);
    CHECK(fixture.dma.created_mask == 0 && fixture.dma.active_mask == 0);
    return 0;
}

static int TestCapabilityValidation(void) {
    metoo_command_t command;
    metoo_fx3_async_transport_t transport;
    memset(&fixture, 0, sizeof(fixture));
    fake_cypress_dma_reset();
    fixture.config = metoo_fx3_dma_default_config();
    CHECK(metoo_fx3_dma_init(&fixture.dma, &fixture.config) == METOO_STATUS_OK);
    transport = metoo_fx3_dma_async_transport(&fixture.dma);
    command = Command(METOO_OP_SET_WIRE_IN, 0, 0);
    CHECK(transport.validate(transport.context, &command) == METOO_STATUS_UNSUPPORTED);
    command = Command(METOO_OP_GET_WIRE_OUT, 0x20, 0);
    CHECK(transport.validate(transport.context, &command) == METOO_STATUS_UNSUPPORTED);
    command = Command(METOO_OP_ACTIVATE_TRIGGER_IN, 0x40, 0);
    CHECK(transport.validate(transport.context, &command) == METOO_STATUS_UNSUPPORTED);
    command = Command(METOO_OP_GET_TRIGGER_OUT, 0x60, 0);
    CHECK(transport.validate(transport.context, &command) == METOO_STATUS_UNSUPPORTED);
    command = Command(METOO_OP_WRITE_REGISTER, 0, 0);
    CHECK(transport.validate(transport.context, &command) == METOO_STATUS_UNSUPPORTED);
    command = Command(METOO_OP_WRITE_TO_PIPE_IN, 0x80, 4);
    CHECK(transport.validate(transport.context, &command) == METOO_STATUS_UNSUPPORTED);
    command = Command(METOO_OP_READ_FROM_PIPE_OUT, 0xA0, 4);
    CHECK(transport.validate(transport.context, &command) == METOO_STATUS_UNSUPPORTED);
    command = Command(METOO_OP_WRITE_TO_BT_PIPE_IN, 0x80, 4);
    CHECK(transport.validate(transport.context, &command) == METOO_STATUS_UNSUPPORTED);
    command = Command(METOO_OP_READ_FROM_BT_PIPE_OUT, 0xA0, 4);
    CHECK(transport.validate(transport.context, &command) == METOO_STATUS_UNSUPPORTED);
    command = Command(METOO_OP_UPDATE_WIRE_INS, 0, 0);
    CHECK(transport.validate(transport.context, &command) == METOO_STATUS_OK);
    command.endpoint = 1;
    CHECK(transport.validate(transport.context, &command) == METOO_STATUS_INVALID_ARGUMENT);
    command = Command(METOO_OP_RESET_FPGA, 0, 0);
    CHECK(transport.validate(transport.context, &command) == METOO_STATUS_UNSUPPORTED);
    command = Command(METOO_OP_UPDATE_WIRE_INS, 0, 0);
    CHECK(transport.validate(NULL, &command) == METOO_STATUS_INVALID_ARGUMENT);
    CHECK(transport.validate(transport.context, NULL) == METOO_STATUS_INVALID_ARGUMENT);

    EnableAll(&fixture.dma.config);
    command = Command(METOO_OP_SET_WIRE_IN, 0x1F, 0);
    CHECK(transport.validate(transport.context, &command) == METOO_STATUS_OK);
    command = Command(METOO_OP_GET_WIRE_OUT, 0x3F, 0);
    CHECK(transport.validate(transport.context, &command) == METOO_STATUS_OK);
    command = Command(METOO_OP_ACTIVATE_TRIGGER_IN, 0x5F, 0);
    CHECK(transport.validate(transport.context, &command) == METOO_STATUS_OK);
    command = Command(METOO_OP_GET_TRIGGER_OUT, 0x7F, 0);
    CHECK(transport.validate(transport.context, &command) == METOO_STATUS_OK);
    command = Command(METOO_OP_READ_REGISTER, 0, 0);
    CHECK(transport.validate(transport.context, &command) == METOO_STATUS_OK);
    command = Command(METOO_OP_WRITE_TO_PIPE_IN, 0x80, 4);
    CHECK(transport.validate(transport.context, &command) == METOO_STATUS_OK);
    command.length = 6;
    CHECK(transport.validate(transport.context, &command) == METOO_STATUS_INVALID_ARGUMENT);
    command = Command(METOO_OP_READ_FROM_PIPE_OUT, 0xA0, 4);
    CHECK(transport.validate(transport.context, &command) == METOO_STATUS_OK);
    fixture.dma.config.pipe_in_mask = 0;
    fixture.dma.config.bt_pipe_in_mask = 1;
    command = Command(METOO_OP_WRITE_TO_PIPE_IN, 0x80, 4);
    CHECK(transport.validate(transport.context, &command) == METOO_STATUS_UNSUPPORTED);
    command.op = METOO_OP_WRITE_TO_BT_PIPE_IN;
    CHECK(transport.validate(transport.context, &command) == METOO_STATUS_OK);
    return 0;
}

static int TestCommandConversionAndEncoding(void) {
    uint8_t bytes[12] = {0};
    metoo_command_t decoded;
    metoo_command_t command = Command(METOO_OP_WRITE_TO_PIPE_IN, 0x80, sizeof(bytes));
    command.data = 0x11223344u;
    CHECK(Setup(1) == 0);
    CHECK(Submit(&command, bytes, sizeof(bytes), NULL, 0) == METOO_STATUS_OK);
    CHECK(Poll() == METOO_STATUS_OK);
    CHECK(fixture.dma.command_channel.committed_count == METOO_COMMAND_BYTES);
    CHECK(fixture.dma.command_channel.last_wait_option == CYU3P_NO_WAIT);
    CHECK(metoo_command_decode(fixture.dma.command_channel.committed,
        METOO_COMMAND_BYTES, &decoded) == METOO_STATUS_OK);
    CHECK(decoded.op == command.op && decoded.endpoint == command.endpoint);
    CHECK(decoded.sequence == command.sequence && decoded.length == 3);
    CHECK(decoded.data == 0x11223344u);
    metoo_fx3_async_cancel(&fixture.executor);

    command = Command(METOO_OP_WRITE_TO_BT_PIPE_IN, 0x81, 8);
    command.data = 2;
    command.sequence = 0x89ABCDEFu;
    CHECK(Submit(&command, bytes, 8, NULL, 0) == METOO_STATUS_OK);
    CHECK(Poll() == METOO_STATUS_OK);
    CHECK(metoo_command_decode(fixture.dma.command_channel.committed +
        fixture.dma.command_channel.committed_total - METOO_COMMAND_BYTES,
        METOO_COMMAND_BYTES, &decoded) == METOO_STATUS_OK);
    CHECK(decoded.length == 2 && decoded.data == 2);
    CHECK(decoded.sequence == 0x89ABCDEFu);
    metoo_fx3_async_cancel(&fixture.executor);

    command = Command(METOO_OP_READ_FROM_BT_PIPE_OUT, 0xA1, 12);
    command.data = 1;
    CHECK(Submit(&command, NULL, 0, bytes, sizeof(bytes)) == METOO_STATUS_OK);
    CHECK(Poll() == METOO_STATUS_OK);
    CHECK(metoo_command_decode(fixture.dma.command_channel.committed +
        fixture.dma.command_channel.committed_total - METOO_COMMAND_BYTES,
        METOO_COMMAND_BYTES, &decoded) == METOO_STATUS_OK);
    CHECK(decoded.length == 3 && decoded.data == 1);
    metoo_fx3_async_cancel(&fixture.executor);
    return 0;
}

static int TestCommandBufferErrors(void) {
    metoo_command_t command = Command(METOO_OP_UPDATE_WIRE_INS, 0, 0);
    CHECK(Setup(1) == 0);
    fixture.dma.command_channel.next_ready = 1;
    fixture.dma.command_channel.next.size = 16;
    fixture.dma.command_channel.next.buffer = fixture.dma.command_channel.storage;
    CHECK(fixture.transport.begin(fixture.transport.context, &command) ==
          METOO_STATUS_PROTOCOL_ERROR);
    CHECK(fixture.dma.command_channel.discard_calls == 1);
    CHECK(fixture.dma.command_channel.commit_calls == 0);
    CHECK(!fixture.dma.command_channel.get_pending);

    CHECK(Setup(1) == 0);
    CHECK(Submit(&command, NULL, 0, NULL, 0) == METOO_STATUS_OK);
    fixture.dma.command_channel.get_error = CY_U3P_ERROR_TIMEOUT;
    CHECK(Poll() == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_get_state(&fixture.executor) == METOO_FX3_ASYNC_BEGIN);
    CHECK(metoo_fx3_dma_last_error(&fixture.dma) == CY_U3P_SUCCESS);
    CHECK(fixture.dma.command_channel.commit_calls == 0);
    fixture.dma.command_channel.get_error = CY_U3P_SUCCESS;
    CHECK(Poll() == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_get_state(&fixture.executor) == METOO_FX3_ASYNC_RESPONSE);
    metoo_fx3_async_cancel(&fixture.executor);

    CHECK(Setup(1) == 0);
    CHECK(Submit(&command, NULL, 0, NULL, 0) == METOO_STATUS_OK);
    fixture.dma.command_channel.get_error = CY_U3P_ERROR_FAILURE;
    CHECK(Poll() == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_response_ready(&fixture.executor));
    CHECK(fixture.executor.response.status == METOO_STATUS_IO_ERROR);
    CHECK(metoo_fx3_dma_last_error(&fixture.dma) == CY_U3P_ERROR_FAILURE);
    return 0;
}

static int StartControl(void) {
    metoo_command_t command = Command(METOO_OP_UPDATE_WIRE_OUTS, 0, 0);
    if (Submit(&command, NULL, 0, NULL, 0) != METOO_STATUS_OK) return 1;
    return Poll() == METOO_STATUS_OK ? 0 : 1;
}

static int TestResponseDecodingAndErrors(void) {
    metoo_response_t response;
    uint8_t malformed[METOO_RESPONSE_BYTES] = {0};
    CHECK(Setup(1) == 0 && StartControl() == 0);
    CHECK(Poll() == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_get_state(&fixture.executor) == METOO_FX3_ASYNC_RESPONSE);
    CHECK(fixture.dma.response_channel.last_wait_option == CYU3P_NO_WAIT);
    OfferResponse(METOO_STATUS_OK, 0);
    CHECK(Poll() == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_get_response(&fixture.executor, &response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_OK && response.value == 0xA1B2C3D4u);
    CHECK(response.sequence == 0x12345678u);
    CHECK(fixture.dma.response_channel.discard_calls == 1);

    CHECK(Setup(1) == 0 && StartControl() == 0);
    fake_cypress_dma_offer(&fixture.dma.response_channel, malformed, 15,
                           CY_U3P_DMA_BUFFER_EOP);
    CHECK(Poll() == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_get_response(&fixture.executor, &response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_PROTOCOL_ERROR);
    CHECK(fixture.dma.response_channel.discard_calls == 1);

    CHECK(Setup(1) == 0 && StartControl() == 0);
    fake_cypress_dma_offer(&fixture.dma.response_channel, malformed,
                           METOO_RESPONSE_BYTES, CY_U3P_DMA_BUFFER_EOP);
    CHECK(Poll() == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_get_response(&fixture.executor, &response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_PROTOCOL_ERROR);
    CHECK(fixture.dma.response_channel.discard_calls == 1);

    CHECK(Setup(1) == 0 && StartControl() == 0);
    fixture.dma.response_channel.get_error = CY_U3P_ERROR_FAILURE;
    CHECK(Poll() == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_get_response(&fixture.executor, &response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_IO_ERROR);
    CHECK(metoo_fx3_dma_last_error(&fixture.dma) == CY_U3P_ERROR_FAILURE);

    CHECK(Setup(1) == 0 && StartControl() == 0);
    fixture.dma.response_channel.discard_error = CY_U3P_ERROR_FAILURE;
    OfferResponse(METOO_STATUS_OK, 0);
    CHECK(Poll() == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_get_response(&fixture.executor, &response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_IO_ERROR);
    return 0;
}

static int TestPipeInZeroCopyMultiBuffer(void) {
    static const uint8_t host_bytes[8] = {
        0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA
    };
    static const uint8_t usb_first[4] = {0, 1, 2, 3};
    static const uint8_t usb_second[4] = {4, 5, 6, 7};
    static const uint8_t expected[8] = {0, 1, 2, 3, 4, 5, 6, 7};
    metoo_response_t response;
    metoo_command_t command = Command(METOO_OP_WRITE_TO_PIPE_IN, 0x80, 8);
    CHECK(Setup(1) == 0);
    CHECK(Submit(&command, host_bytes, sizeof(host_bytes), NULL, 0) == METOO_STATUS_OK);
    CHECK(Poll() == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_get_state(&fixture.executor) == METOO_FX3_ASYNC_TX);

    /* No USB producer buffer means no commit and no forward progress. */
    CHECK(Poll() == METOO_STATUS_OK);
    CHECK(fixture.dma.tx_channel.commit_calls == 0);
    CHECK(metoo_fx3_async_tx_offset(&fixture.executor) == 0);
    CHECK(fixture.dma.tx_channel.last_wait_option == CYU3P_NO_WAIT);

    fake_cypress_dma_offer(&fixture.dma.tx_channel, usb_first, 4, 0);
    CHECK(Poll() == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_get_state(&fixture.executor) == METOO_FX3_ASYNC_TX);
    CHECK(metoo_fx3_async_tx_offset(&fixture.executor) == 4);
    CHECK(fixture.dma.tx_channel.committed_count == 4);
    CHECK(memcmp(fixture.dma.tx_channel.committed, usb_first, 4) == 0);
    CHECK(fixture.dma.tx_channel.committed_status == 0);

    fake_cypress_dma_offer(&fixture.dma.tx_channel, usb_second, 4,
                           CY_U3P_DMA_BUFFER_EOP);
    CHECK(Poll() == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_get_state(&fixture.executor) == METOO_FX3_ASYNC_RESPONSE);
    CHECK(metoo_fx3_async_tx_offset(&fixture.executor) == 8);
    CHECK(fixture.dma.tx_channel.committed_total == 8);
    CHECK(memcmp(fixture.dma.tx_channel.committed, expected, 8) == 0);
    CHECK(fixture.dma.tx_channel.committed_status ==
          (CY_U3P_DMA_BUFFER_EOP & CY_U3P_DMA_BUFFER_STATUS_WRITE_MASK));
    OfferResponse(METOO_STATUS_OK, 8);
    CHECK(Poll() == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_get_response(&fixture.executor, &response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_OK && response.transferred == 8);
    return 0;
}

static int TestPipeInShortAndOversize(void) {
    static const uint8_t host_bytes[8] = {0};
    static const uint8_t usb_short[3] = {9, 8, 7};
    static const uint8_t usb_long[9] = {0, 1, 2, 3, 4, 5, 6, 7, 8};
    metoo_response_t response;
    metoo_command_t command = Command(METOO_OP_WRITE_TO_PIPE_IN, 0x80, 8);
    CHECK(Setup(1) == 0);
    CHECK(Submit(&command, host_bytes, sizeof(host_bytes), NULL, 0) == METOO_STATUS_OK);
    CHECK(Poll() == METOO_STATUS_OK);
    fake_cypress_dma_offer(&fixture.dma.tx_channel, usb_short, 3,
                           CY_U3P_DMA_BUFFER_EOP);
    CHECK(Poll() == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_get_state(&fixture.executor) == METOO_FX3_ASYNC_RESPONSE);
    CHECK(metoo_fx3_async_tx_offset(&fixture.executor) == 3);
    CHECK(fixture.dma.tx_channel.committed_count == 3);
    OfferResponse(METOO_STATUS_SHORT_TRANSFER, 3);
    CHECK(Poll() == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_get_response(&fixture.executor, &response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_SHORT_TRANSFER && response.transferred == 3);

    CHECK(Setup(1) == 0);
    CHECK(Submit(&command, host_bytes, sizeof(host_bytes), NULL, 0) == METOO_STATUS_OK);
    CHECK(Poll() == METOO_STATUS_OK);
    fake_cypress_dma_offer(&fixture.dma.tx_channel, usb_long, 9, 0);
    CHECK(Poll() == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_get_response(&fixture.executor, &response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_PROTOCOL_ERROR);
    CHECK(fixture.dma.tx_channel.discard_calls == 1);
    CHECK(fixture.dma.tx_channel.commit_calls == 0);
    return 0;
}

static int TestPipeOutBackpressureMultiBuffer(void) {
    static const uint8_t gpif_first[4] = {10, 11, 12, 13};
    static const uint8_t gpif_second[4] = {20, 21, 22, 23};
    static const uint8_t expected[8] = {10, 11, 12, 13, 20, 21, 22, 23};
    uint8_t host_token[8];
    metoo_response_t response;
    metoo_command_t command = Command(METOO_OP_READ_FROM_PIPE_OUT, 0xA0, 8);
    memset(host_token, 0xCC, sizeof(host_token));
    CHECK(Setup(1) == 0);
    CHECK(Submit(&command, NULL, 0, host_token, sizeof(host_token)) == METOO_STATUS_OK);
    CHECK(Poll() == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_get_state(&fixture.executor) == METOO_FX3_ASYNC_RX);

    /* A pending USB request must remain uncommitted until GPIF supplies data. */
    CHECK(Poll() == METOO_STATUS_OK);
    CHECK(fixture.dma.rx_channel.get_calls == 1);
    CHECK(fixture.dma.rx_channel.commit_calls == 0);
    CHECK(fixture.dma.rx_channel.committed_total == 0);
    CHECK(metoo_fx3_async_rx_offset(&fixture.executor) == 0);
    CHECK(fixture.dma.rx_channel.last_wait_option == CYU3P_NO_WAIT);
    CHECK(metoo_fx3_async_get_state(&fixture.executor) == METOO_FX3_ASYNC_RX);

    fake_cypress_dma_offer(&fixture.dma.rx_channel, gpif_first, 4, 0);
    CHECK(Poll() == METOO_STATUS_OK);
    CHECK(fixture.dma.rx_channel.commit_calls == 1);
    CHECK(fixture.dma.rx_channel.committed_total == 4);
    CHECK(memcmp(fixture.dma.rx_channel.committed, gpif_first, 4) == 0);
    CHECK(metoo_fx3_async_rx_offset(&fixture.executor) == 4);
    CHECK(metoo_fx3_async_get_state(&fixture.executor) == METOO_FX3_ASYNC_RX);
    CHECK(host_token[0] == 0xCC && host_token[7] == 0xCC);

    CHECK(Poll() == METOO_STATUS_OK);
    CHECK(fixture.dma.rx_channel.commit_calls == 1);
    CHECK(metoo_fx3_async_rx_offset(&fixture.executor) == 4);
    fake_cypress_dma_offer(&fixture.dma.rx_channel, gpif_second, 4,
                           CY_U3P_DMA_BUFFER_EOP);
    CHECK(Poll() == METOO_STATUS_OK);
    CHECK(fixture.dma.rx_channel.commit_calls == 2);
    CHECK(fixture.dma.rx_channel.committed_total == 8);
    CHECK(memcmp(fixture.dma.rx_channel.committed, expected, 8) == 0);
    CHECK(metoo_fx3_async_rx_offset(&fixture.executor) == 8);
    CHECK(metoo_fx3_async_get_state(&fixture.executor) == METOO_FX3_ASYNC_RESPONSE);
    CHECK(host_token[0] == 0xCC && host_token[7] == 0xCC);
    OfferResponse(METOO_STATUS_OK, 8);
    CHECK(Poll() == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_get_response(&fixture.executor, &response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_OK && response.transferred == 8);
    return 0;
}

static int TestPipeOutShortOversizeAndErrors(void) {
    static const uint8_t gpif_short[3] = {4, 5, 6};
    static const uint8_t gpif_long[9] = {0, 1, 2, 3, 4, 5, 6, 7, 8};
    uint8_t host_token[8] = {0};
    metoo_response_t response;
    metoo_command_t command = Command(METOO_OP_READ_FROM_PIPE_OUT, 0xA0, 8);
    CHECK(Setup(1) == 0);
    CHECK(Submit(&command, NULL, 0, host_token, sizeof(host_token)) == METOO_STATUS_OK);
    CHECK(Poll() == METOO_STATUS_OK);
    fake_cypress_dma_offer(&fixture.dma.rx_channel, gpif_short, 3,
                           CY_U3P_DMA_BUFFER_EOP);
    CHECK(Poll() == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_get_state(&fixture.executor) == METOO_FX3_ASYNC_RESPONSE);
    CHECK(metoo_fx3_async_rx_offset(&fixture.executor) == 3);
    CHECK(fixture.dma.rx_channel.committed_count == 3);
    OfferResponse(METOO_STATUS_SHORT_TRANSFER, 3);
    CHECK(Poll() == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_get_response(&fixture.executor, &response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_SHORT_TRANSFER && response.transferred == 3);

    CHECK(Setup(1) == 0);
    CHECK(Submit(&command, NULL, 0, host_token, sizeof(host_token)) == METOO_STATUS_OK);
    CHECK(Poll() == METOO_STATUS_OK);
    fake_cypress_dma_offer(&fixture.dma.rx_channel, gpif_long, 9, 0);
    CHECK(Poll() == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_get_response(&fixture.executor, &response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_PROTOCOL_ERROR);
    CHECK(fixture.dma.rx_channel.discard_calls == 1);
    CHECK(fixture.dma.rx_channel.commit_calls == 0);

    CHECK(Setup(1) == 0);
    CHECK(Submit(&command, NULL, 0, host_token, sizeof(host_token)) == METOO_STATUS_OK);
    CHECK(Poll() == METOO_STATUS_OK);
    fixture.dma.rx_channel.get_error = CY_U3P_ERROR_FAILURE;
    CHECK(Poll() == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_get_response(&fixture.executor, &response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_IO_ERROR);
    CHECK(fixture.dma.rx_channel.commit_calls == 0);

    CHECK(Setup(1) == 0);
    CHECK(Submit(&command, NULL, 0, host_token, sizeof(host_token)) == METOO_STATUS_OK);
    CHECK(Poll() == METOO_STATUS_OK);
    fixture.dma.rx_channel.commit_error = CY_U3P_ERROR_FAILURE;
    fake_cypress_dma_offer(&fixture.dma.rx_channel, gpif_short, 3,
                           CY_U3P_DMA_BUFFER_EOP);
    CHECK(Poll() == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_get_response(&fixture.executor, &response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_IO_ERROR);
    CHECK(fixture.dma.rx_channel.commit_calls == 1);
    CHECK(fixture.dma.rx_channel.committed_total == 0);
    return 0;
}

static int TestCancellationResetAndReuse(void) {
    metoo_command_t command = Command(METOO_OP_UPDATE_WIRE_INS, 0, 0);
    CHECK(Setup(1) == 0 && StartControl() == 0);
    metoo_fx3_async_cancel(&fixture.executor);
    CHECK(metoo_fx3_async_get_state(&fixture.executor) == METOO_FX3_ASYNC_IDLE);
    CHECK(fixture.dma.active_mask == METOO_FX3_DMA_ALL_CHANNELS);
    CHECK(fixture.dma.command_channel.reset_calls == 1);
    CHECK(fixture.dma.response_channel.reset_calls == 1);
    CHECK(fixture.dma.tx_channel.reset_calls == 1);
    CHECK(fixture.dma.rx_channel.reset_calls == 1);
    CHECK(fixture.dma.command_channel.set_xfer_calls == 2);
    CHECK(fixture.dma.response_channel.set_xfer_calls == 2);
    CHECK(fixture.dma.tx_channel.set_xfer_calls == 2);
    CHECK(fixture.dma.rx_channel.set_xfer_calls == 2);
    CHECK(metoo_fx3_dma_last_error(&fixture.dma) == CY_U3P_SUCCESS);

    command.sequence = 99;
    CHECK(Submit(&command, NULL, 0, NULL, 0) == METOO_STATUS_OK);
    CHECK(Poll() == METOO_STATUS_OK);
    CHECK(fixture.dma.command_channel.committed_count == METOO_COMMAND_BYTES);
    metoo_fx3_async_cancel(&fixture.executor);
    metoo_fx3_dma_stop(&fixture.dma);
    CHECK(fixture.transport.begin(fixture.transport.context, &command) ==
          METOO_STATUS_INVALID_STATE);

    CHECK(Setup(1) == 0 && StartControl() == 0);
    fixture.dma.tx_channel.reset_error = CY_U3P_ERROR_FAILURE;
    metoo_fx3_async_cancel(&fixture.executor);
    CHECK(metoo_fx3_dma_last_error(&fixture.dma) == CY_U3P_ERROR_FAILURE);
    CHECK(fixture.transport.begin(fixture.transport.context, &command) ==
          METOO_STATUS_INVALID_STATE);
    return 0;
}

int main(void) {
    static int (*const tests[])(void) = {
        TestDefaultConfigAndInit,
        TestChannelLifecycle,
        TestStartFailureCleanup,
        TestCapabilityValidation,
        TestCommandConversionAndEncoding,
        TestCommandBufferErrors,
        TestResponseDecodingAndErrors,
        TestPipeInZeroCopyMultiBuffer,
        TestPipeInShortAndOversize,
        TestPipeOutBackpressureMultiBuffer,
        TestPipeOutShortOversizeAndErrors,
        TestCancellationResetAndReuse
    };
    size_t index;
    for (index = 0; index < ARRAY_SIZE(tests); ++index) {
        if (tests[index]() != 0) return 1;
    }
    printf("metoo_fx3_dma_transport_tests: PASS (%u groups)\n",
           (unsigned)ARRAY_SIZE(tests));
    return 0;
}
