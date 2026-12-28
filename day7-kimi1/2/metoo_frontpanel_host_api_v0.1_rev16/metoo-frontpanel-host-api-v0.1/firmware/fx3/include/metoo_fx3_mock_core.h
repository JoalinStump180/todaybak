#ifndef METOO_FX3_MOCK_CORE_H_INCLUDED
#define METOO_FX3_MOCK_CORE_H_INCLUDED

#include "metoo_fx3_ep0.h"

#ifdef __cplusplus
extern "C" {
#endif

#define METOO_FX3_MOCK_MAX_DATA_BYTES 1024u

typedef struct metoo_fx3_mock_core {
    uint32_t wire_in_staging[METOO_WIRE_ENDPOINT_COUNT];
    uint32_t wire_in_committed[METOO_WIRE_ENDPOINT_COUNT];
    uint32_t wire_out_live[METOO_WIRE_ENDPOINT_COUNT];
    uint32_t wire_out_snapshot[METOO_WIRE_ENDPOINT_COUNT];
    uint32_t trigger_in_last[METOO_TRIGGER_ENDPOINT_COUNT];
    uint32_t trigger_out_live[METOO_TRIGGER_ENDPOINT_COUNT];
    uint32_t trigger_out_snapshot[METOO_TRIGGER_ENDPOINT_COUNT];
    size_t wire_in_commit_count;

    uint8_t pipe_in_data[32][METOO_FX3_MOCK_MAX_DATA_BYTES];
    size_t pipe_in_size[32];
    uint8_t pipe_out_data[32][METOO_FX3_MOCK_MAX_DATA_BYTES];
    size_t pipe_out_size[32];

    uint32_t register_address;
    uint32_t register_value;
    uint8_t configured_bitstream[METOO_FX3_MOCK_MAX_DATA_BYTES];
    size_t configured_size;
    int fpga_configured;
    int front_panel_enabled;
    size_t reset_count;
    uint8_t injected_execute_error;

    metoo_command_t async_command;
    uint8_t async_tx[METOO_FX3_MOCK_MAX_DATA_BYTES];
    uint8_t async_rx[METOO_FX3_MOCK_MAX_DATA_BYTES];
    size_t async_tx_size;
    size_t async_rx_size;
    size_t async_begin_delay;
    size_t async_response_delay;
    size_t async_begin_calls;
    size_t async_execute_calls;
    size_t async_cancel_calls;
} metoo_fx3_mock_core_t;

void metoo_fx3_mock_init(metoo_fx3_mock_core_t* core);
metoo_fx3_backend_t metoo_fx3_mock_backend(metoo_fx3_mock_core_t* core);
metoo_fx3_async_transport_t metoo_fx3_mock_async_transport(metoo_fx3_mock_core_t* core);
metoo_status_t metoo_fx3_mock_set_pipe_out(metoo_fx3_mock_core_t* core,
                                           uint8_t endpoint,
                                           const uint8_t* data,
                                           size_t size);
void metoo_fx3_mock_inject_error(metoo_fx3_mock_core_t* core, metoo_status_t status);
metoo_status_t metoo_fx3_mock_execute(void* context,
                                      const metoo_command_t* command,
                                      const uint8_t* tx_data,
                                      size_t tx_size,
                                      uint8_t* rx_data,
                                      size_t rx_size,
                                      metoo_response_t* response);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* METOO_FX3_MOCK_CORE_H_INCLUDED */
