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

#define ARRAY_SIZE(a) (sizeof(a) / sizeof((a)[0]))

typedef struct Fixture {
    metoo_fx3_mock_core_t core;
    metoo_fx3_async_transport_t transport;
    metoo_fx3_ep0_t handler;
    uint32_t sequence;
} Fixture;

static Fixture fixture;

static void Setup(void) {
    memset(&fixture, 0, sizeof(fixture));
    metoo_fx3_mock_init(&fixture.core);
    fixture.transport = metoo_fx3_mock_async_transport(&fixture.core);
    if (metoo_fx3_init_async(&fixture.handler, &fixture.transport, 20) != METOO_STATUS_OK)
        printf("Setup failed\n");
}

static metoo_command_t Command(uint8_t op, uint8_t endpoint, uint32_t length) {
    metoo_command_t command;
    memset(&command, 0, sizeof(command));
    command.op = op;
    command.endpoint = endpoint;
    command.length = length;
    command.sequence = ++fixture.sequence;
    return command;
}

static metoo_status_t Submit(const metoo_command_t* command, uint32_t now) {
    uint8_t packet[METOO_COMMAND_BYTES];
    if (metoo_command_encode(command, packet, sizeof(packet)) != METOO_STATUS_OK)
        return METOO_STATUS_INVALID_ARGUMENT;
    return metoo_fx3_submit_command_at(&fixture.handler, packet, sizeof(packet), now);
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

static int TestControlDeferredAndBusyResponse(void) {
    metoo_command_t command = Command(METOO_OP_RESET_FPGA, 0, 0);
    metoo_response_t response;
    Setup();
    CHECK(metoo_fx3_is_async(&fixture.handler));
    CHECK(Submit(&command, 100) == METOO_STATUS_OK);
    CHECK(metoo_fx3_get_state(&fixture.handler) == METOO_FX3_STATE_EXECUTING);
    CHECK(fixture.core.async_begin_calls == 0 && fixture.core.reset_count == 0);
    CHECK(GetResponse(&response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_BUSY && response.sequence == command.sequence);
    CHECK(metoo_fx3_get_state(&fixture.handler) == METOO_FX3_STATE_EXECUTING);
    CHECK(metoo_fx3_poll(&fixture.handler, 100) == METOO_STATUS_OK);
    CHECK(fixture.core.async_begin_calls == 1 && fixture.core.reset_count == 0);
    CHECK(metoo_fx3_poll(&fixture.handler, 101) == METOO_STATUS_OK);
    CHECK(metoo_fx3_response_ready(&fixture.handler));
    CHECK(fixture.core.reset_count == 1);
    CHECK(GetResponse(&response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_OK && response.sequence == command.sequence);
    CHECK(metoo_fx3_get_state(&fixture.handler) == METOO_FX3_STATE_IDLE);
    return 0;
}

static int TestAsyncPipeIn(void) {
    static const uint8_t bytes[8] = {0, 1, 2, 3, 4, 5, 6, 7};
    metoo_command_t command = Command(METOO_OP_WRITE_TO_PIPE_IN, 0x80, sizeof(bytes));
    metoo_response_t response;
    size_t actual = 0;
    Setup();
    CHECK(Submit(&command, 0) == METOO_STATUS_OK);
    CHECK(metoo_fx3_get_state(&fixture.handler) == METOO_FX3_STATE_AWAIT_BULK_OUT);
    CHECK(metoo_fx3_bulk_out_at(&fixture.handler, bytes, sizeof(bytes), &actual, 0) == METOO_STATUS_OK);
    CHECK(actual == sizeof(bytes));
    CHECK(fixture.core.async_begin_calls == 0 && fixture.core.pipe_in_size[0] == 0);
    CHECK(GetResponse(&response) == METOO_STATUS_OK && response.status == METOO_STATUS_BUSY);
    CHECK(metoo_fx3_poll(&fixture.handler, 0) == METOO_STATUS_OK);
    CHECK(metoo_fx3_poll(&fixture.handler, 1) == METOO_STATUS_OK);
    CHECK(fixture.core.pipe_in_size[0] == 0);
    CHECK(metoo_fx3_poll(&fixture.handler, 2) == METOO_STATUS_OK);
    CHECK(metoo_fx3_response_ready(&fixture.handler));
    CHECK(fixture.core.pipe_in_size[0] == sizeof(bytes));
    CHECK(memcmp(fixture.core.pipe_in_data[0], bytes, sizeof(bytes)) == 0);
    CHECK(GetResponse(&response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_OK && response.transferred == sizeof(bytes));
    return 0;
}

static int TestAsyncPipeOutAndShortRead(void) {
    static const uint8_t bytes[8] = {7, 6, 5, 4, 3, 2, 1, 0};
    uint8_t received[8] = {0};
    metoo_command_t command = Command(METOO_OP_READ_FROM_PIPE_OUT, 0xA0, sizeof(received));
    metoo_response_t response;
    size_t actual = 0;
    Setup();
    CHECK(metoo_fx3_mock_set_pipe_out(&fixture.core, 0xA0, bytes, sizeof(bytes)) == METOO_STATUS_OK);
    CHECK(Submit(&command, 0) == METOO_STATUS_OK);
    CHECK(metoo_fx3_bulk_in_at(&fixture.handler, received, sizeof(received), &actual, 0) == METOO_STATUS_BUSY);
    CHECK(actual == 0 && fixture.core.async_begin_calls == 0);
    CHECK(metoo_fx3_bulk_in_at(&fixture.handler, received, sizeof(received), &actual, 1) == METOO_STATUS_BUSY);
    CHECK(metoo_fx3_poll(&fixture.handler, 1) == METOO_STATUS_OK);
    CHECK(metoo_fx3_poll(&fixture.handler, 2) == METOO_STATUS_OK);
    CHECK(metoo_fx3_poll(&fixture.handler, 3) == METOO_STATUS_OK);
    CHECK(metoo_fx3_response_ready(&fixture.handler));
    CHECK(metoo_fx3_bulk_in_at(&fixture.handler, received, sizeof(received), &actual, 3) == METOO_STATUS_OK);
    CHECK(actual == sizeof(received));
    CHECK(memcmp(received, bytes, sizeof(bytes)) == 0);
    CHECK(GetResponse(&response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_OK && response.transferred == sizeof(bytes));

    Setup();
    memset(received, 0, sizeof(received));
    CHECK(metoo_fx3_mock_set_pipe_out(&fixture.core, 0xA0, bytes, 4) == METOO_STATUS_OK);
    command = Command(METOO_OP_READ_FROM_PIPE_OUT, 0xA0, sizeof(received));
    CHECK(Submit(&command, 0) == METOO_STATUS_OK);
    CHECK(metoo_fx3_bulk_in_at(&fixture.handler, received, sizeof(received), &actual, 0) == METOO_STATUS_BUSY);
    CHECK(metoo_fx3_poll(&fixture.handler, 0) == METOO_STATUS_OK);
    CHECK(metoo_fx3_poll(&fixture.handler, 1) == METOO_STATUS_OK);
    CHECK(metoo_fx3_poll(&fixture.handler, 2) == METOO_STATUS_OK);
    CHECK(metoo_fx3_bulk_in_at(&fixture.handler, received, sizeof(received), &actual, 2) == METOO_STATUS_OK);
    CHECK(actual == 4);
    CHECK(GetResponse(&response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_SHORT_TRANSFER && response.transferred == 4);
    return 0;
}

static int TestBeginDelayAndTimeout(void) {
    metoo_command_t command = Command(METOO_OP_RESET_FPGA, 0, 0);
    metoo_response_t response;
    Setup();
    fixture.core.async_begin_delay = 1;
    CHECK(Submit(&command, 0) == METOO_STATUS_OK);
    CHECK(metoo_fx3_poll(&fixture.handler, 0) == METOO_STATUS_OK);
    CHECK(metoo_fx3_get_state(&fixture.handler) == METOO_FX3_STATE_EXECUTING);
    CHECK(metoo_fx3_poll(&fixture.handler, 1) == METOO_STATUS_OK);
    CHECK(metoo_fx3_poll(&fixture.handler, 2) == METOO_STATUS_OK);
    CHECK(metoo_fx3_response_ready(&fixture.handler));

    Setup();
    fixture.core.async_response_delay = 5;
    command = Command(METOO_OP_RESET_FPGA, 0, 0);
    CHECK(metoo_fx3_init_async(&fixture.handler, &fixture.transport, 2) == METOO_STATUS_OK);
    CHECK(Submit(&command, 10) == METOO_STATUS_OK);
    CHECK(metoo_fx3_poll(&fixture.handler, 10) == METOO_STATUS_OK);
    CHECK(metoo_fx3_poll(&fixture.handler, 11) == METOO_STATUS_OK);
    CHECK(!metoo_fx3_response_ready(&fixture.handler));
    CHECK(metoo_fx3_poll(&fixture.handler, 12) == METOO_STATUS_OK);
    CHECK(fixture.core.async_cancel_calls == 1);
    CHECK(GetResponse(&response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_TIMEOUT);
    return 0;
}

static int TestCancellationAndReuse(void) {
    metoo_command_t command = Command(METOO_OP_RESET_FPGA, 0, 0);
    metoo_response_t response;
    Setup();
    fixture.core.async_response_delay = 2;
    CHECK(Submit(&command, 0) == METOO_STATUS_OK);
    CHECK(metoo_fx3_poll(&fixture.handler, 0) == METOO_STATUS_OK);
    metoo_fx3_cancel(&fixture.handler);
    CHECK(fixture.core.async_cancel_calls == 1);
    CHECK(metoo_fx3_get_state(&fixture.handler) == METOO_FX3_STATE_IDLE);
    fixture.core.async_response_delay = 0;
    command = Command(METOO_OP_GET_DEVICE_INFO, 0, 0);
    CHECK(Submit(&command, 1) == METOO_STATUS_OK);
    CHECK(metoo_fx3_poll(&fixture.handler, 1) == METOO_STATUS_OK);
    CHECK(metoo_fx3_poll(&fixture.handler, 2) == METOO_STATUS_OK);
    CHECK(GetResponse(&response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_OK && response.value == 0x0100);
    return 0;
}

static int TestBufferValidationAfterCompletion(void) {
    static const uint8_t bytes[4] = {1, 2, 3, 4};
    uint8_t received[4] = {0};
    uint8_t other[4] = {0};
    metoo_command_t command = Command(METOO_OP_READ_FROM_PIPE_OUT, 0xA0, sizeof(received));
    size_t actual = 0;
    Setup();
    CHECK(metoo_fx3_mock_set_pipe_out(&fixture.core, 0xA0, bytes, sizeof(bytes)) == METOO_STATUS_OK);
    CHECK(Submit(&command, 0) == METOO_STATUS_OK);
    CHECK(metoo_fx3_bulk_in_at(&fixture.handler, received, sizeof(received), &actual, 0) == METOO_STATUS_BUSY);
    CHECK(metoo_fx3_poll(&fixture.handler, 0) == METOO_STATUS_OK);
    CHECK(metoo_fx3_poll(&fixture.handler, 1) == METOO_STATUS_OK);
    CHECK(metoo_fx3_poll(&fixture.handler, 2) == METOO_STATUS_OK);
    CHECK(metoo_fx3_bulk_in_at(&fixture.handler, other, sizeof(other), &actual, 2) == METOO_STATUS_INVALID_ARGUMENT);
    CHECK(metoo_fx3_bulk_in_at(&fixture.handler, received, sizeof(received), &actual, 2) == METOO_STATUS_OK);
    CHECK(actual == sizeof(received));
    return 0;
}

int main(void) {
    static int (*const tests[])(void) = {
        TestControlDeferredAndBusyResponse,
        TestAsyncPipeIn,
        TestAsyncPipeOutAndShortRead,
        TestBeginDelayAndTimeout,
        TestCancellationAndReuse,
        TestBufferValidationAfterCompletion
    };
    size_t index;
    for (index = 0; index < ARRAY_SIZE(tests); ++index) {
        if (tests[index]() != 0) return 1;
    }
    printf("metoo_fx3_async_ep0_tests: PASS (%u groups)\n", (unsigned)ARRAY_SIZE(tests));
    return 0;
}
