#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "metoo_fx3_async.h"

#define CHECK(expression) do { \
    if (!(expression)) { \
        printf("CHECK failed at line %d: %s\n", __LINE__, #expression); \
        return 1; \
    } \
} while (0)

#define ARRAY_SIZE(a) (sizeof(a) / sizeof((a)[0]))

typedef struct FakeTransport {
    metoo_command_t command;
    uint8_t unsupported_endpoint;
    uint8_t written[64];
    size_t written_size;
    size_t tx_chunk;
    size_t rx_chunk;
    size_t rx_limit;
    size_t validate_calls;
    size_t begin_calls;
    size_t write_calls;
    size_t read_calls;
    size_t poll_calls;
    size_t cancel_calls;
    size_t begin_delay;
    size_t response_delay;
    metoo_status_t begin_error;
    metoo_status_t write_error;
    metoo_status_t read_error;
    metoo_status_t response_error;
    int force_oversize_write;
    uint8_t response_status;
    uint32_t response_value;
    int32_t response_transferred;
} FakeTransport;

typedef struct Fixture {
    FakeTransport fake;
    metoo_fx3_async_transport_t transport;
    metoo_fx3_async_t executor;
} Fixture;

static Fixture fixture;

static metoo_status_t Validate(void* context, const metoo_command_t* command) {
    FakeTransport* fake = (FakeTransport*)context;
    ++fake->validate_calls;
    return command->endpoint == fake->unsupported_endpoint
        ? METOO_STATUS_UNSUPPORTED : METOO_STATUS_OK;
}

static metoo_status_t Begin(void* context, const metoo_command_t* command) {
    FakeTransport* fake = (FakeTransport*)context;
    ++fake->begin_calls;
    if (fake->begin_delay != 0u) {
        --fake->begin_delay;
        return METOO_STATUS_BUSY;
    }
    if (fake->begin_error != METOO_STATUS_OK) return fake->begin_error;
    fake->command = *command;
    return METOO_STATUS_OK;
}

static metoo_status_t Write(void* context, const uint8_t* data, size_t size,
                            size_t* actual) {
    FakeTransport* fake = (FakeTransport*)context;
    size_t count;
    ++fake->write_calls;
    if (fake->write_error != METOO_STATUS_OK) return fake->write_error;
    if (fake->force_oversize_write) {
        *actual = size + 1u;
        return METOO_STATUS_OK;
    }
    count = size < fake->tx_chunk ? size : fake->tx_chunk;
    if (fake->written_size + count <= sizeof(fake->written)) {
        memcpy(fake->written + fake->written_size, data, count);
        fake->written_size += count;
    }
    *actual = count;
    return METOO_STATUS_OK;
}

static metoo_status_t Read(void* context, uint8_t* data, size_t capacity,
                           size_t* actual) {
    FakeTransport* fake = (FakeTransport*)context;
    size_t index;
    size_t count;
    ++fake->read_calls;
    if (fake->read_error != METOO_STATUS_OK) return fake->read_error;
    if (fake->rx_limit != 0u && fake->response_transferred >= 0 &&
        fake->written_size >= (size_t)fake->response_transferred) {
        *actual = 0;
        return METOO_STATUS_SHORT_TRANSFER;
    }
    count = capacity < fake->rx_chunk ? capacity : fake->rx_chunk;
    if (fake->rx_limit != 0u) {
        const size_t remaining = fake->rx_limit - fake->written_size;
        if (count > remaining) count = remaining;
    }
    for (index = 0; index < count; ++index)
        data[index] = (uint8_t)(fake->written_size + index);
    fake->written_size += count;
    *actual = count;
    if (fake->rx_limit != 0u && fake->written_size == fake->rx_limit)
        return METOO_STATUS_SHORT_TRANSFER;
    return METOO_STATUS_OK;
}

static metoo_status_t PollResponse(void* context, metoo_response_t* response) {
    FakeTransport* fake = (FakeTransport*)context;
    ++fake->poll_calls;
    if (fake->response_delay != 0u) {
        --fake->response_delay;
        return METOO_STATUS_BUSY;
    }
    if (fake->response_error != METOO_STATUS_OK) return fake->response_error;
    memset(response, 0, sizeof(*response));
    response->status = fake->response_status;
    response->value = fake->response_value;
    response->transferred = fake->response_transferred >= 0
        ? (uint32_t)fake->response_transferred : fake->command.length;
    return METOO_STATUS_OK;
}

