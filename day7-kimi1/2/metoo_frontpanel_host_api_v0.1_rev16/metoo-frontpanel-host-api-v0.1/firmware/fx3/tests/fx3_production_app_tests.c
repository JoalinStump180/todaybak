#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "fake_cypress.h"
#include "metoo_fx3_app.h"

#define CHECK(expression) do { \
    if (!(expression)) { \
        printf("CHECK failed at line %d: %s\n", __LINE__, #expression); \
        return 1; \
    } \
} while (0)

#define ARRAY_SIZE(a) (sizeof(a) / sizeof((a)[0]))
#define ENABLE_PIPE_IN  1
#define ENABLE_PIPE_OUT 2

typedef struct Fixture {
    metoo_fx3_app_t app;
    metoo_fx3_dma_transport_t dma;
    metoo_fx3_dma_config_t config;
} Fixture;

static uint32_t Setup0(uint8_t type, uint8_t request) {
    return (uint32_t)type | ((uint32_t)request << 8);
}

static uint32_t Setup1(uint16_t length) {
    return (uint32_t)length << 16;
}

static size_t EncodeCommand(uint8_t op, uint8_t endpoint, uint32_t sequence,
                            uint32_t length, uint8_t* output) {
    metoo_command_t command;
    memset(&command, 0, sizeof(command));
    command.op = op;
    command.endpoint = endpoint;
    command.sequence = sequence;
    command.length = length;
    return metoo_command_encode(&command, output, METOO_COMMAND_BYTES) == METOO_STATUS_OK
        ? METOO_COMMAND_BYTES : 0;
}

static int FixtureInit(Fixture* fixture, int enabled_pipes) {
    fake_cypress_reset();
    fake_cypress_dma_reset();
    memset(fixture, 0, sizeof(*fixture));
    fixture->config = metoo_fx3_dma_default_config();
    if ((enabled_pipes & ENABLE_PIPE_IN) != 0)
        fixture->config.pipe_in_mask = 1;
    if ((enabled_pipes & ENABLE_PIPE_OUT) != 0)
        fixture->config.pipe_out_mask = 1;
    CHECK(metoo_fx3_app_init_dma(&fixture->app, &fixture->dma,
                                 &fixture->config, 100) == METOO_STATUS_OK);
    CHECK(fixture->app.production_dma == CyTrue);
    CHECK(fixture->app.dma == &fixture->dma);
    CHECK(metoo_fx3_app_usb_init(&fixture->app) == CY_U3P_SUCCESS);
    CHECK(fake_cypress_dma_create_calls() == 0);
    CHECK(fake_cypress_state()->endpoint_event_callback == MetooFx3UsbEpEventCB);
    CHECK(fake_cypress_state()->endpoint_event_mask == CYU3P_USBEP_NAK_EVT);
    CHECK(fake_cypress_state()->out_endpoint_event_mask ==
          (1u << METOO_FX3_USB_BULK_OUT_EP));
    CHECK(fake_cypress_state()->in_endpoint_event_mask ==
          (1u << (METOO_FX3_USB_BULK_IN_EP & 0x7Fu)));
    MetooFx3UsbEventCB(CY_U3P_USB_EVENT_SETCONF, METOO_FX3_USB_CONFIGURATION);
    CHECK(metoo_fx3_app_is_active(&fixture->app));
    CHECK(fixture->dma.active_mask == METOO_FX3_DMA_ALL_CHANNELS);
    CHECK(fake_cypress_dma_create_calls() == 4);
    CHECK(fixture->dma.tx_channel.config.notification == CY_U3P_DMA_CB_PROD_EVENT);
    CHECK(fixture->dma.rx_channel.config.notification == CY_U3P_DMA_CB_PROD_EVENT);
    CHECK(fixture->dma.tx_channel.config.cb == MetooFx3DmaEventCB);
    CHECK(fixture->dma.rx_channel.config.cb == MetooFx3DmaEventCB);
    CHECK(fixture->dma.command_channel.config.notification == 0);
    CHECK(fixture->dma.response_channel.config.notification == 0);
    return 0;
}

