#include "metoo/protocol_codec.h"

#include <string.h>

void metoo_store_u16_le(uint8_t* output, uint16_t value) {
    output[0] = (uint8_t)(value & 0xFFu);
    output[1] = (uint8_t)((value >> 8) & 0xFFu);
}

void metoo_store_u32_le(uint8_t* output, uint32_t value) {
    output[0] = (uint8_t)(value & 0xFFu);
    output[1] = (uint8_t)((value >> 8) & 0xFFu);
    output[2] = (uint8_t)((value >> 16) & 0xFFu);
    output[3] = (uint8_t)((value >> 24) & 0xFFu);
}

uint16_t metoo_load_u16_le(const uint8_t* input) {
    return (uint16_t)((uint16_t)input[0] |
                      (uint16_t)((uint16_t)input[1] << 8));
}

uint32_t metoo_load_u32_le(const uint8_t* input) {
    return (uint32_t)input[0] |
           ((uint32_t)input[1] << 8) |
           ((uint32_t)input[2] << 16) |
           ((uint32_t)input[3] << 24);
}

int metoo_status_is_valid(uint8_t status) {
    return status <= (uint8_t)METOO_STATUS_NO_DEVICE;
}

static metoo_status_t ValidatePrefix(const uint8_t* input) {
    if (input[METOO_CMD_MAGIC_0_OFFSET] != METOO_PROTOCOL_MAGIC_0 ||
        input[METOO_CMD_MAGIC_1_OFFSET] != METOO_PROTOCOL_MAGIC_1) {
        return METOO_STATUS_PROTOCOL_ERROR;
    }
    if (input[METOO_CMD_VERSION_OFFSET] != METOO_PROTOCOL_VERSION_MAJOR) {
        return METOO_STATUS_UNSUPPORTED;
    }
    return METOO_STATUS_OK;
}

metoo_status_t metoo_command_encode(const metoo_command_t* command,
                                    uint8_t* output,
                                    size_t output_size) {
    if (command == NULL || output == NULL || output_size < METOO_COMMAND_BYTES) {
        return METOO_STATUS_INVALID_ARGUMENT;
    }

    memset(output, 0, METOO_COMMAND_BYTES);
    output[METOO_CMD_MAGIC_0_OFFSET] = METOO_PROTOCOL_MAGIC_0;
    output[METOO_CMD_MAGIC_1_OFFSET] = METOO_PROTOCOL_MAGIC_1;
    output[METOO_CMD_VERSION_OFFSET] = METOO_PROTOCOL_VERSION_MAJOR;
    output[METOO_CMD_OP_OFFSET] = command->op;
    output[METOO_CMD_ENDPOINT_OFFSET] = command->endpoint;
    output[METOO_CMD_FLAGS_OFFSET] = command->flags;
    metoo_store_u16_le(output + METOO_CMD_HEADER_SIZE_OFFSET, METOO_COMMAND_BYTES);
    metoo_store_u32_le(output + METOO_CMD_SEQUENCE_OFFSET, command->sequence);
    metoo_store_u32_le(output + METOO_CMD_ADDRESS_OFFSET, command->address);
    metoo_store_u32_le(output + METOO_CMD_LENGTH_OFFSET, command->length);
    metoo_store_u32_le(output + METOO_CMD_DATA_OFFSET, command->data);
    return METOO_STATUS_OK;
}

metoo_status_t metoo_command_decode(const uint8_t* input,
                                    size_t input_size,
                                    metoo_command_t* command) {
    if (input == NULL || command == NULL || input_size < METOO_COMMAND_BYTES) {
        return METOO_STATUS_INVALID_ARGUMENT;
    }

    const metoo_status_t prefix_status = ValidatePrefix(input);
    if (prefix_status != METOO_STATUS_OK) return prefix_status;
    if (metoo_load_u16_le(input + METOO_CMD_HEADER_SIZE_OFFSET) != METOO_COMMAND_BYTES) {
        return METOO_STATUS_PROTOCOL_ERROR;
    }
    if (input[METOO_CMD_FLAGS_OFFSET] != 0u) return METOO_STATUS_UNSUPPORTED;

    metoo_command_t parsed;
    parsed.op = input[METOO_CMD_OP_OFFSET];
    parsed.endpoint = input[METOO_CMD_ENDPOINT_OFFSET];
    parsed.flags = input[METOO_CMD_FLAGS_OFFSET];
    parsed.sequence = metoo_load_u32_le(input + METOO_CMD_SEQUENCE_OFFSET);
    parsed.address = metoo_load_u32_le(input + METOO_CMD_ADDRESS_OFFSET);
    parsed.length = metoo_load_u32_le(input + METOO_CMD_LENGTH_OFFSET);
    parsed.data = metoo_load_u32_le(input + METOO_CMD_DATA_OFFSET);
    *command = parsed;
    return METOO_STATUS_OK;
}

metoo_status_t metoo_response_encode(const metoo_response_t* response,
                                     uint8_t* output,
                                     size_t output_size) {
    if (response == NULL || output == NULL || output_size < METOO_RESPONSE_BYTES) {
        return METOO_STATUS_INVALID_ARGUMENT;
    }
    if (!metoo_status_is_valid((uint8_t)response->status)) {
        return METOO_STATUS_INVALID_ARGUMENT;
    }

    memset(output, 0, METOO_RESPONSE_BYTES);
    output[METOO_RSP_MAGIC_0_OFFSET] = METOO_PROTOCOL_MAGIC_0;
    output[METOO_RSP_MAGIC_1_OFFSET] = METOO_PROTOCOL_MAGIC_1;
    output[METOO_RSP_VERSION_OFFSET] = METOO_PROTOCOL_VERSION_MAJOR;
    output[METOO_RSP_STATUS_OFFSET] = (uint8_t)response->status;
    metoo_store_u32_le(output + METOO_RSP_SEQUENCE_OFFSET, response->sequence);
    metoo_store_u32_le(output + METOO_RSP_VALUE_OFFSET, response->value);
    metoo_store_u32_le(output + METOO_RSP_TRANSFERRED_OFFSET, response->transferred);
    return METOO_STATUS_OK;
}

metoo_status_t metoo_response_decode(const uint8_t* input,
                                     size_t input_size,
                                     metoo_response_t* response) {
    if (input == NULL || response == NULL || input_size < METOO_RESPONSE_BYTES) {
        return METOO_STATUS_INVALID_ARGUMENT;
    }

    const metoo_status_t prefix_status = ValidatePrefix(input);
    if (prefix_status != METOO_STATUS_OK) return prefix_status;
    if (!metoo_status_is_valid(input[METOO_RSP_STATUS_OFFSET])) {
        return METOO_STATUS_PROTOCOL_ERROR;
    }

    metoo_response_t parsed;
    parsed.status = input[METOO_RSP_STATUS_OFFSET];
    parsed.sequence = metoo_load_u32_le(input + METOO_RSP_SEQUENCE_OFFSET);
    parsed.value = metoo_load_u32_le(input + METOO_RSP_VALUE_OFFSET);
    parsed.transferred = metoo_load_u32_le(input + METOO_RSP_TRANSFERRED_OFFSET);
    *response = parsed;
    return METOO_STATUS_OK;
}
