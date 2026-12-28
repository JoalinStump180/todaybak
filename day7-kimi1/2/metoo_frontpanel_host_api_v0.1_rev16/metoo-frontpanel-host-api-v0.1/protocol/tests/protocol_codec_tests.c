#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "metoo/protocol_codec.h"

#define CHECK(expression) do { \
    if (!(expression)) { \
        printf("CHECK failed at line %d: %s\n", __LINE__, #expression); \
        return 1; \
    } \
} while (0)

static const uint8_t kCommandVector[METOO_COMMAND_BYTES] = {
    0x4D, 0x54, 0x01, 0x09, 0x80, 0x00, 0x18, 0x00,
    0x44, 0x33, 0x22, 0x11, 0x88, 0x77, 0x66, 0x55,
    0x00, 0x04, 0x00, 0x00, 0xEF, 0xBE, 0xAD, 0xDE
};

static const uint8_t kResponseVector[METOO_RESPONSE_BYTES] = {
    0x4D, 0x54, 0x01, 0x05, 0x04, 0x03, 0x02, 0x01,
    0xD4, 0xC3, 0xB2, 0xA1, 0x00, 0x10, 0x00, 0x00
};

static int TestCommandKnownVector(void) {
    metoo_command_t command;
    memset(&command, 0, sizeof(command));
    command.op = METOO_OP_WRITE_TO_PIPE_IN;
    command.endpoint = 0x80;
    command.sequence = 0x11223344u;
    command.address = 0x55667788u;
    command.length = 0x00000400u;
    command.data = 0xDEADBEEFu;

    uint8_t encoded[METOO_COMMAND_BYTES];
    memset(encoded, 0xAA, sizeof(encoded));
    CHECK(metoo_command_encode(&command, encoded, sizeof(encoded)) == METOO_STATUS_OK);
    CHECK(memcmp(encoded, kCommandVector, sizeof(encoded)) == 0);

    metoo_command_t decoded;
    memset(&decoded, 0, sizeof(decoded));
    CHECK(metoo_command_decode(encoded, sizeof(encoded), &decoded) == METOO_STATUS_OK);
    CHECK(decoded.op == command.op);
    CHECK(decoded.endpoint == command.endpoint);
    CHECK(decoded.flags == 0);
    CHECK(decoded.sequence == command.sequence);
    CHECK(decoded.address == command.address);
    CHECK(decoded.length == command.length);
    CHECK(decoded.data == command.data);
    return 0;
}

static int TestResponseKnownVector(void) {
    metoo_response_t response;
    response.status = METOO_STATUS_DEVICE_ERROR;
    response.sequence = 0x01020304u;
    response.value = 0xA1B2C3D4u;
    response.transferred = 0x00001000u;

    uint8_t encoded[METOO_RESPONSE_BYTES];
    CHECK(metoo_response_encode(&response, encoded, sizeof(encoded)) == METOO_STATUS_OK);
    CHECK(memcmp(encoded, kResponseVector, sizeof(encoded)) == 0);

    metoo_response_t decoded;
    memset(&decoded, 0, sizeof(decoded));
    CHECK(metoo_response_decode(encoded, sizeof(encoded), &decoded) == METOO_STATUS_OK);
    CHECK(decoded.status == response.status);
    CHECK(decoded.sequence == response.sequence);
    CHECK(decoded.value == response.value);
    CHECK(decoded.transferred == response.transferred);
    return 0;
}