static void FixtureShutdown(Fixture* fixture) {
    metoo_fx3_app_usb_shutdown(&fixture->app);
}

static int Submit(Fixture* fixture, uint8_t op, uint8_t endpoint,
                  uint32_t sequence, uint32_t length) {
    uint8_t packet[METOO_COMMAND_BYTES];
    (void)fixture;
    CHECK(EncodeCommand(op, endpoint, sequence, length, packet) == METOO_COMMAND_BYTES);
    fake_cypress_set_ep0_out(packet, sizeof(packet));
    CHECK(MetooFx3UsbSetupCB(
        Setup0(METOO_FX3_USB_VENDOR_DEVICE_OUT, METOO_USB_REQUEST_SUBMIT_COMMAND),
        Setup1(METOO_COMMAND_BYTES)) == CyTrue);
    return 0;
}

static int GetResponse(metoo_response_t* response) {
    CHECK(MetooFx3UsbSetupCB(
        Setup0(METOO_FX3_USB_VENDOR_DEVICE_IN, METOO_USB_REQUEST_GET_RESPONSE),
        Setup1(METOO_RESPONSE_BYTES)) == CyTrue);
    CHECK(metoo_response_decode(fake_cypress_state()->ep0_in,
        fake_cypress_state()->ep0_in_size, response) == METOO_STATUS_OK);
    return 0;
}

static void OfferResponse(Fixture* fixture, uint8_t status, uint32_t transferred) {
    metoo_response_t response;
    uint8_t packet[METOO_RESPONSE_BYTES];
    memset(&response, 0, sizeof(response));
    response.status = status;
    response.sequence = fixture->app.protocol.command.sequence;
    response.transferred = transferred;
    if (metoo_response_encode(&response, packet, sizeof(packet)) == METOO_STATUS_OK)
        fake_cypress_dma_offer(&fixture->dma.response_channel, packet,
                               METOO_RESPONSE_BYTES, CY_U3P_DMA_BUFFER_EOP);
}

static int TestControlCapabilitiesAndLifecycle(void) {
    Fixture fixture;
    metoo_response_t response;
    CHECK(metoo_fx3_app_init_dma(NULL, NULL, NULL, 0) == METOO_STATUS_INVALID_ARGUMENT);
    CHECK(FixtureInit(&fixture, 0) == 0);

    /* Safe defaults reject endpoint operations without committing a command. */
    CHECK(Submit(&fixture, METOO_OP_SET_WIRE_IN, 0, 1, 0) == 0);
    CHECK(metoo_fx3_app_poll(&fixture.app, 0) == METOO_STATUS_OK);
    CHECK(GetResponse(&response) == 0);
    CHECK(response.status == METOO_STATUS_UNSUPPORTED);
    CHECK(fixture.dma.command_channel.commit_calls == 0);

    /* Global update operations remain available and use the worker/DMA path. */
    CHECK(Submit(&fixture, METOO_OP_UPDATE_WIRE_INS, 0, 2, 0) == 0);
    CHECK(GetResponse(&response) == 0 && response.status == METOO_STATUS_BUSY);
    CHECK(metoo_fx3_app_poll(&fixture.app, 0) == METOO_STATUS_OK);
    CHECK(fixture.dma.command_channel.committed_count == METOO_COMMAND_BYTES);
    OfferResponse(&fixture, METOO_STATUS_OK, 0);
    CHECK(metoo_fx3_app_poll(&fixture.app, 0) == METOO_STATUS_OK);
    CHECK(GetResponse(&response) == 0);
    CHECK(response.status == METOO_STATUS_OK && response.sequence == 2);

    /* Repeated configuration tears down and recreates all four channels. */
    MetooFx3UsbEventCB(CY_U3P_USB_EVENT_SETCONF, METOO_FX3_USB_CONFIGURATION);
    CHECK(metoo_fx3_app_is_active(&fixture.app));
    CHECK(fixture.dma.command_channel.create_calls == 2);
    CHECK(fixture.dma.response_channel.create_calls == 2);
    CHECK(fixture.dma.tx_channel.create_calls == 2);
    CHECK(fixture.dma.rx_channel.create_calls == 2);
    MetooFx3UsbEventCB(CY_U3P_USB_EVENT_SETCONF, 0);
    CHECK(!metoo_fx3_app_is_active(&fixture.app));
    CHECK(fixture.dma.active_mask == 0 && fixture.dma.created_mask == 0);
    CHECK(!fake_cypress_state()->endpoint_configs[METOO_FX3_USB_BULK_OUT_EP].enable);
    MetooFx3UsbEventCB(CY_U3P_USB_EVENT_SETCONF, METOO_FX3_USB_CONFIGURATION);
    CHECK(metoo_fx3_app_is_active(&fixture.app));
    FixtureShutdown(&fixture);
    CHECK(fake_cypress_state()->usb_stop_calls == 1);
    CHECK(fixture.dma.active_mask == 0 && fixture.dma.created_mask == 0);
    return 0;
}

