#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "fake_cypress.h"
#include "metoo/protocol_codec.h"
#include "metoo_fx3_app.h"
#include "metoo_fx3_descriptors.h"
#include "metoo_fx3_mock_core.h"

static int g_failures = 0;
static int g_checks = 0;

#define CHECK(condition) do { \
    ++g_checks; \
    if (!(condition)) { \
        ++g_failures; \
        fprintf(stderr, "CHECK failed at %s:%d: %s\n", __FILE__, __LINE__, #condition); \
        return; \
    } \
} while (0)

static uint32_t Setup0(uint8_t type, uint8_t request, uint16_t value) {
    return (uint32_t)type | ((uint32_t)request << 8) | ((uint32_t)value << 16);
}

static uint32_t Setup1(uint16_t index, uint16_t length) {
    return (uint32_t)index | ((uint32_t)length << 16);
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

typedef struct Fixture {
    metoo_fx3_app_t app;
    metoo_fx3_mock_core_t core;
    metoo_fx3_backend_t backend;
} Fixture;

static void FixtureInit(Fixture* fixture) {
    fake_cypress_reset();
    memset(fixture, 0, sizeof(*fixture));
    metoo_fx3_mock_init(&fixture->core);
    fixture->backend = metoo_fx3_mock_backend(&fixture->core);
    metoo_fx3_app_init(&fixture->app, &fixture->backend);
    CHECK(metoo_fx3_app_usb_init(&fixture->app) == CY_U3P_SUCCESS);
    MetooFx3UsbEventCB(CY_U3P_USB_EVENT_SETCONF, METOO_FX3_USB_CONFIGURATION);
    CHECK(metoo_fx3_app_is_active(&fixture->app));
}

static void FixtureShutdown(Fixture* fixture) {
    metoo_fx3_app_usb_shutdown(&fixture->app);
}

static void SubmitReset(Fixture* fixture, uint32_t sequence) {
    uint8_t packet[METOO_COMMAND_BYTES];
    CHECK(metoo_fx3_app_is_active(&fixture->app));
    CHECK(EncodeCommand(METOO_OP_RESET_FPGA, 0, sequence, 0, packet) ==
          METOO_COMMAND_BYTES);
    fake_cypress_set_ep0_out(packet, sizeof(packet));
    CHECK(MetooFx3UsbSetupCB(
        Setup0(METOO_FX3_USB_VENDOR_DEVICE_OUT, METOO_USB_REQUEST_SUBMIT_COMMAND, 0),
        Setup1(0, METOO_COMMAND_BYTES)) == CyTrue);
}

static void DescriptorIntegrity(void) {
    CHECK(MetooFx3Usb30DeviceDescriptor[0] == 18);
    CHECK(MetooFx3Usb30DeviceDescriptor[8] == METOO_FX3_USB_LE_BYTE(METOO_FX3_USB_VID));
    CHECK(MetooFx3Usb30DeviceDescriptor[9] == METOO_FX3_USB_HE_BYTE(METOO_FX3_USB_VID));
    CHECK(MetooFx3Usb30DeviceDescriptor[10] == METOO_FX3_USB_LE_BYTE(METOO_FX3_USB_PID));
    CHECK(MetooFx3Usb30DeviceDescriptor[11] == METOO_FX3_USB_HE_BYTE(METOO_FX3_USB_PID));
    CHECK(MetooFx3Usb30DeviceDescriptor[16] == METOO_FX3_USB_SERIAL_INDEX);
    CHECK(MetooFx3Usb20DeviceDescriptor[16] == METOO_FX3_USB_SERIAL_INDEX);
    CHECK(MetooFx3UsbBosDescriptor[2] == 22 && MetooFx3UsbBosDescriptor[3] == 0);
    CHECK(MetooFx3UsbSsConfigDescriptor[2] == 44);
    CHECK(MetooFx3UsbSsConfigDescriptor[20] == METOO_FX3_USB_BULK_OUT_EP);
    CHECK(MetooFx3UsbSsConfigDescriptor[33] == METOO_FX3_USB_BULK_IN_EP);
    CHECK(MetooFx3UsbHsConfigDescriptor[20] == METOO_FX3_USB_BULK_OUT_EP);
    CHECK(MetooFx3UsbHsConfigDescriptor[27] == METOO_FX3_USB_BULK_IN_EP);
    CHECK(MetooFx3UsbFsConfigDescriptor[20] == METOO_FX3_USB_BULK_OUT_EP);
    CHECK(MetooFx3UsbFsConfigDescriptor[27] == METOO_FX3_USB_BULK_IN_EP);
    CHECK(MetooFx3UsbProductDescriptor[0] == 42);
    CHECK(MetooFx3UsbSerialDescriptor[0] == 22);
    CHECK(MetooFx3UsbSerialDescriptor[2] == 'M');
    CHECK(MetooFx3UsbSerialDescriptor[20] == '1');
}

static void UsbInitializationAndEndpointSpeeds(void) {
    Fixture fixture;
    fake_cypress_reset();
    memset(&fixture, 0, sizeof(fixture));
    metoo_fx3_mock_init(&fixture.core);
    fixture.backend = metoo_fx3_mock_backend(&fixture.core);
    metoo_fx3_app_init(&fixture.app, &fixture.backend);

    CHECK(metoo_fx3_app_usb_init(&fixture.app) == CY_U3P_SUCCESS);
    CHECK(fake_cypress_state()->descriptor_count == 11);
    CHECK(fake_cypress_state()->setup_callback == MetooFx3UsbSetupCB);
    CHECK(fake_cypress_state()->event_callback == MetooFx3UsbEventCB);
    CHECK(fake_cypress_state()->fast_enum == CyTrue);
    CHECK(fake_cypress_state()->connected == CyTrue);

    fake_cypress_state()->speed = CY_U3P_FULL_SPEED;
    MetooFx3UsbEventCB(CY_U3P_USB_EVENT_SETCONF, METOO_FX3_USB_CONFIGURATION);
    CHECK(fake_cypress_state()->endpoint_configs[METOO_FX3_USB_BULK_OUT_EP].pcktSize == 64);
    CHECK(fake_cypress_state()->endpoint_configs[METOO_FX3_USB_BULK_IN_EP].pcktSize == 64);

    fake_cypress_state()->speed = CY_U3P_HIGH_SPEED;
    MetooFx3UsbEventCB(CY_U3P_USB_EVENT_SETCONF, METOO_FX3_USB_CONFIGURATION);
    CHECK(fake_cypress_state()->endpoint_configs[METOO_FX3_USB_BULK_OUT_EP].pcktSize == 512);

    fake_cypress_state()->speed = CY_U3P_SUPER_SPEED;
    MetooFx3UsbEventCB(CY_U3P_USB_EVENT_SETCONF, METOO_FX3_USB_CONFIGURATION);
    CHECK(fake_cypress_state()->endpoint_configs[METOO_FX3_USB_BULK_IN_EP].pcktSize == 1024);
    CHECK(fake_cypress_state()->endpoint_configs[METOO_FX3_USB_BULK_IN_EP].enable);
    CHECK(fake_cypress_state()->endpoint_configs[METOO_FX3_USB_BULK_IN_EP].epType ==
          CY_U3P_USB_EP_BULK);
    FixtureShutdown(&fixture);
}

static void ControlCommandAndResponse(void) {
    Fixture fixture;
    metoo_response_t response;
    FixtureInit(&fixture);
    SubmitReset(&fixture, 0x12345678u);
    CHECK(fixture.core.reset_count == 1);
    CHECK(fake_cypress_state()->get_ep0_calls == 1);

    CHECK(MetooFx3UsbSetupCB(
        Setup0(METOO_FX3_USB_VENDOR_DEVICE_IN, METOO_USB_REQUEST_GET_RESPONSE, 0),
        Setup1(0, METOO_RESPONSE_BYTES)) == CyTrue);
    CHECK(fake_cypress_state()->send_ep0_calls == 1);
    CHECK(fake_cypress_state()->ep0_in_size == METOO_RESPONSE_BYTES);
    CHECK(metoo_response_decode(fake_cypress_state()->ep0_in,
                                fake_cypress_state()->ep0_in_size,
                                &response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_OK);
    CHECK(response.sequence == 0x12345678u);
    FixtureShutdown(&fixture);
}

static void MalformedAndFailedControlRequests(void) {
    Fixture fixture;
    uint8_t packet[METOO_COMMAND_BYTES];
    FixtureInit(&fixture);
    CHECK(EncodeCommand(METOO_OP_RESET_FPGA, 0, 1, 0, packet) == METOO_COMMAND_BYTES);
    fake_cypress_set_ep0_out(packet, sizeof(packet));

    CHECK(MetooFx3UsbSetupCB(
        Setup0(METOO_FX3_USB_VENDOR_DEVICE_OUT, METOO_USB_REQUEST_SUBMIT_COMMAND, 1),
        Setup1(0, METOO_COMMAND_BYTES)) == CyFalse);
    CHECK(MetooFx3UsbSetupCB(
        Setup0(METOO_FX3_USB_VENDOR_DEVICE_OUT, METOO_USB_REQUEST_SUBMIT_COMMAND, 0),
        Setup1(1, METOO_COMMAND_BYTES)) == CyFalse);
    CHECK(MetooFx3UsbSetupCB(
        Setup0(METOO_FX3_USB_VENDOR_DEVICE_OUT, METOO_USB_REQUEST_SUBMIT_COMMAND, 0),
        Setup1(0, METOO_COMMAND_BYTES - 1)) == CyFalse);
    CHECK(MetooFx3UsbSetupCB(
        Setup0(METOO_FX3_USB_VENDOR_DEVICE_OUT, 0x4F, 0),
        Setup1(0, METOO_COMMAND_BYTES)) == CyFalse);
    CHECK(MetooFx3UsbSetupCB(
        Setup0(METOO_FX3_USB_VENDOR_DEVICE_OUT | 1,
               METOO_USB_REQUEST_SUBMIT_COMMAND, 0),
        Setup1(0, METOO_COMMAND_BYTES)) == CyFalse);
    CHECK(fake_cypress_state()->get_ep0_calls == 0);

    fake_cypress_state()->reported_read_count = METOO_COMMAND_BYTES - 1;
    CHECK(MetooFx3UsbSetupCB(
        Setup0(METOO_FX3_USB_VENDOR_DEVICE_OUT, METOO_USB_REQUEST_SUBMIT_COMMAND, 0),
        Setup1(0, METOO_COMMAND_BYTES)) == CyFalse);
    fake_cypress_state()->get_ep0_status = CY_U3P_ERROR_FAILURE;
    CHECK(MetooFx3UsbSetupCB(
        Setup0(METOO_FX3_USB_VENDOR_DEVICE_OUT, METOO_USB_REQUEST_SUBMIT_COMMAND, 0),
        Setup1(0, METOO_COMMAND_BYTES)) == CyFalse);
    FixtureShutdown(&fixture);
}

static void BusyStateAndDisconnectCancellation(void) {
    Fixture fixture;
    uint8_t packet[METOO_COMMAND_BYTES];
    FixtureInit(&fixture);
    CHECK(EncodeCommand(METOO_OP_WRITE_TO_PIPE_IN, METOO_EP_PIPE_IN_BASE,
                        1, 4, packet) == METOO_COMMAND_BYTES);
    fake_cypress_set_ep0_out(packet, sizeof(packet));
    CHECK(MetooFx3UsbSetupCB(
        Setup0(METOO_FX3_USB_VENDOR_DEVICE_OUT, METOO_USB_REQUEST_SUBMIT_COMMAND, 0),
        Setup1(0, METOO_COMMAND_BYTES)) == CyTrue);
    CHECK(metoo_fx3_get_state(&fixture.app.protocol) == METOO_FX3_STATE_AWAIT_BULK_OUT);
    CHECK(MetooFx3UsbSetupCB(
        Setup0(METOO_FX3_USB_VENDOR_DEVICE_OUT, METOO_USB_REQUEST_SUBMIT_COMMAND, 0),
        Setup1(0, METOO_COMMAND_BYTES)) == CyFalse);
    CHECK(MetooFx3UsbSetupCB(
        Setup0(METOO_FX3_USB_VENDOR_DEVICE_IN, METOO_USB_REQUEST_GET_RESPONSE, 0),
        Setup1(0, METOO_RESPONSE_BYTES)) == CyFalse);

    MetooFx3UsbEventCB(CY_U3P_USB_EVENT_DISCONNECT, 0);
    CHECK(!metoo_fx3_app_is_active(&fixture.app));
    CHECK(metoo_fx3_get_state(&fixture.app.protocol) == METOO_FX3_STATE_IDLE);
    CHECK(!fake_cypress_state()->endpoint_configs[METOO_FX3_USB_BULK_OUT_EP].enable);
    MetooFx3UsbEventCB(CY_U3P_USB_EVENT_SETCONF, METOO_FX3_USB_CONFIGURATION);
    CHECK(metoo_fx3_app_is_active(&fixture.app));
    SubmitReset(&fixture, 2);
    FixtureShutdown(&fixture);
}

static void DeviceErrorsRemainProtocolResponses(void) {
    Fixture fixture;
    metoo_response_t response;
    FixtureInit(&fixture);
    metoo_fx3_mock_inject_error(&fixture.core, METOO_STATUS_DEVICE_ERROR);
    SubmitReset(&fixture, 9);
    CHECK(MetooFx3UsbSetupCB(
        Setup0(METOO_FX3_USB_VENDOR_DEVICE_IN, METOO_USB_REQUEST_GET_RESPONSE, 0),
        Setup1(0, METOO_RESPONSE_BYTES)) == CyTrue);
    CHECK(metoo_response_decode(fake_cypress_state()->ep0_in,
                                fake_cypress_state()->ep0_in_size,
                                &response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_DEVICE_ERROR);
    CHECK(response.sequence == 9);
    FixtureShutdown(&fixture);
}

static void EndpointHaltCleanup(void) {
    Fixture fixture;
    uint8_t packet[METOO_COMMAND_BYTES];
    FixtureInit(&fixture);
    CHECK(EncodeCommand(METOO_OP_WRITE_TO_PIPE_IN, METOO_EP_PIPE_IN_BASE,
                        1, 4, packet) == METOO_COMMAND_BYTES);
    fake_cypress_set_ep0_out(packet, sizeof(packet));
    CHECK(MetooFx3UsbSetupCB(
        Setup0(METOO_FX3_USB_VENDOR_DEVICE_OUT, METOO_USB_REQUEST_SUBMIT_COMMAND, 0),
        Setup1(0, METOO_COMMAND_BYTES)) == CyTrue);
    CHECK(MetooFx3UsbSetupCB(
        Setup0(CY_U3P_USB_STANDARD_RQT | CY_U3P_USB_TARGET_ENDPT,
               CY_U3P_USB_SC_CLEAR_FEATURE, CY_U3P_USBX_FS_EP_HALT),
        Setup1(METOO_FX3_USB_BULK_OUT_EP, 0)) == CyFalse);
    CHECK(metoo_fx3_get_state(&fixture.app.protocol) == METOO_FX3_STATE_IDLE);
    CHECK(fake_cypress_state()->reset_endpoint_count == 1);
    FixtureShutdown(&fixture);
}

static void SdkFailureHandling(void) {
    Fixture fixture;
    fake_cypress_reset();
    memset(&fixture, 0, sizeof(fixture));
    metoo_fx3_mock_init(&fixture.core);
    fixture.backend = metoo_fx3_mock_backend(&fixture.core);
    metoo_fx3_app_init(&fixture.app, &fixture.backend);
    fake_cypress_state()->usb_start_status = CY_U3P_ERROR_FAILURE;
    CHECK(metoo_fx3_app_usb_init(&fixture.app) == CY_U3P_ERROR_FAILURE);
    CHECK(metoo_fx3_app_last_error(&fixture.app) == CY_U3P_ERROR_FAILURE);

    fake_cypress_reset();
    metoo_fx3_app_init(&fixture.app, &fixture.backend);
    fake_cypress_state()->fail_descriptor_at = 3;
    fake_cypress_state()->descriptor_status = CY_U3P_ERROR_FAILURE;
    CHECK(metoo_fx3_app_usb_init(&fixture.app) == CY_U3P_ERROR_FAILURE);

    fake_cypress_reset();
    metoo_fx3_app_init(&fixture.app, &fixture.backend);
    fake_cypress_state()->connect_status = CY_U3P_ERROR_FAILURE;
    CHECK(metoo_fx3_app_usb_init(&fixture.app) == CY_U3P_ERROR_FAILURE);

    fake_cypress_reset();
    metoo_fx3_app_init(&fixture.app, &fixture.backend);
    CHECK(metoo_fx3_app_usb_init(&fixture.app) == CY_U3P_SUCCESS);
    fake_cypress_state()->fail_endpoint_at = fake_cypress_state()->set_endpoint_calls;
    fake_cypress_state()->endpoint_status = CY_U3P_ERROR_FAILURE;
    MetooFx3UsbEventCB(CY_U3P_USB_EVENT_SETCONF, METOO_FX3_USB_CONFIGURATION);
    CHECK(!metoo_fx3_app_is_active(&fixture.app));
    CHECK(metoo_fx3_app_last_error(&fixture.app) == CY_U3P_ERROR_FAILURE);
    FixtureShutdown(&fixture);
}

static void SingleUsbCallbackOwner(void) {
    Fixture first;
    Fixture second;
    fake_cypress_reset();
    memset(&first, 0, sizeof(first));
    memset(&second, 0, sizeof(second));
    metoo_fx3_mock_init(&first.core);
    metoo_fx3_mock_init(&second.core);
    first.backend = metoo_fx3_mock_backend(&first.core);
    second.backend = metoo_fx3_mock_backend(&second.core);
    metoo_fx3_app_init(&first.app, &first.backend);
    metoo_fx3_app_init(&second.app, &second.backend);
    CHECK(metoo_fx3_app_usb_init(&first.app) == CY_U3P_SUCCESS);
    CHECK(metoo_fx3_app_usb_init(&second.app) == CY_U3P_ERROR_FAILURE);
    FixtureShutdown(&first);
    CHECK(metoo_fx3_app_usb_init(&second.app) == CY_U3P_SUCCESS);
    FixtureShutdown(&second);
}

int MetooFx3FirmwareMain(void);
void CyFxApplicationDefine(void);

static void FirmwareBootstrap(void) {
    fake_cypress_reset();
    CHECK(MetooFx3FirmwareMain() == 0);
    CHECK(fake_cypress_state()->device_init_calls == 1);
    CHECK(fake_cypress_state()->io_matrix_calls == 1);
    CHECK(fake_cypress_state()->last_io_is_dq32 == CyTrue);
    CHECK(fake_cypress_state()->kernel_entry_calls == 1);
    CyFxApplicationDefine();
    CHECK(fake_cypress_state()->thread_create_calls == 1);
}

int main(void) {
    DescriptorIntegrity();
    UsbInitializationAndEndpointSpeeds();
    ControlCommandAndResponse();
    MalformedAndFailedControlRequests();
    BusyStateAndDisconnectCancellation();
    DeviceErrorsRemainProtocolResponses();
    EndpointHaltCleanup();
    SdkFailureHandling();
    SingleUsbCallbackOwner();
    FirmwareBootstrap();
    printf("FX3 application tests: %d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