static void Cancel(void* context) {
    FakeTransport* fake = (FakeTransport*)context;
    ++fake->cancel_calls;
}

static void Setup(uint32_t timeout_ticks) {
    memset(&fixture, 0, sizeof(fixture));
    fixture.fake.response_transferred = -1;
    fixture.fake.unsupported_endpoint = 0xFF;
    fixture.fake.tx_chunk = 4;
    fixture.fake.rx_chunk = 4;
    fixture.transport.context = &fixture.fake;
    fixture.transport.validate = Validate;
    fixture.transport.begin = Begin;
    fixture.transport.write = Write;
    fixture.transport.read = Read;
    fixture.transport.poll_response = PollResponse;
    fixture.transport.cancel = Cancel;
    if (metoo_fx3_async_init(&fixture.executor, &fixture.transport,
                             timeout_ticks) != METOO_STATUS_OK) {
        printf("Setup failed to initialize executor\n");
    }
}

static metoo_command_t Command(uint8_t op, uint8_t endpoint, uint32_t length) {
    metoo_command_t command;
    memset(&command, 0, sizeof(command));
    command.op = op;
    command.endpoint = endpoint;
    command.length = length;
    command.sequence = 0x12345678u;
    return command;
}

static int TestInitAndArguments(void) {
    metoo_command_t command = Command(METOO_OP_RESET_FPGA, 0, 0);
    uint8_t byte = 0;
    metoo_fx3_async_transport_t missing = fixture.transport;
    Setup(8);
    memset(&missing, 0, sizeof(missing));
    CHECK(metoo_fx3_async_init(NULL, &fixture.transport, 1) == METOO_STATUS_INVALID_ARGUMENT);
    CHECK(metoo_fx3_async_init(&fixture.executor, NULL, 1) == METOO_STATUS_INVALID_ARGUMENT);
    CHECK(metoo_fx3_async_init(&fixture.executor, &missing, 1) == METOO_STATUS_INVALID_ARGUMENT);
    missing = fixture.transport;
    missing.poll_response = NULL;
    CHECK(metoo_fx3_async_init(&fixture.executor, &missing, 1) == METOO_STATUS_INVALID_ARGUMENT);
    CHECK(metoo_fx3_async_init(&fixture.executor, &fixture.transport, 0) == METOO_STATUS_INVALID_ARGUMENT);
    Setup(8);
    CHECK(metoo_fx3_async_poll(&fixture.executor, 0) == METOO_STATUS_INVALID_STATE);
    CHECK(metoo_fx3_async_submit(NULL, &command, NULL, 0, NULL, 0, 0) == METOO_STATUS_INVALID_ARGUMENT);
    CHECK(metoo_fx3_async_submit(&fixture.executor, NULL, NULL, 0, NULL, 0, 0) == METOO_STATUS_INVALID_ARGUMENT);
    CHECK(metoo_fx3_async_submit(&fixture.executor, &command, &byte, 1, NULL, 0, 0) == METOO_STATUS_INVALID_ARGUMENT);
    command.op = METOO_OP_WRITE_TO_PIPE_IN;
    command.length = 4;
    CHECK(metoo_fx3_async_submit(&fixture.executor, &command, NULL, 4, NULL, 0, 0) == METOO_STATUS_INVALID_ARGUMENT);
    CHECK(metoo_fx3_async_submit(&fixture.executor, &command, &byte, 5, NULL, 0, 0) == METOO_STATUS_INVALID_ARGUMENT);
    CHECK(metoo_fx3_async_submit(&fixture.executor, &command, &byte, 4, NULL, 0, 0) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_submit(&fixture.executor, &command, &byte, 4, NULL, 0, 0) == METOO_STATUS_BUSY);
    metoo_fx3_async_cancel(&fixture.executor);
    CHECK(fixture.fake.cancel_calls == 0);
    CHECK(metoo_fx3_async_get_state(&fixture.executor) == METOO_FX3_ASYNC_IDLE);
    return 0;
}