static int TestProductionPipeInMultiBuffer(void) {
    static const uint8_t first[4] = {0, 1, 2, 3};
    static const uint8_t second[4] = {4, 5, 6, 7};
    static const uint8_t expected[8] = {0, 1, 2, 3, 4, 5, 6, 7};
    Fixture fixture;
    metoo_command_t decoded;
    metoo_response_t response;
    CHECK(FixtureInit(&fixture, ENABLE_PIPE_IN) == 0);
    CHECK(Submit(&fixture, METOO_OP_WRITE_TO_PIPE_IN, 0x80, 0x0A, 8) == 0);
    CHECK(metoo_fx3_get_state(&fixture.app.protocol) == METOO_FX3_STATE_AWAIT_BULK_OUT);
    CHECK(metoo_fx3_app_poll(&fixture.app, 0) == METOO_STATUS_OK);
    CHECK(fixture.dma.command_channel.commit_calls == 0);

    /* The first USB producer event starts the job; the worker owns all DMA
     * GetBuffer/CommitBuffer calls and accepts later buffers without re-submit. */
    fake_cypress_dma_offer(&fixture.dma.tx_channel, first, 4, 0);
    CHECK(metoo_fx3_get_state(&fixture.app.protocol) == METOO_FX3_STATE_EXECUTING);
    CHECK(metoo_fx3_app_poll(&fixture.app, 0) == METOO_STATUS_OK);
    CHECK(fixture.dma.command_channel.commit_calls == 1);
    CHECK(metoo_command_decode(fixture.dma.command_channel.committed,
        METOO_COMMAND_BYTES, &decoded) == METOO_STATUS_OK);
    CHECK(decoded.op == METOO_OP_WRITE_TO_PIPE_IN && decoded.length == 2);
    CHECK(decoded.sequence == 0x0A);
    CHECK(metoo_fx3_app_poll(&fixture.app, 0) == METOO_STATUS_OK);
    CHECK(fixture.dma.tx_channel.committed_total == 4);
    fake_cypress_dma_offer(&fixture.dma.tx_channel, second, 4, CY_U3P_DMA_BUFFER_EOP);
    CHECK(fixture.dma.command_channel.commit_calls == 1);
    CHECK(metoo_fx3_app_poll(&fixture.app, 0) == METOO_STATUS_OK);
    CHECK(fixture.dma.tx_channel.committed_total == 8);
    CHECK(memcmp(fixture.dma.tx_channel.committed, expected, 8) == 0);
    CHECK(GetResponse(&response) == 0 && response.status == METOO_STATUS_BUSY);
    OfferResponse(&fixture, METOO_STATUS_OK, 8);
    CHECK(metoo_fx3_app_poll(&fixture.app, 0) == METOO_STATUS_OK);
    CHECK(GetResponse(&response) == 0);
    CHECK(response.status == METOO_STATUS_OK && response.transferred == 8);
    FixtureShutdown(&fixture);
    return 0;
}

