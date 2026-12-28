#ifndef METOO_PROTOCOL_CODEC_H_INCLUDED
#define METOO_PROTOCOL_CODEC_H_INCLUDED

#include <stddef.h>
#include <stdint.h>

#include "metoo/protocol.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Native C representations. Never transmit these structures directly. */
typedef struct metoo_command {
    uint8_t op;
    uint8_t endpoint;
    uint8_t flags;
    uint32_t sequence;
    uint32_t address;
    uint32_t length;
    uint32_t data;
} metoo_command_t;

typedef struct metoo_response {
    uint8_t status; /* Raw status byte, validated before conversion to an enum. */
    uint32_t sequence;
    uint32_t value;
    uint32_t transferred;
} metoo_response_t;

/* Alignment- and endian-safe helpers, also usable by FX3 firmware. */
void metoo_store_u16_le(uint8_t* output, uint16_t value);
void metoo_store_u32_le(uint8_t* output, uint32_t value);
uint16_t metoo_load_u16_le(const uint8_t* input);
uint32_t metoo_load_u32_le(const uint8_t* input);

/* Returns 1 for a status value defined by protocol v0.1, otherwise 0. */
int metoo_status_is_valid(uint8_t status);

/*
 * Encoders require at least METOO_COMMAND_BYTES / METOO_RESPONSE_BYTES.
 * Decoders modify their output only after the complete packet validates.
 */
metoo_status_t metoo_command_encode(const metoo_command_t* command,
                                    uint8_t* output,
                                    size_t output_size);
metoo_status_t metoo_command_decode(const uint8_t* input,
                                    size_t input_size,
                                    metoo_command_t* command);
metoo_status_t metoo_response_encode(const metoo_response_t* response,
                                     uint8_t* output,
                                     size_t output_size);
metoo_status_t metoo_response_decode(const uint8_t* input,
                                     size_t input_size,
                                     metoo_response_t* response);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* METOO_PROTOCOL_CODEC_H_INCLUDED */
