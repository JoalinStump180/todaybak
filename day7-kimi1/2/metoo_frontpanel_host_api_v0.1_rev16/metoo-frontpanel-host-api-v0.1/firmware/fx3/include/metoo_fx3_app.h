#ifndef METOO_FX3_APP_H_INCLUDED
#define METOO_FX3_APP_H_INCLUDED

#include <stdatomic.h>

#include "cyu3types.h"
#include "cyu3error.h"
#include "cyu3os.h"
#include "cyu3usb.h"
#include "metoo_fx3_ep0.h"
#include "metoo_fx3_dma_transport.h"
#include "metoo_fx3_usb_identity.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct metoo_fx3_app {
    metoo_fx3_ep0_t protocol;
    CyBool_t active;
    CyU3PReturnStatus_t last_error;
    atomic_flag protocol_lock;
    atomic_int cancel_pending;
    atomic_int bulk_out_pending;
    atomic_int bulk_in_pending;
    metoo_fx3_dma_transport_t* dma;
    CyBool_t production_dma;
    /* Stable identity tokens for the zero-copy DMA executor. No USB payload is
     * stored in these bytes; Cypress DMA owns all bulk data buffers. */
    uint8_t bulk_out_token;
    uint8_t bulk_in_token;
} metoo_fx3_app_t;

/* Initialize ownership only; USB hardware initialization is a separate step. */
void metoo_fx3_app_init(metoo_fx3_app_t* app,
                        const metoo_fx3_backend_t* backend);
metoo_status_t metoo_fx3_app_init_async(
    metoo_fx3_app_t* app,
    const metoo_fx3_async_transport_t* transport,
    uint32_t timeout_ticks);
/* Initialize the production DMA backend. Endpoint capabilities come from the
 * caller's board configuration; safe defaults keep every endpoint disabled.
 * DMA channels start only after SET_CONFIGURATION configures both USB endpoints. */
metoo_status_t metoo_fx3_app_init_dma(
    metoo_fx3_app_t* app,
    metoo_fx3_dma_transport_t* dma,
    const metoo_fx3_dma_config_t* config,
    uint32_t timeout_ticks);

/* Nonblocking event entry points used by Cypress DMA/USB callbacks. Busy means
 * the event remains pending for the application worker to consume. */
metoo_status_t metoo_fx3_app_notify_bulk_out(metoo_fx3_app_t* app);
metoo_status_t metoo_fx3_app_notify_bulk_in(metoo_fx3_app_t* app);

/* Advance at most one executor action. Busy means another context currently
 * owns the short protocol lock; call again from the worker loop. */
metoo_status_t metoo_fx3_app_poll(metoo_fx3_app_t* app, uint32_t now_ticks);

/* One process-wide Cypress USB callback target is supported, as on one FX3. */
CyU3PReturnStatus_t metoo_fx3_app_usb_init(metoo_fx3_app_t* app);
void metoo_fx3_app_usb_shutdown(metoo_fx3_app_t* app);

CyBool_t metoo_fx3_app_is_active(const metoo_fx3_app_t* app);
CyU3PReturnStatus_t metoo_fx3_app_last_error(const metoo_fx3_app_t* app);

/* Cypress callback entry points. Applications normally call usb_init instead. */
CyBool_t MetooFx3UsbSetupCB(uint32_t setupdat0, uint32_t setupdat1);
void MetooFx3UsbEventCB(CyU3PUsbEventType_t event, uint16_t event_data);
void MetooFx3UsbEpEventCB(CyU3PUsbEpEvtType event,
                          CyU3PUSBSpeed_t speed, uint8_t endpoint);
void MetooFx3DmaEventCB(CyU3PDmaChannel* channel, CyU3PDmaCbType_t type,
                        CyU3PDmaCBInput_t* input);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* METOO_FX3_APP_H_INCLUDED */