static int TestCommandRejectionAndAtomicity(void) {
    metoo_command_t command;
    memset(&command, 0, sizeof(command));
    uint8_t bytes[METOO_COMMAND_BYTES + 1];
    CHECK(metoo_command_encode(NULL, bytes, sizeof(bytes)) == METOO_STATUS_INVALID_ARGUMENT);
    CHECK(metoo_command_encode(&command, NULL, sizeof(bytes)) == METOO_STATUS_INVALID_ARGUMENT);
    CHECK(metoo_command_encode(&command, bytes, METOO_COMMAND_BYTES - 1) == METOO_STATUS_INVALID_ARGUMENT);
    CHECK(metoo_command_decode(NULL, sizeof(bytes), &command) == METOO_STATUS_INVALID_ARGUMENT);
    CHECK(metoo_command_decode(bytes, sizeof(bytes), NULL) == METOO_STATUS_INVALID_ARGUMENT);
    CHECK(metoo_command_decode(bytes, METOO_COMMAND_BYTES - 1, &command) == METOO_STATUS_INVALID_ARGUMENT);

    memcpy(bytes, kCommandVector, METOO_COMMAND_BYTES);
    metoo_command_t output;
    memset(&output, 0xA5, sizeof(output));
    metoo_command_t original = output;

    bytes[0] ^= 1u;
    CHECK(metoo_command_decode(bytes, METOO_COMMAND_BYTES, &output) == METOO_STATUS_PROTOCOL_ERROR);
    CHECK(memcmp(&output, &original, sizeof(output)) == 0);
    memcpy(bytes, kCommandVector, METOO_COMMAND_BYTES);
    bytes[1] ^= 1u;
    CHECK(metoo_command_decode(bytes, METOO_COMMAND_BYTES, &output) == METOO_STATUS_PROTOCOL_ERROR);
    memcpy(bytes, kCommandVector, METOO_COMMAND_BYTES);
    bytes[2] = 2;
    CHECK(metoo_command_decode(bytes, METOO_COMMAND_BYTES, &output) == METOO_STATUS_UNSUPPORTED);
    memcpy(bytes, kCommandVector, METOO_COMMAND_BYTES);
    bytes[6] = 23;
    CHECK(metoo_command_decode(bytes, METOO_COMMAND_BYTES, &output) == METOO_STATUS_PROTOCOL_ERROR);
    memcpy(bytes, kCommandVector, METOO_COMMAND_BYTES);
    bytes[5] = 1;
    CHECK(metoo_command_decode(bytes, METOO_COMMAND_BYTES, &output) == METOO_STATUS_UNSUPPORTED);
    CHECK(memcmp(&output, &original, sizeof(output)) == 0);

    memcpy(bytes, kCommandVector, METOO_COMMAND_BYTES);
    bytes[3] = 0xFF; /* Opcode validation belongs to the command handler. */
    CHECK(metoo_command_decode(bytes, METOO_COMMAND_BYTES + 1, &output) == METOO_STATUS_OK);
    CHECK(output.op == 0xFF);
    return 0;
}

static int TestResponseRejectionAndAtomicity(void) {
    metoo_response_t response;
    response.status = 0xFFu;
    response.sequence = 1;
    response.value = 2;
    response.transferred = 3;
    uint8_t bytes[METOO_RESPONSE_BYTES];
    CHECK(metoo_response_encode(&response, bytes, sizeof(bytes)) == METOO_STATUS_INVALID_ARGUMENT);
    CHECK(metoo_response_encode(NULL, bytes, sizeof(bytes)) == METOO_STATUS_INVALID_ARGUMENT);
    CHECK(metoo_response_decode(NULL, sizeof(bytes), &response) == METOO_STATUS_INVALID_ARGUMENT);
    CHECK(metoo_response_decode(bytes, METOO_RESPONSE_BYTES - 1, &response) == METOO_STATUS_INVALID_ARGUMENT);

    metoo_response_t output;
    memset(&output, 0x5A, sizeof(output));
    metoo_response_t original = output;
    memcpy(bytes, kResponseVector, sizeof(bytes));
    bytes[0] = 0;
    CHECK(metoo_response_decode(bytes, sizeof(bytes), &output) == METOO_STATUS_PROTOCOL_ERROR);
    CHECK(memcmp(&output, &original, sizeof(output)) == 0);
    memcpy(bytes, kResponseVector, sizeof(bytes));
    bytes[2] = 0xFF;
    CHECK(metoo_response_decode(bytes, sizeof(bytes), &output) == METOO_STATUS_UNSUPPORTED);
    memcpy(bytes, kResponseVector, sizeof(bytes));
    bytes[3] = 0xFF;
    CHECK(metoo_response_decode(bytes, sizeof(bytes), &output) == METOO_STATUS_PROTOCOL_ERROR);
    CHECK(memcmp(&output, &original, sizeof(output)) == 0);
    return 0;
}

static int TestEndianHelpers(void) {
    uint8_t bytes[4];
    metoo_store_u16_le(bytes, 0xABCDu);
    CHECK(bytes[0] == 0xCD && bytes[1] == 0xAB);
    CHECK(metoo_load_u16_le(bytes) == 0xABCDu);
    metoo_store_u32_le(bytes, 0x89ABCDEFu);
    CHECK(bytes[0] == 0xEF && bytes[1] == 0xCD && bytes[2] == 0xAB && bytes[3] == 0x89);
    CHECK(metoo_load_u32_le(bytes) == 0x89ABCDEFu);
    CHECK(metoo_status_is_valid(METOO_STATUS_OK));
    CHECK(metoo_status_is_valid(METOO_STATUS_NO_DEVICE));
    CHECK(!metoo_status_is_valid(0xFF));
    return 0;
}

int main(void) {
    int failures = 0;
    failures += TestCommandKnownVector();
    failures += TestResponseKnownVector();
    failures += TestCommandRejectionAndAtomicity();
    failures += TestResponseRejectionAndAtomicity();
    failures += TestEndianHelpers();
    if (failures == 0) {
        printf("5/5 C codec test groups passed\n");
        return 0;
    }
    printf("%d C codec test groups failed\n", failures);
    return 1;
}