static int TestProductionPipeOutBackpressure(void) {
    static const uint8_t first[4] = {10, 11, 12, 13};
    static const uint8_t second[4] = {20, 21, 22, 23};
    static const uint8_t expected[8] = {10, 11, 12, 13, 20, 21, 22, 23};
    Fixture fixture;
    metoo_response_t response;
    CHECK(FixtureInit(&fixture, ENABLE_PIPE_OUT) == 0);
    CHECK(Submit(&fixture, METOO_OP_READ_FROM_PIPE_OUT, 0xA0, 0x0B, 8) == 0);
    CHECK(metoo_fx3_get_state(&fixture.app.protocol) == METOO_FX3_STATE_EXECUTING);
    CHECK(fixture.app.protocol.async_rx_pending == 1);

    /* NAK is only a fallback notification and must not duplicate the prefetch. */
    MetooFx3UsbEpEventCB(CYU3P_USBEP_NAK_EVT, CY_U3P_SUPER_SPEED,
                         METOO_FX3_USB_BULK_IN_EP);
    CHECK(metoo_fx3_app_poll(&fixture.app, 0) == METOO_STATUS_OK);
    CHECK(fixture.dma.command_channel.commit_calls == 1);
    CHECK(metoo_fx3_app_poll(&fixture.app, 0) == METOO_STATUS_OK);
    CHECK(fixture.dma.rx_channel.commit_calls == 0);
    fake_cypress_dma_offer(&fixture.dma.rx_channel, first, 4, 0);
    CHECK(metoo_fx3_app_poll(&fixture.app, 0) == METOO_STATUS_OK);
    CHECK(fixture.dma.rx_channel.committed_total == 4);
    CHECK(metoo_fx3_app_poll(&fixture.app, 0) == METOO_STATUS_OK);
    CHECK(fixture.dma.rx_channel.commit_calls == 1);
    fake_cypress_dma_offer(&fixture.dma.rx_channel, second, 4, CY_U3P_DMA_BUFFER_EOP);
    CHECK(metoo_fx3_app_poll(&fixture.app, 0) == METOO_STATUS_OK);
    CHECK(fixture.dma.rx_channel.committed_total == 8);
    CHECK(memcmp(fixture.dma.rx_channel.committed, expected, 8) == 0);
    OfferResponse(&fixture, METOO_STATUS_OK, 8);
    CHECK(metoo_fx3_app_poll(&fixture.app, 0) == METOO_STATUS_OK);
    CHECK(fixture.app.protocol.async_rx_pending == 0);
    CHECK(GetResponse(&response) == 0);
    CHECK(response.status == METOO_STATUS_OK && response.transferred == 8);
    FixtureShutdown(&fixture);
    return 0;
}

static int TestProductionPipeOutShortTransfer(void) {
    static const uint8_t short_data[4] = {4, 5, 6, 7};
    Fixture fixture;
    metoo_response_t response;
    CHECK(FixtureInit(&fixture, ENABLE_PIPE_OUT) == 0);
    CHECK(Submit(&fixture, METOO_OP_READ_FROM_PIPE_OUT, 0xA0, 0x0C, 8) == 0);
    CHECK(metoo_fx3_app_poll(&fixture.app, 0) == METOO_STATUS_OK);
    fake_cypress_dma_offer(&fixture.dma.rx_channel, short_data, 4,
                           CY_U3P_DMA_BUFFER_EOP);
    CHECK(metoo_fx3_app_poll(&fixture.app, 0) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_rx_offset(&fixture.app.protocol.async) == 4);
    OfferResponse(&fixture, METOO_STATUS_SHORT_TRANSFER, 4);
    CHECK(metoo_fx3_app_poll(&fixture.app, 0) == METOO_STATUS_OK);
    CHECK(fixture.app.protocol.async_rx_pending == 0);
    CHECK(GetResponse(&response) == 0);
    CHECK(response.status == METOO_STATUS_SHORT_TRANSFER && response.transferred == 4);
    FixtureShutdown(&fixture);
    return 0;
}

