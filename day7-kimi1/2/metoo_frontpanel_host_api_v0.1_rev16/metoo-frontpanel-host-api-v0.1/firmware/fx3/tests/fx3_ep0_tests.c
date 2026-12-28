#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "metoo_fx3_ep0.h"
#include "metoo_fx3_mock_core.h"

#define CHECK(expression) do { \
    if (!(expression)) { \
        printf("CHECK failed at line %d: %s\n", __LINE__, #expression); \
        return 1; \
    } \
} while (0)

typedef struct Fixture {
    metoo_fx3_mock_core_t core;
    metoo_fx3_ep0_t handler;
    uint32_t next_sequence;
} Fixture;

static Fixture fixture;

static void Setup(void) {
    metoo_fx3_backend_t backend;
    memset(&fixture, 0, sizeof(fixture));
    metoo_fx3_mock_init(&fixture.core);
    backend = metoo_fx3_mock_backend(&fixture.core);
    metoo_fx3_init(&fixture.handler, &backend);
}

static metoo_command_t Command(uint8_t op, uint8_t endpoint, uint32_t length, uint32_t data) {
    metoo_command_t command;
    memset(&command, 0, sizeof(command));
    command.op = op;
    command.endpoint = endpoint;
    command.length = length;
    command.data = data;
    command.sequence = ++fixture.next_sequence;
    return command;
}

static metoo_status_t Submit(const metoo_command_t* command) {
    uint8_t packet[METOO_COMMAND_BYTES];
    if (metoo_command_encode(command, packet, sizeof(packet)) != METOO_STATUS_OK)
        return METOO_STATUS_INVALID_ARGUMENT;
    return metoo_fx3_submit_command(&fixture.handler, packet, sizeof(packet));
}

static metoo_status_t GetResponse(metoo_response_t* response) {
    uint8_t packet[METOO_RESPONSE_BYTES];
    size_t actual = 0;
    const metoo_status_t status = metoo_fx3_get_response(
        &fixture.handler, packet, sizeof(packet), &actual);
    if (status != METOO_STATUS_OK) return status;
    if (actual != sizeof(packet)) return METOO_STATUS_PROTOCOL_ERROR;
    return metoo_response_decode(packet, actual, response);
}

