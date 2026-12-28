#ifndef METOO_FX3_DMA_TRANSPORT_H_INCLUDED
#define METOO_FX3_DMA_TRANSPORT_H_INCLUDED

#include "cyu3dma.h"
#include "metoo_fx3_async.h"

#ifdef __cplusplus
extern "C" {
#endif

#define METOO_FX3_DMA_COMMAND_CHANNEL  0x01u
#define METOO_FX3_DMA_RESPONSE_CHANNEL 0x02u
#define METOO_FX3_DMA_TX_CHANNEL       0x04u
#define METOO_FX3_DMA_RX_CHANNEL       0x08u
#define METOO_FX3_DMA_ALL_CHANNELS     0x0Fu

typedef struct metoo_fx3_dma_config {
    CyU3PDmaSocketId_t command_socket;
    CyU3PDmaSocketId_t response_socket;
    CyU3PDmaSocketId_t pipe_in_socket;
    CyU3PDmaSocketId_t pipe_out_socket;
    CyU3PDmaSocketId_t usb_out_socket;
    CyU3PDmaSocketId_t usb_in_socket;
    uint16_t command_buffer_size;
    uint16_t command_buffer_count;
    uint16_t pipe_buffer_size;
    uint16_t pipe_buffer_count;
    uint32_t wire_in_mask;
    uint32_t wire_out_mask;
    uint32_t trigger_in_mask;
    uint32_t trigger_out_mask;
    uint32_t pipe_in_mask;
    uint32_t pipe_out_mask;
    uint32_t bt_pipe_in_mask;
    uint32_t bt_pipe_out_mask;
    int register_enabled;
    /* Optional producer-event hook for the two pipe channels. Command and
     * response channels remain worker-polled and do not use this callback. */
    uint32_t pipe_event_notification;
    CyU3PDmaCallback_t pipe_event_callback;
} metoo_fx3_dma_config_t;

typedef struct metoo_fx3_dma_transport {
    metoo_fx3_dma_config_t config;
    CyU3PDmaChannel command_channel;
    CyU3PDmaChannel response_channel;
    CyU3PDmaChannel tx_channel;
    CyU3PDmaChannel rx_channel;
    CyU3PReturnStatus_t last_error;
    uint8_t created_mask;
    uint8_t active_mask;
    int initialized;
} metoo_fx3_dma_transport_t;

/* Safe defaults: all endpoint capabilities are disabled until configured. */
metoo_fx3_dma_config_t metoo_fx3_dma_default_config(void);
metoo_status_t metoo_fx3_dma_init(
    metoo_fx3_dma_transport_t* transport,
    const metoo_fx3_dma_config_t* config);

/* Call after USB endpoints and the real GPIF configuration are ready. */
CyU3PReturnStatus_t metoo_fx3_dma_start(metoo_fx3_dma_transport_t* transport);
void metoo_fx3_dma_stop(metoo_fx3_dma_transport_t* transport);
CyU3PReturnStatus_t metoo_fx3_dma_last_error(
    const metoo_fx3_dma_transport_t* transport);

metoo_fx3_async_transport_t metoo_fx3_dma_async_transport(
    metoo_fx3_dma_transport_t* transport);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* METOO_FX3_DMA_TRANSPORT_H_INCLUDED */