static int TestCallbackLockContention(void) {
    static const uint8_t bytes[4] = {9, 8, 7, 6};
    Fixture fixture;
    CHECK(FixtureInit(&fixture, ENABLE_PIPE_IN) == 0);
    CHECK(Submit(&fixture, METOO_OP_WRITE_TO_PIPE_IN, 0x80, 0x0D, 4) == 0);
    CHECK(!atomic_flag_test_and_set(&fixture.app.protocol_lock));
    fake_cypress_dma_offer(&fixture.dma.tx_channel, bytes, 4,
                           CY_U3P_DMA_BUFFER_EOP);
    CHECK(atomic_load(&fixture.app.bulk_out_pending) == 1);
    CHECK(metoo_fx3_get_state(&fixture.app.protocol) == METOO_FX3_STATE_AWAIT_BULK_OUT);
    CHECK(metoo_fx3_app_poll(&fixture.app, 0) == METOO_STATUS_BUSY);
    atomic_flag_clear(&fixture.app.protocol_lock);
    CHECK(metoo_fx3_app_poll(&fixture.app, 0) == METOO_STATUS_OK);
    CHECK(atomic_load(&fixture.app.bulk_out_pending) == 0);
    CHECK(metoo_fx3_get_state(&fixture.app.protocol) == METOO_FX3_STATE_EXECUTING);
    CHECK(fixture.dma.command_channel.commit_calls == 1);
    CHECK(metoo_fx3_app_notify_bulk_out(NULL) == METOO_STATUS_INVALID_ARGUMENT);
    CHECK(metoo_fx3_app_notify_bulk_in(NULL) == METOO_STATUS_INVALID_ARGUMENT);
    FixtureShutdown(&fixture);
    return 0;
}

static int TestDisconnectCancellationAndReuse(void) {
    static const uint8_t bytes[4] = {1, 3, 5, 7};
    Fixture fixture;
    metoo_response_t response;
    CHECK(FixtureInit(&fixture, ENABLE_PIPE_IN) == 0);
    CHECK(Submit(&fixture, METOO_OP_WRITE_TO_PIPE_IN, 0x80, 0x0E, 4) == 0);
    fake_cypress_dma_offer(&fixture.dma.tx_channel, bytes, 4,
                           CY_U3P_DMA_BUFFER_EOP);
    CHECK(metoo_fx3_app_poll(&fixture.app, 0) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_get_state(&fixture.app.protocol.async) == METOO_FX3_ASYNC_TX);
    MetooFx3UsbEventCB(CY_U3P_USB_EVENT_DISCONNECT, 0);
    CHECK(!metoo_fx3_app_is_active(&fixture.app));
    CHECK(metoo_fx3_get_state(&fixture.app.protocol) == METOO_FX3_STATE_IDLE);
    CHECK(fixture.dma.active_mask == 0 && fixture.dma.created_mask == 0);
    CHECK(fixture.dma.command_channel.reset_calls >= 1);
    CHECK(fixture.dma.command_channel.destroy_calls == 1);

    MetooFx3UsbEventCB(CY_U3P_USB_EVENT_SETCONF, METOO_FX3_USB_CONFIGURATION);
    CHECK(metoo_fx3_app_is_active(&fixture.app));
    CHECK(fixture.dma.active_mask == METOO_FX3_DMA_ALL_CHANNELS);
    CHECK(Submit(&fixture, METOO_OP_UPDATE_WIRE_INS, 0, 0x0F, 0) == 0);
    CHECK(metoo_fx3_app_poll(&fixture.app, 0) == METOO_STATUS_OK);
    OfferResponse(&fixture, METOO_STATUS_OK, 0);
    CHECK(metoo_fx3_app_poll(&fixture.app, 0) == METOO_STATUS_OK);
    CHECK(GetResponse(&response) == 0);
    CHECK(response.status == METOO_STATUS_OK && response.sequence == 0x0F);
    FixtureShutdown(&fixture);
    return 0;
}

