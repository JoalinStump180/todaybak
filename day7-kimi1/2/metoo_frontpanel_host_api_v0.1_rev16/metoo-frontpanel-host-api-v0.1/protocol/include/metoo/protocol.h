#ifndef METOO_PROTOCOL_H_INCLUDED
#define METOO_PROTOCOL_H_INCLUDED

/*
 * Metoo FrontPanel shared host/firmware protocol, draft v0.1.
 *
 * This is an original protocol for the metoo project. It does not describe
 * Opal Kelly's private USB protocol. Core operation values 0x0-0xC match the
 * Stage 7.1 okCore host_cmd_op encodings.
 *
 * All multibyte wire fields are little-endian. C/C++ structures in the host
 * API are native representations and must be serialized before transmission.
 */

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define METOO_PROTOCOL_VERSION_MAJOR       0x01u
#define METOO_PROTOCOL_VERSION_MINOR       0x00u
#define METOO_PROTOCOL_MAGIC_0             0x4Du /* 'M' */
#define METOO_PROTOCOL_MAGIC_1             0x54u /* 'T' */

#define METOO_COMMAND_BYTES                24u
#define METOO_RESPONSE_BYTES               16u

/* Command packet offsets. */
#define METOO_CMD_MAGIC_0_OFFSET           0u
#define METOO_CMD_MAGIC_1_OFFSET           1u
#define METOO_CMD_VERSION_OFFSET           2u
#define METOO_CMD_OP_OFFSET                3u
#define METOO_CMD_ENDPOINT_OFFSET          4u
#define METOO_CMD_FLAGS_OFFSET             5u
#define METOO_CMD_HEADER_SIZE_OFFSET       6u  /* uint16_t LE; must be 24 */
#define METOO_CMD_SEQUENCE_OFFSET          8u  /* uint32_t LE */
#define METOO_CMD_ADDRESS_OFFSET           12u /* uint32_t LE */
#define METOO_CMD_LENGTH_OFFSET            16u /* uint32_t LE */
#define METOO_CMD_DATA_OFFSET              20u /* uint32_t LE */

/* Response packet offsets. */
#define METOO_RSP_MAGIC_0_OFFSET           0u
#define METOO_RSP_MAGIC_1_OFFSET           1u
#define METOO_RSP_VERSION_OFFSET           2u
#define METOO_RSP_STATUS_OFFSET            3u
#define METOO_RSP_SEQUENCE_OFFSET          4u  /* uint32_t LE */
#define METOO_RSP_VALUE_OFFSET             8u  /* uint32_t LE */
#define METOO_RSP_TRANSFERRED_OFFSET       12u /* uint32_t LE; byte count */

/* Provisional USB mapping: EP0 vendor commands plus two bulk data endpoints. */
#define METOO_USB_REQUEST_SUBMIT_COMMAND   0x4Du
#define METOO_USB_REQUEST_GET_RESPONSE     0x4Eu
#define METOO_USB_DEFAULT_BULK_OUT_EP      0x01u
#define METOO_USB_DEFAULT_BULK_IN_EP       0x81u
#define METOO_USB_DEFAULT_TIMEOUT_MS       5000u

/* FrontPanel-style endpoint address ranges. */
#define METOO_EP_WIRE_IN_BASE              0x00u
#define METOO_EP_WIRE_IN_LIMIT             0x20u
#define METOO_EP_WIRE_OUT_BASE             0x20u
#define METOO_EP_WIRE_OUT_LIMIT            0x40u
#define METOO_EP_TRIGGER_IN_BASE           0x40u
#define METOO_EP_TRIGGER_IN_LIMIT          0x60u
#define METOO_EP_TRIGGER_OUT_BASE          0x60u
#define METOO_EP_TRIGGER_OUT_LIMIT         0x80u
#define METOO_EP_PIPE_IN_BASE              0x80u
#define METOO_EP_PIPE_IN_LIMIT             0xA0u
#define METOO_EP_PIPE_OUT_BASE             0xA0u
#define METOO_EP_PIPE_OUT_LIMIT            0xC0u

#define METOO_WIRE_ENDPOINT_COUNT          32u
#define METOO_TRIGGER_ENDPOINT_COUNT       32u
#define METOO_PIPE_ALIGNMENT_BYTES         4u

/*
 * Pipe length fields and public host buffer sizes are bytes. For the two
 * block-throttled operations, command.data is the block size in 32-bit words,
 * matching okCore. A public byte count must therefore be divided by four
 * before encoding it into command.data.
 */

/* Stage 7.1 okCore operations. These are forwarded to host_cmd_op. */
typedef enum metoo_core_op {
    METOO_OP_SET_WIRE_IN          = 0x0,
    METOO_OP_UPDATE_WIRE_INS      = 0x1,
    METOO_OP_UPDATE_WIRE_OUTS     = 0x2,
    METOO_OP_GET_WIRE_OUT         = 0x3,
    METOO_OP_ACTIVATE_TRIGGER_IN  = 0x4,
    METOO_OP_UPDATE_TRIGGER_OUTS  = 0x5,
    METOO_OP_GET_TRIGGER_OUT      = 0x6,
    METOO_OP_WRITE_REGISTER       = 0x7,
    METOO_OP_READ_REGISTER        = 0x8,
    METOO_OP_WRITE_TO_PIPE_IN     = 0x9,
    METOO_OP_READ_FROM_PIPE_OUT   = 0xA,
    METOO_OP_WRITE_TO_BT_PIPE_IN  = 0xB,
    METOO_OP_READ_FROM_BT_PIPE_OUT = 0xC
} metoo_core_op_t;

/* Device-management operations are handled by FX3 firmware, not okCore. */
typedef enum metoo_device_op {
    METOO_OP_GET_DEVICE_INFO       = 0x80,
    METOO_OP_IS_FRONTPANEL_ENABLED = 0x81,
    METOO_OP_RESET_FPGA            = 0x82,
    METOO_OP_CONFIGURE_BEGIN       = 0x83,
    METOO_OP_CONFIGURE_END         = 0x84
} metoo_device_op_t;

/* Shared status values. Some host-side statuses never appear on the wire. */
typedef enum metoo_status {
    METOO_STATUS_OK                 = 0,
    METOO_STATUS_INVALID_COMMAND    = 1,
    METOO_STATUS_INVALID_ARGUMENT   = 2,
    METOO_STATUS_BUSY               = 3,
    METOO_STATUS_UNSUPPORTED        = 4,
    METOO_STATUS_DEVICE_ERROR       = 5,
    METOO_STATUS_TIMEOUT            = 6,
    METOO_STATUS_IO_ERROR           = 7,
    METOO_STATUS_PROTOCOL_ERROR     = 8,
    METOO_STATUS_SHORT_TRANSFER     = 9,
    METOO_STATUS_NOT_OPEN           = 10,
    METOO_STATUS_INVALID_STATE      = 11,
    METOO_STATUS_CANCELLED          = 12,
    METOO_STATUS_NOT_IMPLEMENTED    = 13,
    METOO_STATUS_NO_DEVICE          = 14
} metoo_status_t;

#if defined(__cplusplus)
static_assert(METOO_COMMAND_BYTES == 24, "Unexpected command packet size");
static_assert(METOO_RESPONSE_BYTES == 16, "Unexpected response packet size");
#else
_Static_assert(METOO_COMMAND_BYTES == 24, "Unexpected command packet size");
_Static_assert(METOO_RESPONSE_BYTES == 16, "Unexpected response packet size");
#endif

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* METOO_PROTOCOL_H_INCLUDED */