static int TestControlOperations(void) {
    metoo_command_t command;
    metoo_response_t response;
    Setup();

    command = Command(METOO_OP_SET_WIRE_IN, 0x03, 0, 0x12345678);
    CHECK(Submit(&command) == METOO_STATUS_OK);
    CHECK(GetResponse(&response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_OK && response.sequence == command.sequence);
    command = Command(METOO_OP_UPDATE_WIRE_INS, 0, 0, 0);
    CHECK(Submit(&command) == METOO_STATUS_OK);
    CHECK(GetResponse(&response) == METOO_STATUS_OK);
    CHECK(fixture.core.wire_in_committed[3] == 0x12345678);
    CHECK(fixture.core.wire_in_commit_count == 1);

    fixture.core.wire_out_live[1] = 0xABCDEF01;
    command = Command(METOO_OP_UPDATE_WIRE_OUTS, 0, 0, 0);
    CHECK(Submit(&command) == METOO_STATUS_OK);
    CHECK(GetResponse(&response) == METOO_STATUS_OK);
    command = Command(METOO_OP_GET_WIRE_OUT, 0x21, 0, 0);
    CHECK(Submit(&command) == METOO_STATUS_OK);
    CHECK(GetResponse(&response) == METOO_STATUS_OK);
    CHECK(response.value == 0xABCDEF01);

    command = Command(METOO_OP_ACTIVATE_TRIGGER_IN, 0x40, 0, 0x80);
    CHECK(Submit(&command) == METOO_STATUS_OK);
    CHECK(GetResponse(&response) == METOO_STATUS_OK);
    CHECK(fixture.core.trigger_in_last[0] == 0x80);
    fixture.core.trigger_out_live[0] = 0x40;
    command = Command(METOO_OP_UPDATE_TRIGGER_OUTS, 0, 0, 0);
    CHECK(Submit(&command) == METOO_STATUS_OK);
    CHECK(GetResponse(&response) == METOO_STATUS_OK);
    command = Command(METOO_OP_GET_TRIGGER_OUT, 0x60, 0, 0);
    CHECK(Submit(&command) == METOO_STATUS_OK);
    CHECK(GetResponse(&response) == METOO_STATUS_OK);
    CHECK(response.value == 0x40);

    command = Command(METOO_OP_WRITE_REGISTER, 0, 0, 0x55AA);
    command.address = 0x10203040;
    CHECK(Submit(&command) == METOO_STATUS_OK);
    CHECK(GetResponse(&response) == METOO_STATUS_OK);
    command = Command(METOO_OP_READ_REGISTER, 0, 0, 0);
    command.address = 0x10203040;
    CHECK(Submit(&command) == METOO_STATUS_OK);
    CHECK(GetResponse(&response) == METOO_STATUS_OK);
    CHECK(response.value == 0x55AA);

    command = Command(METOO_OP_GET_DEVICE_INFO, 0, 0, 0);
    CHECK(Submit(&command) == METOO_STATUS_OK);
    CHECK(GetResponse(&response) == METOO_STATUS_OK);
    CHECK(response.value == 0x0100);
    return 0;
}

static int TestBulkOutAndBusyState(void) {
    static const uint8_t bytes[8] = {0, 1, 2, 3, 4, 5, 6, 7};
    metoo_command_t command;
    metoo_response_t response;
    size_t actual = 0;
    Setup();

    command = Command(METOO_OP_WRITE_TO_PIPE_IN, 0x80, sizeof(bytes), 0);
    CHECK(Submit(&command) == METOO_STATUS_OK);
    CHECK(metoo_fx3_get_state(&fixture.handler) == METOO_FX3_STATE_AWAIT_BULK_OUT);
    {
        metoo_command_t other = Command(METOO_OP_RESET_FPGA, 0, 0, 0);
        CHECK(Submit(&other) == METOO_STATUS_BUSY);
    }
    CHECK(GetResponse(&response) == METOO_STATUS_BUSY);
    CHECK(metoo_fx3_bulk_in(&fixture.handler, (uint8_t*)bytes, sizeof(bytes), &actual) == METOO_STATUS_INVALID_STATE);
    CHECK(metoo_fx3_bulk_out(&fixture.handler, bytes, sizeof(bytes) + 1, &actual) == METOO_STATUS_INVALID_ARGUMENT);
    CHECK(metoo_fx3_bulk_out(&fixture.handler, bytes, sizeof(bytes), &actual) == METOO_STATUS_OK);
    CHECK(actual == sizeof(bytes));
    CHECK(metoo_fx3_response_ready(&fixture.handler));
    CHECK(GetResponse(&response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_OK && response.transferred == sizeof(bytes));
    CHECK(fixture.core.pipe_in_size[0] == sizeof(bytes));
    CHECK(memcmp(fixture.core.pipe_in_data[0], bytes, sizeof(bytes)) == 0);
    CHECK(GetResponse(&response) == METOO_STATUS_INVALID_STATE);
    return 0;
}

static int TestBulkIn(void) {
    static const uint8_t bytes[8] = {7, 6, 5, 4, 3, 2, 1, 0};
    uint8_t received[8] = {0};
    metoo_command_t command;
    metoo_response_t response;
    size_t actual = 0;
    Setup();
    CHECK(metoo_fx3_mock_set_pipe_out(&fixture.core, 0xA0, bytes, sizeof(bytes)) == METOO_STATUS_OK);

    command = Command(METOO_OP_READ_FROM_PIPE_OUT, 0xA0, sizeof(received), 0);
    CHECK(Submit(&command) == METOO_STATUS_OK);
    CHECK(metoo_fx3_get_state(&fixture.handler) == METOO_FX3_STATE_AWAIT_BULK_IN);
    CHECK(metoo_fx3_bulk_in(&fixture.handler, received, 4, &actual) == METOO_STATUS_INVALID_ARGUMENT);
    CHECK(metoo_fx3_bulk_out(&fixture.handler, bytes, sizeof(bytes), &actual) == METOO_STATUS_INVALID_STATE);
    CHECK(metoo_fx3_bulk_in(&fixture.handler, received, sizeof(received), &actual) == METOO_STATUS_OK);
    CHECK(actual == sizeof(received));
    CHECK(memcmp(received, bytes, sizeof(bytes)) == 0);
    CHECK(GetResponse(&response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_OK && response.transferred == sizeof(bytes));
    return 0;
}

static int TestShortTransfers(void) {
    static const uint8_t bytes[8] = {0, 1, 2, 3, 4, 5, 6, 7};
    uint8_t received[8] = {0};
    metoo_command_t command;
    metoo_response_t response;
    size_t actual = 0;
    Setup();

    command = Command(METOO_OP_WRITE_TO_PIPE_IN, 0x80, sizeof(bytes), 0);
    CHECK(Submit(&command) == METOO_STATUS_OK);
    CHECK(metoo_fx3_bulk_out(&fixture.handler, bytes, 4, &actual) == METOO_STATUS_OK);
    CHECK(actual == 4);
    CHECK(GetResponse(&response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_SHORT_TRANSFER && response.transferred == 4);
    CHECK(fixture.core.pipe_in_size[0] == 4);

    CHECK(metoo_fx3_mock_set_pipe_out(&fixture.core, 0xA0, bytes, 4) == METOO_STATUS_OK);
    command = Command(METOO_OP_READ_FROM_PIPE_OUT, 0xA0, sizeof(received), 0);
    CHECK(Submit(&command) == METOO_STATUS_OK);
    CHECK(metoo_fx3_bulk_in(&fixture.handler, received, sizeof(received), &actual) == METOO_STATUS_OK);
    CHECK(actual == 4);
    CHECK(GetResponse(&response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_SHORT_TRANSFER && response.transferred == 4);
    return 0;
}

static int TestValidationAndMalformedPackets(void) {
    metoo_command_t command;
    metoo_response_t response;
    uint8_t packet[METOO_COMMAND_BYTES];
    Setup();

    command = Command(METOO_OP_RESET_FPGA, 0, 0, 0);
    CHECK(metoo_command_encode(&command, packet, sizeof(packet)) == METOO_STATUS_OK);
    CHECK(metoo_fx3_submit_command(&fixture.handler, packet, 4) == METOO_STATUS_INVALID_ARGUMENT);
    packet[0] = 0;
    CHECK(metoo_fx3_submit_command(&fixture.handler, packet, sizeof(packet)) == METOO_STATUS_PROTOCOL_ERROR);
    packet[0] = METOO_PROTOCOL_MAGIC_0;
    packet[2] = 0xFF;
    CHECK(metoo_fx3_submit_command(&fixture.handler, packet, sizeof(packet)) == METOO_STATUS_UNSUPPORTED);
    packet[2] = METOO_PROTOCOL_VERSION_MAJOR;
    packet[5] = 1;
    CHECK(metoo_fx3_submit_command(&fixture.handler, packet, sizeof(packet)) == METOO_STATUS_UNSUPPORTED);

    command = Command(0xFF, 0, 0, 0);
    CHECK(Submit(&command) == METOO_STATUS_OK);
    CHECK(GetResponse(&response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_INVALID_COMMAND);
    command = Command(METOO_OP_SET_WIRE_IN, 0x20, 0, 1);
    CHECK(Submit(&command) == METOO_STATUS_OK);
    CHECK(GetResponse(&response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_INVALID_ARGUMENT);
    command = Command(METOO_OP_WRITE_TO_PIPE_IN, 0x80, 3, 0);
    CHECK(Submit(&command) == METOO_STATUS_OK);
    CHECK(GetResponse(&response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_INVALID_ARGUMENT);
    command = Command(METOO_OP_WRITE_TO_BT_PIPE_IN, 0x80, 4, 0);
    CHECK(Submit(&command) == METOO_STATUS_OK);
    CHECK(GetResponse(&response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_INVALID_ARGUMENT);
    command = Command(METOO_OP_UPDATE_WIRE_INS, 1, 0, 0);
    CHECK(Submit(&command) == METOO_STATUS_OK);
    CHECK(GetResponse(&response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_INVALID_ARGUMENT);
    command = Command(METOO_OP_CONFIGURE_BEGIN, 0, 0, 0);
    CHECK(Submit(&command) == METOO_STATUS_OK);
    CHECK(GetResponse(&response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_INVALID_ARGUMENT);
    return 0;
}

static int TestConfiguration(void) {
    static const uint8_t bitstream[8] = {1, 2, 3, 4, 5, 6, 7, 8};
    metoo_command_t command;
    metoo_response_t response;
    size_t actual = 0;
    Setup();

    command = Command(METOO_OP_CONFIGURE_BEGIN, 0, sizeof(bitstream), 0);
    CHECK(Submit(&command) == METOO_STATUS_OK);
    CHECK(metoo_fx3_bulk_out(&fixture.handler, bitstream, sizeof(bitstream), &actual) == METOO_STATUS_OK);
    CHECK(GetResponse(&response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_OK && response.transferred == sizeof(bitstream));
    command = Command(METOO_OP_CONFIGURE_END, 0, 0, 0);
    CHECK(Submit(&command) == METOO_STATUS_OK);
    CHECK(GetResponse(&response) == METOO_STATUS_OK);
    CHECK(fixture.core.fpga_configured);
    CHECK(fixture.core.configured_size == sizeof(bitstream));
    CHECK(memcmp(fixture.core.configured_bitstream, bitstream, sizeof(bitstream)) == 0);

    Setup();
    command = Command(METOO_OP_CONFIGURE_END, 0, 0, 0);
    CHECK(Submit(&command) == METOO_STATUS_OK);
    CHECK(GetResponse(&response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_INVALID_STATE);
    return 0;
}

static int TestCancelAndExecutionError(void) {
    metoo_command_t command;
    metoo_response_t response;
    Setup();

    command = Command(METOO_OP_WRITE_TO_PIPE_IN, 0x80, 8, 0);
    CHECK(Submit(&command) == METOO_STATUS_OK);
    metoo_fx3_cancel(&fixture.handler);
    CHECK(metoo_fx3_get_state(&fixture.handler) == METOO_FX3_STATE_IDLE);
    {
        size_t actual = 0;
        CHECK(metoo_fx3_bulk_out(&fixture.handler, (const uint8_t*)"12345678", 8, &actual) == METOO_STATUS_INVALID_STATE);
    }

    metoo_fx3_mock_inject_error(&fixture.core, METOO_STATUS_DEVICE_ERROR);
    command = Command(METOO_OP_RESET_FPGA, 0, 0, 0);
    CHECK(Submit(&command) == METOO_STATUS_OK);
    CHECK(GetResponse(&response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_DEVICE_ERROR);
    CHECK(response.sequence == command.sequence);
    CHECK(metoo_fx3_get_state(&fixture.handler) == METOO_FX3_STATE_IDLE);

    metoo_fx3_mock_inject_error(&fixture.core, METOO_STATUS_DEVICE_ERROR);
    command = Command(METOO_OP_WRITE_TO_PIPE_IN, 0x80, 4, 0);
    CHECK(Submit(&command) == METOO_STATUS_OK);
    {
        size_t actual = 0;
        CHECK(metoo_fx3_bulk_out(&fixture.handler, (const uint8_t*)"DATA", 4, &actual) == METOO_STATUS_OK);
        CHECK(actual == 4);
    }
    CHECK(GetResponse(&response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_DEVICE_ERROR);
    CHECK(response.transferred == 4);
    return 0;
}

static int TestResponseBufferRules(void) {
    metoo_command_t command;
    metoo_response_t response;
    uint8_t packet[METOO_RESPONSE_BYTES];
    size_t actual = 99;
    Setup();

    CHECK(GetResponse(&response) == METOO_STATUS_INVALID_STATE);
    command = Command(METOO_OP_RESET_FPGA, 0, 0, 0);
    CHECK(Submit(&command) == METOO_STATUS_OK);
    CHECK(metoo_fx3_get_response(&fixture.handler, packet, 8, &actual) == METOO_STATUS_INVALID_ARGUMENT);
    CHECK(actual == 0 && metoo_fx3_response_ready(&fixture.handler));
    CHECK(metoo_fx3_get_response(&fixture.handler, NULL, sizeof(packet), &actual) == METOO_STATUS_INVALID_ARGUMENT);
    CHECK(metoo_fx3_get_response(&fixture.handler, packet, sizeof(packet), NULL) == METOO_STATUS_INVALID_ARGUMENT);
    CHECK(GetResponse(&response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_OK);
    CHECK(fixture.core.reset_count == 1);
    return 0;
}

static int TestZeroLengthAndBlockPipes(void) {
    metoo_command_t command;
    metoo_response_t response;
    uint8_t bytes[4] = {1, 2, 3, 4};
    size_t actual = 0;
    Setup();

    command = Command(METOO_OP_WRITE_TO_PIPE_IN, 0x80, 0, 0);
    CHECK(Submit(&command) == METOO_STATUS_OK);
    CHECK(metoo_fx3_response_ready(&fixture.handler));
    CHECK(GetResponse(&response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_OK && response.transferred == 0);

    command = Command(METOO_OP_WRITE_TO_BT_PIPE_IN, 0x80, sizeof(bytes), 4);
    CHECK(Submit(&command) == METOO_STATUS_OK);
    CHECK(metoo_fx3_bulk_out(&fixture.handler, bytes, sizeof(bytes), &actual) == METOO_STATUS_OK);
    CHECK(GetResponse(&response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_OK && response.transferred == sizeof(bytes));
    return 0;
}

int main(void) {
    int failures = 0;
    failures += TestControlOperations();
    failures += TestBulkOutAndBusyState();
    failures += TestBulkIn();
    failures += TestShortTransfers();
    failures += TestValidationAndMalformedPackets();
    failures += TestConfiguration();
    failures += TestCancelAndExecutionError();
    failures += TestResponseBufferRules();
    failures += TestZeroLengthAndBlockPipes();
    if (failures == 0) {
        printf("9/9 FX3 EP0 test groups passed\n");
        return 0;
    }
    printf("%d FX3 EP0 test groups failed\n", failures);
    return 1;
}