static int TestDmaStartFailureCleanup(void) {
    Fixture fixture;
    fake_cypress_reset();
    fake_cypress_dma_reset();
    memset(&fixture, 0, sizeof(fixture));
    fixture.config = metoo_fx3_dma_default_config();
    CHECK(metoo_fx3_app_init_dma(&fixture.app, &fixture.dma,
                                 &fixture.config, 100) == METOO_STATUS_OK);
    CHECK(metoo_fx3_app_usb_init(&fixture.app) == CY_U3P_SUCCESS);
    fake_cypress_dma_fail_create_at(1, CY_U3P_ERROR_FAILURE);
    MetooFx3UsbEventCB(CY_U3P_USB_EVENT_SETCONF, METOO_FX3_USB_CONFIGURATION);
    CHECK(!metoo_fx3_app_is_active(&fixture.app));
    CHECK(metoo_fx3_app_last_error(&fixture.app) == CY_U3P_ERROR_FAILURE);
    CHECK(fixture.dma.created_mask == 0 && fixture.dma.active_mask == 0);
    CHECK(fixture.dma.command_channel.destroy_calls == 1);
    CHECK(!fake_cypress_state()->endpoint_configs[METOO_FX3_USB_BULK_OUT_EP].enable);
    CHECK(!fake_cypress_state()->endpoint_configs[METOO_FX3_USB_BULK_IN_EP].enable);
    FixtureShutdown(&fixture);

    /* A failure on the second endpoint must also disable the first endpoint. */
    fake_cypress_reset();
    fake_cypress_dma_reset();
    memset(&fixture, 0, sizeof(fixture));
    fixture.config = metoo_fx3_dma_default_config();
    CHECK(metoo_fx3_app_init_dma(&fixture.app, &fixture.dma,
                                 &fixture.config, 100) == METOO_STATUS_OK);
    CHECK(metoo_fx3_app_usb_init(&fixture.app) == CY_U3P_SUCCESS);
    fake_cypress_state()->endpoint_status = CY_U3P_ERROR_FAILURE;
    fake_cypress_state()->fail_endpoint_at =
        fake_cypress_state()->set_endpoint_calls + 1;
    MetooFx3UsbEventCB(CY_U3P_USB_EVENT_SETCONF, METOO_FX3_USB_CONFIGURATION);
    CHECK(!metoo_fx3_app_is_active(&fixture.app));
    CHECK(metoo_fx3_app_last_error(&fixture.app) == CY_U3P_ERROR_FAILURE);
    CHECK(fixture.dma.created_mask == 0 && fixture.dma.active_mask == 0);
    CHECK(!fake_cypress_state()->endpoint_configs[METOO_FX3_USB_BULK_OUT_EP].enable);
    CHECK(!fake_cypress_state()->endpoint_configs[METOO_FX3_USB_BULK_IN_EP].enable);
    FixtureShutdown(&fixture);
    return 0;
}

int main(void) {
    static int (*const tests[])(void) = {
        TestControlCapabilitiesAndLifecycle,
        TestProductionPipeInMultiBuffer,
        TestProductionPipeOutBackpressure,
        TestProductionPipeOutShortTransfer,
        TestCallbackLockContention,
        TestDisconnectCancellationAndReuse,
        TestDmaStartFailureCleanup
    };
    size_t index;
    for (index = 0; index < ARRAY_SIZE(tests); ++index) {
        if (tests[index]() != 0) return 1;
    }
    printf("metoo_fx3_production_app_tests: PASS (%u groups)\n",
           (unsigned)ARRAY_SIZE(tests));
    return 0;
}