static int TestDeferredControlCompletion(void) {
    metoo_command_t command = Command(METOO_OP_RESET_FPGA, 0, 0);
    metoo_response_t response;
    Setup(20);
    fixture.fake.response_delay = 1;
    fixture.fake.response_value = 0xAABBCCDDu;
    CHECK(metoo_fx3_async_submit(&fixture.executor, &command, NULL, 0, NULL, 0, 10) == METOO_STATUS_OK);
    CHECK(fixture.fake.begin_calls == 0);
    CHECK(metoo_fx3_async_poll(&fixture.executor, 10) == METOO_STATUS_OK);
    CHECK(fixture.fake.begin_calls == 1);
    CHECK(metoo_fx3_async_get_state(&fixture.executor) == METOO_FX3_ASYNC_RESPONSE);
    CHECK(metoo_fx3_async_poll(&fixture.executor, 11) == METOO_STATUS_OK);
    CHECK(!metoo_fx3_async_response_ready(&fixture.executor));
    CHECK(metoo_fx3_async_poll(&fixture.executor, 12) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_response_ready(&fixture.executor));
    CHECK(metoo_fx3_async_get_response(&fixture.executor, &response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_OK);
    CHECK(response.sequence == command.sequence);
    CHECK(response.value == fixture.fake.response_value);
    CHECK(fixture.executor.tx_data == NULL && fixture.executor.rx_data == NULL);
    return 0;
}

static int TestBeginDelayAndUnsupportedCapability(void) {
    metoo_command_t command = Command(METOO_OP_RESET_FPGA, 0, 0);
    metoo_response_t response;
    Setup(10);
    fixture.fake.begin_delay = 1;
    CHECK(metoo_fx3_async_submit(&fixture.executor, &command, NULL, 0, NULL, 0, 0) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_poll(&fixture.executor, 0) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_get_state(&fixture.executor) == METOO_FX3_ASYNC_BEGIN);
    CHECK(metoo_fx3_async_poll(&fixture.executor, 1) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_get_state(&fixture.executor) == METOO_FX3_ASYNC_RESPONSE);

    Setup(10);
    command = Command(METOO_OP_WRITE_TO_PIPE_IN, 0x81, 0);
    fixture.fake.unsupported_endpoint = 0x81;
    CHECK(metoo_fx3_async_submit(&fixture.executor, &command, NULL, 0, NULL, 0, 0) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_response_ready(&fixture.executor));
    CHECK(fixture.fake.begin_calls == 0);
    CHECK(metoo_fx3_async_get_response(&fixture.executor, &response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_UNSUPPORTED);
    CHECK(response.sequence == command.sequence);
    return 0;
}

static int TestChunkedPipeIn(void) {
    static const uint8_t bytes[12] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
    metoo_command_t command = Command(METOO_OP_WRITE_TO_PIPE_IN, 0x80, sizeof(bytes));
    metoo_response_t response;
    Setup(20);
    fixture.fake.tx_chunk = 5;
    CHECK(metoo_fx3_async_submit(&fixture.executor, &command, bytes, sizeof(bytes), NULL, 0, 0) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_poll(&fixture.executor, 0) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_poll(&fixture.executor, 1) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_tx_offset(&fixture.executor) == 5);
    CHECK(metoo_fx3_async_poll(&fixture.executor, 2) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_tx_offset(&fixture.executor) == 10);
    CHECK(metoo_fx3_async_poll(&fixture.executor, 3) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_get_state(&fixture.executor) == METOO_FX3_ASYNC_RESPONSE);
    CHECK(metoo_fx3_async_poll(&fixture.executor, 4) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_get_response(&fixture.executor, &response) == METOO_STATUS_OK);
    CHECK(response.transferred == sizeof(bytes));
    CHECK(fixture.fake.written_size == sizeof(bytes));
    CHECK(memcmp(fixture.fake.written, bytes, sizeof(bytes)) == 0);
    return 0;
}

static int TestShortPipeIn(void) {
    static const uint8_t bytes[4] = {9, 8, 7, 6};
    metoo_command_t command = Command(METOO_OP_WRITE_TO_PIPE_IN, 0x80, 12);
    metoo_response_t response;
    Setup(10);
    fixture.fake.response_status = METOO_STATUS_SHORT_TRANSFER;
    fixture.fake.response_transferred = 4;
    CHECK(metoo_fx3_async_submit(&fixture.executor, &command, bytes, sizeof(bytes), NULL, 0, 0) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_poll(&fixture.executor, 0) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_poll(&fixture.executor, 1) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_poll(&fixture.executor, 2) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_get_response(&fixture.executor, &response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_SHORT_TRANSFER);
    CHECK(response.transferred == sizeof(bytes));
    return 0;
}

static int TestChunkedAndShortPipeOut(void) {
    uint8_t bytes[12] = {0};
    uint8_t expected[12];
    size_t index;
    metoo_command_t command = Command(METOO_OP_READ_FROM_PIPE_OUT, 0xA0, sizeof(bytes));
    metoo_response_t response;
    for (index = 0; index < sizeof(expected); ++index) expected[index] = (uint8_t)index;
    Setup(20);
    CHECK(metoo_fx3_async_submit(&fixture.executor, &command, NULL, 0, bytes, sizeof(bytes), 0) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_poll(&fixture.executor, 0) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_poll(&fixture.executor, 1) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_poll(&fixture.executor, 2) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_poll(&fixture.executor, 3) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_rx_offset(&fixture.executor) == sizeof(bytes));
    CHECK(memcmp(bytes, expected, sizeof(bytes)) == 0);
    CHECK(metoo_fx3_async_poll(&fixture.executor, 4) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_get_response(&fixture.executor, &response) == METOO_STATUS_OK);
    CHECK(response.transferred == sizeof(bytes));

    Setup(20);
    memset(bytes, 0, sizeof(bytes));
    fixture.fake.rx_limit = 5;
    fixture.fake.response_status = METOO_STATUS_SHORT_TRANSFER;
    fixture.fake.response_transferred = 5;
    CHECK(metoo_fx3_async_submit(&fixture.executor, &command, NULL, 0, bytes, sizeof(bytes), 0) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_poll(&fixture.executor, 0) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_poll(&fixture.executor, 1) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_poll(&fixture.executor, 2) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_get_state(&fixture.executor) == METOO_FX3_ASYNC_RESPONSE);
    CHECK(metoo_fx3_async_rx_offset(&fixture.executor) == 5);
    CHECK(metoo_fx3_async_poll(&fixture.executor, 3) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_get_response(&fixture.executor, &response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_SHORT_TRANSFER && response.transferred == 5);
    return 0;
}

static int TestTimeoutAndTickWrap(void) {
    metoo_command_t command = Command(METOO_OP_RESET_FPGA, 0, 0);
    metoo_response_t response;
    Setup(4);
    fixture.fake.response_delay = 5;
    CHECK(metoo_fx3_async_submit(&fixture.executor, &command, NULL, 0, NULL, 0, 0xFFFFFFFEu) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_poll(&fixture.executor, 0xFFFFFFFFu) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_poll(&fixture.executor, 0) == METOO_STATUS_OK);
    CHECK(!metoo_fx3_async_response_ready(&fixture.executor));
    CHECK(metoo_fx3_async_poll(&fixture.executor, 2) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_response_ready(&fixture.executor));
    CHECK(fixture.fake.cancel_calls == 1);
    CHECK(metoo_fx3_async_get_response(&fixture.executor, &response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_TIMEOUT);

    Setup(2);
    fixture.fake.begin_delay = 5;
    CHECK(metoo_fx3_async_submit(&fixture.executor, &command, NULL, 0, NULL, 0, 0) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_poll(&fixture.executor, 0) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_poll(&fixture.executor, 2) == METOO_STATUS_OK);
    CHECK(fixture.fake.cancel_calls == 0);
    CHECK(metoo_fx3_async_get_response(&fixture.executor, &response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_TIMEOUT);
    return 0;
}

static int TestCancellationAndReuse(void) {
    static const uint8_t bytes[8] = {0};
    metoo_command_t command = Command(METOO_OP_WRITE_TO_PIPE_IN, 0x80, sizeof(bytes));
    metoo_response_t response;
    Setup(20);
    CHECK(metoo_fx3_async_submit(&fixture.executor, &command, bytes, sizeof(bytes), NULL, 0, 0) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_poll(&fixture.executor, 0) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_poll(&fixture.executor, 1) == METOO_STATUS_OK);
    metoo_fx3_async_cancel(&fixture.executor);
    CHECK(fixture.fake.cancel_calls == 1);
    CHECK(metoo_fx3_async_get_state(&fixture.executor) == METOO_FX3_ASYNC_IDLE);
    CHECK(fixture.executor.tx_data == NULL && fixture.executor.rx_data == NULL);

    command = Command(METOO_OP_RESET_FPGA, 0, 0);
    command.sequence = 99;
    CHECK(metoo_fx3_async_submit(&fixture.executor, &command, NULL, 0, NULL, 0, 2) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_poll(&fixture.executor, 2) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_poll(&fixture.executor, 3) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_get_response(&fixture.executor, &response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_OK && response.sequence == 99);
    return 0;
}

static int TestTransportErrors(void) {
    static const uint8_t bytes[4] = {0};
    metoo_command_t command = Command(METOO_OP_WRITE_TO_PIPE_IN, 0x80, sizeof(bytes));
    metoo_response_t response;
    Setup(10);
    fixture.fake.begin_error = METOO_STATUS_DEVICE_ERROR;
    CHECK(metoo_fx3_async_submit(&fixture.executor, &command, bytes, sizeof(bytes), NULL, 0, 0) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_poll(&fixture.executor, 0) == METOO_STATUS_OK);
    CHECK(fixture.fake.cancel_calls == 0);
    CHECK(metoo_fx3_async_get_response(&fixture.executor, &response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_DEVICE_ERROR);

    Setup(10);
    fixture.fake.write_error = METOO_STATUS_IO_ERROR;
    CHECK(metoo_fx3_async_submit(&fixture.executor, &command, bytes, sizeof(bytes), NULL, 0, 0) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_poll(&fixture.executor, 0) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_poll(&fixture.executor, 1) == METOO_STATUS_OK);
    CHECK(fixture.fake.cancel_calls == 1);
    CHECK(metoo_fx3_async_get_response(&fixture.executor, &response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_IO_ERROR);

    Setup(10);
    fixture.fake.response_error = 0xFF;
    CHECK(metoo_fx3_async_submit(&fixture.executor, &command, bytes, sizeof(bytes), NULL, 0, 0) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_poll(&fixture.executor, 0) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_poll(&fixture.executor, 1) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_poll(&fixture.executor, 2) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_get_response(&fixture.executor, &response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_PROTOCOL_ERROR);
    return 0;
}

static int TestProtocolViolationsAndMissingCallbacks(void) {
    static const uint8_t bytes[4] = {0};
    metoo_command_t command = Command(METOO_OP_WRITE_TO_PIPE_IN, 0x80, sizeof(bytes));
    metoo_response_t response;
    Setup(10);
    fixture.fake.force_oversize_write = 1;
    CHECK(metoo_fx3_async_submit(&fixture.executor, &command, bytes, sizeof(bytes), NULL, 0, 0) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_poll(&fixture.executor, 0) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_poll(&fixture.executor, 1) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_get_response(&fixture.executor, &response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_PROTOCOL_ERROR);
    CHECK(fixture.fake.cancel_calls == 1);

    Setup(10);
    fixture.fake.response_transferred = 5;
    CHECK(metoo_fx3_async_submit(&fixture.executor, &command, bytes, sizeof(bytes), NULL, 0, 0) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_poll(&fixture.executor, 0) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_poll(&fixture.executor, 1) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_poll(&fixture.executor, 2) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_get_response(&fixture.executor, &response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_PROTOCOL_ERROR);

    Setup(10);
    fixture.executor.transport.write = NULL;
    CHECK(metoo_fx3_async_submit(&fixture.executor, &command, bytes, sizeof(bytes), NULL, 0, 0) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_poll(&fixture.executor, 0) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_poll(&fixture.executor, 1) == METOO_STATUS_OK);
    CHECK(metoo_fx3_async_get_response(&fixture.executor, &response) == METOO_STATUS_OK);
    CHECK(response.status == METOO_STATUS_INVALID_STATE);
    return 0;
}

int main(void) {
    static int (*const tests[])(void) = {
        TestInitAndArguments,
        TestDeferredControlCompletion,
        TestBeginDelayAndUnsupportedCapability,
        TestChunkedPipeIn,
        TestShortPipeIn,
        TestChunkedAndShortPipeOut,
        TestTimeoutAndTickWrap,
        TestCancellationAndReuse,
        TestTransportErrors,
        TestProtocolViolationsAndMissingCallbacks
    };
    size_t index;
    for (index = 0; index < ARRAY_SIZE(tests); ++index) {
        if (tests[index]() != 0) return 1;
    }
    printf("metoo_fx3_async_tests: PASS (%u groups)\n", (unsigned)ARRAY_SIZE(tests));
    return 0;
}
