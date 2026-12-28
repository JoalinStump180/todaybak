#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "fake_cypress.h"
#include "metoo_fx3_app.h"
#include "metoo_fx3_mock_core.h"

#define CHECK(expression) do { \
    if (!(expression)) { \
        printf("CHECK failed at line %d: %s\n", __LINE__, #expression); \
        return 1; \
    } \
} while (0)

#define ARRAY_SIZE(a) (sizeof(a) / sizeof((a)[0]))

typedef struct Fixture {
    metoo_fx3_app_t app;
    metoo_fx3_mock_core_t core;
    metoo_fx3_async_transport_t transport;
} Fixture;

static uint32_t Setup0(uint8_t type, uint8_t request) {
    return (uint32_t)type | ((uint32_t)request << 8);
}

static uint32_t Setup1(uint16_t length) {
    return (uint32_t)length << 16;
}

static size_t EncodeCommand(uint8_t op, uint32_t sequence, uint8_t* output) {
    metoo_command_t command;
    memset(&command, 0, sizeof(command));
    command.op = op;
    command.sequence = sequence;
    return metoo_command_encode(&command, output, METOO_COMMAND_BYTES) == METOO_STATUS_OK
        ? METOO_COMMAND_BYTES : 0;
}

static int FixtureInit(Fixture* fixture) {
    fake_cypress_reset();
    memset(fixture, 0, sizeof(*fixture));
    metoo_fx3_mock_init(&fixture->core);
    fixture->transport = metoo_fx3_mock_async_transport(&fixture->core);
    CHECK(metoo_fx3_app_init_async(&fixture->app, &fixture->transport, 20) == METOO_STATUS_OK);
    CHECK(metoo_fx3_app_usb_init(&fixture->app) == CY_U3P_SUCCESS);
    MetooFx3UsbEventCB(CY_U3P_USB_EVENT_SETCONF, METOO_FX3_USB_CONFIGURATION);
    CHECK(metoo_fx3_app_is_active(&fixture->app));
    return 0;
}

static void FixtureShutdown(Fixture* fixture) {
    metoo_fx3_app_usb_shutdown(&fixture->app);
}

static int SubmitReset(Fixture* fixture, uint32_t sequence) {
    uint8_t packet[METOO_COMMAND_BYTES];
    CHECK(EncodeCommand(METOO_OP_RESET_FPGA, sequence, packet) == METOO_COMMAND_BYTES);
    fake_cypress_set_ep0_out(packet, sizeof(packet));
    (void)fixture;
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

static int TestWorkerCompletionAndBusyResponse(void) {
    Fixture fixture;
    metoo_response_t response;
    CHECK(FixtureInit(&fixture) == 0);
    fake_cypress_state()->now_ticks = 100;
    CHECK(SubmitReset(&fixture, 0x12345678u) == 0);
    CHECK(fixture.core.async_begin_calls == 0 && fixture.core.reset_count == 0);
    CHECK(GetResponse(&response) == 0);
    CHECK(response.status == METOO_STATUS_BUSY);
    CHECK(response.sequence == 0x12345678u);
    CHECK(fixture.app.protocol.state == METOO_FX3_STATE_EXECUTING);
    CHECK(metoo_fx3_app_poll(&fixture.app, 100) == METOO_STATUS_OK);
    CHECK(fixture.core.async_begin_calls == 1 && fixture.core.reset_count == 0);
    CHECK(metoo_fx3_app_poll(&fixture.app, 101) == METOO_STATUS_OK);
    CHECK(fixture.core.reset_count == 1);
    CHECK(GetResponse(&response) == 0);
    CHECK(response.status == METOO_STATUS_OK);
    CHECK(response.sequence == 0x12345678u);
    FixtureShutdown(&fixture);
    return 0;
}

static int TestLockContentionAndDeferredCancellation(void) {
    Fixture fixture;
    uint8_t packet[METOO_COMMAND_BYTES];
    CHECK(FixtureInit(&fixture) == 0);
    fixture.core.async_response_delay = 2;
    CHECK(SubmitReset(&fixture, 1) == 0);
    CHECK(metoo_fx3_app_poll(&fixture.app, 0) == METOO_STATUS_OK);

    CHECK(!atomic_flag_test_and_set(&fixture.app.protocol_lock));
    CHECK(metoo_fx3_app_poll(&fixture.app, 1) == METOO_STATUS_BUSY);
    CHECK(MetooFx3UsbSetupCB(
        Setup0(METOO_FX3_USB_VENDOR_DEVICE_IN, METOO_USB_REQUEST_GET_RESPONSE),
        Setup1(METOO_RESPONSE_BYTES)) == CyFalse);
    CHECK(EncodeCommand(METOO_OP_RESET_FPGA, 2, packet) == METOO_COMMAND_BYTES);
    fake_cypress_set_ep0_out(packet, sizeof(packet));
    CHECK(MetooFx3UsbSetupCB(
        Setup0(METOO_FX3_USB_VENDOR_DEVICE_OUT, METOO_USB_REQUEST_SUBMIT_COMMAND),
        Setup1(METOO_COMMAND_BYTES)) == CyFalse);

    MetooFx3UsbEventCB(CY_U3P_USB_EVENT_DISCONNECT, 0);
    CHECK(atomic_load(&fixture.app.cancel_pending) == 1);
    CHECK(!metoo_fx3_app_is_active(&fixture.app));
    atomic_flag_clear(&fixture.app.protocol_lock);
    CHECK(metoo_fx3_app_poll(&fixture.app, 2) == METOO_STATUS_OK);
    CHECK(atomic_load(&fixture.app.cancel_pending) == 0);
    CHECK(metoo_fx3_get_state(&fixture.app.protocol) == METOO_FX3_STATE_IDLE);
    CHECK(fixture.core.async_cancel_calls == 1);
    FixtureShutdown(&fixture);
    return 0;
}

static int TestAsyncInitializationValidation(void) {
    metoo_fx3_app_t app;
    metoo_fx3_async_transport_t transport;
    memset(&app, 0, sizeof(app));
    memset(&transport, 0, sizeof(transport));
    CHECK(metoo_fx3_app_init_async(NULL, &transport, 1) == METOO_STATUS_INVALID_ARGUMENT);
    CHECK(metoo_fx3_app_init_async(&app, NULL, 1) == METOO_STATUS_INVALID_ARGUMENT);
    CHECK(metoo_fx3_app_init_async(&app, &transport, 0) == METOO_STATUS_INVALID_ARGUMENT);
    CHECK(metoo_fx3_app_poll(NULL, 0) == METOO_STATUS_INVALID_ARGUMENT);
    return 0;
}

int main(void) {
    static int (*const tests[])(void) = {
        TestWorkerCompletionAndBusyResponse,
        TestLockContentionAndDeferredCancellation,
        TestAsyncInitializationValidation
    };
    size_t index;
    for (index = 0; index < ARRAY_SIZE(tests); ++index) {
        if (tests[index]() != 0) return 1;
    }
    printf("metoo_fx3_async_app_tests: PASS (%u groups)\n", (unsigned)ARRAY_SIZE(tests));
    return 0;
}
