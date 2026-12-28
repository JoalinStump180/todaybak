#include "metoo_fx3_app.h"

#include <stddef.h>
#include <string.h>

#include "metoo_fx3_descriptors.h"

static metoo_fx3_app_t* g_metoo_app = NULL;

static void metoo_fx3_app_stop(metoo_fx3_app_t* app);

static void AppLockInit(metoo_fx3_app_t* app) {
    atomic_flag_clear_explicit(&app->protocol_lock, memory_order_release);
    atomic_init(&app->cancel_pending, 0);
    atomic_init(&app->bulk_out_pending, 0);
    atomic_init(&app->bulk_in_pending, 0);
}

static int AppTryLock(metoo_fx3_app_t* app) {
    return !atomic_flag_test_and_set_explicit(&app->protocol_lock,
                                               memory_order_acquire);
}

static void AppUnlock(metoo_fx3_app_t* app) {
    atomic_flag_clear_explicit(&app->protocol_lock, memory_order_release);
}

static void AppCancelProtocol(metoo_fx3_app_t* app) {
    if (AppTryLock(app)) {
        metoo_fx3_cancel(&app->protocol);
        AppUnlock(app);
    } else {
        atomic_store_explicit(&app->cancel_pending, 1, memory_order_release);
    }
}

static metoo_status_t AppBulkOutLocked(metoo_fx3_app_t* app, uint32_t now_ticks) {
    size_t actual = 0;
    if (metoo_fx3_get_state(&app->protocol) != METOO_FX3_STATE_AWAIT_BULK_OUT)
        return METOO_STATUS_INVALID_STATE;
    return metoo_fx3_bulk_out_at(&app->protocol, &app->bulk_out_token,
        app->protocol.command.length, &actual, now_ticks);
}

static metoo_status_t AppBulkInLocked(metoo_fx3_app_t* app, uint32_t now_ticks) {
    size_t actual = 0;
    const metoo_fx3_state_t state = metoo_fx3_get_state(&app->protocol);
    if (state != METOO_FX3_STATE_AWAIT_BULK_IN &&
        state != METOO_FX3_STATE_EXECUTING &&
        state != METOO_FX3_STATE_RESPONSE_READY)
        return METOO_STATUS_INVALID_STATE;
    return metoo_fx3_bulk_in_at(&app->protocol, &app->bulk_in_token,
        app->protocol.command.length, &actual, now_ticks);
}

/* Called with protocol_lock held. Duplicate DMA producer notifications are
 * harmless once the transaction has left its AWAIT state. */
static metoo_status_t AppProcessEventsLocked(metoo_fx3_app_t* app,
                                             uint32_t now_ticks) {
    metoo_status_t status = METOO_STATUS_OK;
    if (atomic_load_explicit(&app->bulk_out_pending, memory_order_acquire)) {
        atomic_store_explicit(&app->bulk_out_pending, 0, memory_order_release);
        if (metoo_fx3_get_state(&app->protocol) == METOO_FX3_STATE_AWAIT_BULK_OUT)
            status = AppBulkOutLocked(app, now_ticks);
    }
    if (status == METOO_STATUS_OK &&
        atomic_load_explicit(&app->bulk_in_pending, memory_order_acquire)) {
        atomic_store_explicit(&app->bulk_in_pending, 0, memory_order_release);
        if (metoo_fx3_get_state(&app->protocol) == METOO_FX3_STATE_AWAIT_BULK_IN ||
            (metoo_fx3_get_state(&app->protocol) == METOO_FX3_STATE_RESPONSE_READY &&
             app->protocol.async_rx_pending)) {
            status = AppBulkInLocked(app, now_ticks);
            if (status == METOO_STATUS_BUSY) status = METOO_STATUS_OK;
        }
    }
    return status;
}

static void AppStopDma(metoo_fx3_app_t* app) {
    if (app->production_dma && app->dma != NULL)
        metoo_fx3_dma_stop(app->dma);
}

static CyU3PReturnStatus_t metoo_fx3_app_start(metoo_fx3_app_t* app) {
    CyU3PEpConfig_t endpoint_config;
    CyU3PUSBSpeed_t speed;
    uint16_t packet_size;
    CyU3PReturnStatus_t status;

    if (app == NULL) return CY_U3P_ERROR_BAD_ARGUMENT;
    AppCancelProtocol(app);
    AppStopDma(app);
    app->active = CyFalse;

    speed = CyU3PUsbGetSpeed();
    switch (speed) {
        case CY_U3P_FULL_SPEED:
            packet_size = 64;
            break;
        case CY_U3P_HIGH_SPEED:
            packet_size = 512;
            break;
        case CY_U3P_SUPER_SPEED:
            packet_size = 1024;
            break;
        default:
            app->last_error = CY_U3P_ERROR_FAILURE;
            return app->last_error;
    }

    memset(&endpoint_config, 0, sizeof(endpoint_config));
    endpoint_config.enable = CyTrue;
    endpoint_config.epType = CY_U3P_USB_EP_BULK;
    endpoint_config.burstLen = 1;
    endpoint_config.streams = 0;
    endpoint_config.pcktSize = packet_size;

    status = CyU3PSetEpConfig(METOO_FX3_USB_BULK_OUT_EP, &endpoint_config);
    if (status != CY_U3P_SUCCESS) {
        app->last_error = status;
        return status;
    }
    status = CyU3PSetEpConfig(METOO_FX3_USB_BULK_IN_EP, &endpoint_config);
    if (status != CY_U3P_SUCCESS) {
        app->last_error = status;
        metoo_fx3_app_stop(app);
        return status;
    }
    if (app->production_dma) {
        if (app->dma == NULL) {
            app->last_error = CY_U3P_ERROR_BAD_ARGUMENT;
            metoo_fx3_app_stop(app);
            return app->last_error;
        }
        status = metoo_fx3_dma_start(app->dma);
        if (status != CY_U3P_SUCCESS) {
            app->last_error = status;
            metoo_fx3_app_stop(app);
            return status;
        }
    }

    app->last_error = CY_U3P_SUCCESS;
    app->active = CyTrue;
    return CY_U3P_SUCCESS;
}

static void metoo_fx3_app_stop(metoo_fx3_app_t* app) {
    CyU3PEpConfig_t endpoint_config;
    CyU3PReturnStatus_t status;

    if (app == NULL) return;
    app->active = CyFalse;
    AppCancelProtocol(app);
    AppStopDma(app);
    CyU3PUsbFlushEp(METOO_FX3_USB_BULK_OUT_EP);
    CyU3PUsbFlushEp(METOO_FX3_USB_BULK_IN_EP);

    memset(&endpoint_config, 0, sizeof(endpoint_config));
    endpoint_config.enable = CyFalse;
    status = CyU3PSetEpConfig(METOO_FX3_USB_BULK_OUT_EP, &endpoint_config);
    if (status != CY_U3P_SUCCESS && app->last_error == CY_U3P_SUCCESS) {
        app->last_error = status;
    }
    status = CyU3PSetEpConfig(METOO_FX3_USB_BULK_IN_EP, &endpoint_config);
    if (status != CY_U3P_SUCCESS && app->last_error == CY_U3P_SUCCESS) {
        app->last_error = status;
    }
}

void metoo_fx3_app_init(metoo_fx3_app_t* app,
                        const metoo_fx3_backend_t* backend) {
    if (app == NULL) return;
    memset(app, 0, sizeof(*app));
    AppLockInit(app);
    metoo_fx3_init(&app->protocol, backend);
    app->active = CyFalse;
    app->last_error = CY_U3P_SUCCESS;
}

metoo_status_t metoo_fx3_app_init_async(
    metoo_fx3_app_t* app,
    const metoo_fx3_async_transport_t* transport,
    uint32_t timeout_ticks) {
    metoo_status_t status;
    if (app == NULL) return METOO_STATUS_INVALID_ARGUMENT;
    memset(app, 0, sizeof(*app));
    AppLockInit(app);
    status = metoo_fx3_init_async(&app->protocol, transport, timeout_ticks);
    if (status != METOO_STATUS_OK) return status;
    app->active = CyFalse;
    app->last_error = CY_U3P_SUCCESS;
    return METOO_STATUS_OK;
}

metoo_status_t metoo_fx3_app_init_dma(
    metoo_fx3_app_t* app,
    metoo_fx3_dma_transport_t* dma,
    const metoo_fx3_dma_config_t* config,
    uint32_t timeout_ticks) {
    metoo_fx3_dma_config_t dma_config;
    metoo_fx3_async_transport_t transport;
    metoo_status_t status;
    if (app == NULL || dma == NULL || config == NULL)
        return METOO_STATUS_INVALID_ARGUMENT;

    dma_config = *config;
    dma_config.pipe_event_notification = CY_U3P_DMA_CB_PROD_EVENT;
    dma_config.pipe_event_callback = MetooFx3DmaEventCB;
    status = metoo_fx3_dma_init(dma, &dma_config);
    if (status != METOO_STATUS_OK) return status;
    transport = metoo_fx3_dma_async_transport(dma);
    status = metoo_fx3_app_init_async(app, &transport, timeout_ticks);
    if (status != METOO_STATUS_OK) return status;
    app->dma = dma;
    app->production_dma = CyTrue;
    return METOO_STATUS_OK;
}

static metoo_status_t AppNotify(metoo_fx3_app_t* app, int bulk_out) {
    metoo_status_t status;
    if (app == NULL) return METOO_STATUS_INVALID_ARGUMENT;
    if (bulk_out)
        atomic_store_explicit(&app->bulk_out_pending, 1, memory_order_release);
    else
        atomic_store_explicit(&app->bulk_in_pending, 1, memory_order_release);
    if (!AppTryLock(app)) return METOO_STATUS_BUSY;
    status = app->active ? AppProcessEventsLocked(app, CyU3PGetTime())
                         : METOO_STATUS_INVALID_STATE;
    AppUnlock(app);
    return status;
}

metoo_status_t metoo_fx3_app_notify_bulk_out(metoo_fx3_app_t* app) {
    return AppNotify(app, 1);
}

metoo_status_t metoo_fx3_app_notify_bulk_in(metoo_fx3_app_t* app) {
    return AppNotify(app, 0);
}

metoo_status_t metoo_fx3_app_poll(metoo_fx3_app_t* app, uint32_t now_ticks) {
    metoo_status_t status;
    if (app == NULL) return METOO_STATUS_INVALID_ARGUMENT;
    if (!AppTryLock(app)) return METOO_STATUS_BUSY;
    if (atomic_load_explicit(&app->cancel_pending, memory_order_acquire)) {
        metoo_fx3_cancel(&app->protocol);
        atomic_store_explicit(&app->cancel_pending, 0, memory_order_release);
    }
    status = AppProcessEventsLocked(app, now_ticks);
    if (status == METOO_STATUS_OK)
        status = metoo_fx3_poll(&app->protocol, now_ticks);
    if (status == METOO_STATUS_OK && app->production_dma &&
        metoo_fx3_get_state(&app->protocol) == METOO_FX3_STATE_RESPONSE_READY &&
        app->protocol.async_rx_pending) {
        /* Zero-copy DMA has already committed the USB data. Release the
         * protocol's receive token so the final EP0 response can be collected. */
        status = AppBulkInLocked(app, now_ticks);
    }
    AppUnlock(app);
    return status;
}

CyU3PReturnStatus_t metoo_fx3_app_usb_init(metoo_fx3_app_t* app) {
    static const struct {
        CyU3PUSBSetDescType_t type;
        uint8_t index;
        const uint8_t* descriptor;
    } descriptors[] = {
        {CY_U3P_USB_SET_SS_DEVICE_DESCR, 0, MetooFx3Usb30DeviceDescriptor},
        {CY_U3P_USB_SET_HS_DEVICE_DESCR, 0, MetooFx3Usb20DeviceDescriptor},
        {CY_U3P_USB_SET_SS_BOS_DESCR, 0, MetooFx3UsbBosDescriptor},
        {CY_U3P_USB_SET_DEVQUAL_DESCR, 0, MetooFx3UsbDeviceQualifierDescriptor},
        {CY_U3P_USB_SET_SS_CONFIG_DESCR, 0, MetooFx3UsbSsConfigDescriptor},
        {CY_U3P_USB_SET_HS_CONFIG_DESCR, 0, MetooFx3UsbHsConfigDescriptor},
        {CY_U3P_USB_SET_FS_CONFIG_DESCR, 0, MetooFx3UsbFsConfigDescriptor},
        {CY_U3P_USB_SET_STRING_DESCR, 0, MetooFx3UsbStringLangIdDescriptor},
        {CY_U3P_USB_SET_STRING_DESCR, METOO_FX3_USB_MANUFACTURER_INDEX,
         MetooFx3UsbManufacturerDescriptor},
        {CY_U3P_USB_SET_STRING_DESCR, METOO_FX3_USB_PRODUCT_INDEX,
         MetooFx3UsbProductDescriptor},
        {CY_U3P_USB_SET_STRING_DESCR, METOO_FX3_USB_SERIAL_INDEX,
         MetooFx3UsbSerialDescriptor}
    };
    CyU3PReturnStatus_t status;
    size_t index;

    if (app == NULL) return CY_U3P_ERROR_BAD_ARGUMENT;
    if (g_metoo_app != NULL) return CY_U3P_ERROR_FAILURE;
    g_metoo_app = app;
    app->last_error = CY_U3P_SUCCESS;

    status = CyU3PUsbStart();
    if (status != CY_U3P_SUCCESS) goto fail;
    CyU3PUsbRegisterSetupCallback(MetooFx3UsbSetupCB, CyTrue);
    CyU3PUsbRegisterEventCallback(MetooFx3UsbEventCB);
    CyU3PUsbRegisterEpEvtCallback(MetooFx3UsbEpEventCB, CYU3P_USBEP_NAK_EVT,
        (uint16_t)(1u << METOO_FX3_USB_BULK_OUT_EP),
        (uint16_t)(1u << (METOO_FX3_USB_BULK_IN_EP & 0x7Fu)));

    for (index = 0; index < sizeof(descriptors) / sizeof(descriptors[0]); ++index) {
        status = CyU3PUsbSetDesc(descriptors[index].type,
                                 descriptors[index].index,
                                 (uint8_t*)descriptors[index].descriptor);
        if (status != CY_U3P_SUCCESS) goto fail;
    }

    status = CyU3PConnectState(CyTrue, CyTrue);
    if (status != CY_U3P_SUCCESS) goto fail;
    app->last_error = CY_U3P_SUCCESS;
    return CY_U3P_SUCCESS;

fail:
    app->last_error = status;
    app->active = CyFalse;
    AppCancelProtocol(app);
    AppStopDma(app);
    (void)CyU3PUsbStop();
    g_metoo_app = NULL;
    return status;
}

void metoo_fx3_app_usb_shutdown(metoo_fx3_app_t* app) {
    if (app == NULL || g_metoo_app != app) return;
    metoo_fx3_app_stop(app);
    CyU3PConnectState(CyFalse, CyFalse);
    (void)CyU3PUsbStop();
    g_metoo_app = NULL;
}

CyBool_t metoo_fx3_app_is_active(const metoo_fx3_app_t* app) {
    return app != NULL ? app->active : CyFalse;
}

CyU3PReturnStatus_t metoo_fx3_app_last_error(const metoo_fx3_app_t* app) {
    return app != NULL ? app->last_error : CY_U3P_ERROR_BAD_ARGUMENT;
}

CyBool_t MetooFx3UsbSetupCB(uint32_t setupdat0, uint32_t setupdat1) {
    metoo_fx3_app_t* app = g_metoo_app;
    uint8_t request_type;
    uint8_t request;
    uint16_t value;
    uint16_t index;
    uint16_t length;

    if (app == NULL) return CyFalse;
    request_type = (uint8_t)(setupdat0 & CY_U3P_USB_REQUEST_TYPE_MASK);
    request = (uint8_t)((setupdat0 & CY_U3P_USB_REQUEST_MASK) >>
                        CY_U3P_USB_REQUEST_POS);
    value = (uint16_t)((setupdat0 & CY_U3P_USB_VALUE_MASK) >>
                       CY_U3P_USB_VALUE_POS);
    index = (uint16_t)((setupdat1 & CY_U3P_USB_INDEX_MASK) >>
                       CY_U3P_USB_INDEX_POS);
    length = (uint16_t)((setupdat1 & CY_U3P_USB_LENGTH_MASK) >>
                        CY_U3P_USB_LENGTH_POS);

    /* The SDK completes endpoint halt clearing after our protocol cleanup. */
    if ((request_type & CY_U3P_USB_TYPE_MASK) == CY_U3P_USB_STANDARD_RQT &&
        (request_type & CY_U3P_USB_TARGET_MASK) == CY_U3P_USB_TARGET_ENDPT &&
        request == CY_U3P_USB_SC_CLEAR_FEATURE &&
        value == CY_U3P_USBX_FS_EP_HALT && app->active &&
        (index == METOO_FX3_USB_BULK_OUT_EP ||
         index == METOO_FX3_USB_BULK_IN_EP)) {
        AppCancelProtocol(app);
        CyU3PUsbFlushEp((uint8_t)index);
        CyU3PUsbResetEp((uint8_t)index);
        return CyFalse;
    }

    if (!app->active || value != 0 || index != 0) return CyFalse;

    if (request_type == METOO_FX3_USB_VENDOR_DEVICE_OUT &&
        request == METOO_USB_REQUEST_SUBMIT_COMMAND &&
        length == METOO_COMMAND_BYTES) {
        uint8_t packet[METOO_COMMAND_BYTES];
        uint16_t received = 0;
        CyU3PReturnStatus_t status = CyU3PUsbGetEP0Data(length, packet, &received);
        if (status != CY_U3P_SUCCESS || received != sizeof(packet)) {
            return CyFalse;
        }
        metoo_status_t submit_status;
        if (!AppTryLock(app)) return CyFalse;
        submit_status = metoo_fx3_submit_command_at(&app->protocol, packet,
            sizeof(packet), CyU3PGetTime());
        if (submit_status == METOO_STATUS_OK && app->production_dma &&
            metoo_fx3_get_state(&app->protocol) == METOO_FX3_STATE_AWAIT_BULK_IN) {
            /* Prefetch into the USB DMA channel. The host may issue its bulk IN
             * request before or after data arrives; no USB buffer is committed
             * until GPIF supplies it. A NAK event is only a fallback signal. */
            submit_status = AppBulkInLocked(app, CyU3PGetTime());
            if (submit_status == METOO_STATUS_BUSY) submit_status = METOO_STATUS_OK;
        }
        AppUnlock(app);
        return submit_status == METOO_STATUS_OK ? CyTrue : CyFalse;
    }

    if (request_type == METOO_FX3_USB_VENDOR_DEVICE_IN &&
        request == METOO_USB_REQUEST_GET_RESPONSE &&
        length == METOO_RESPONSE_BYTES) {
        uint8_t response[METOO_RESPONSE_BYTES];
        size_t response_size = 0;
        metoo_status_t response_status;
        if (!AppTryLock(app)) return CyFalse;
        response_status = metoo_fx3_get_response(&app->protocol, response,
            sizeof(response), &response_size);
        AppUnlock(app);
        if (response_status != METOO_STATUS_OK ||
            response_size != sizeof(response)) {
            return CyFalse;
        }
        return CyU3PUsbSendEP0Data((uint16_t)response_size, response) ==
                       CY_U3P_SUCCESS ? CyTrue : CyFalse;
    }

    return CyFalse;
}

void MetooFx3UsbEventCB(CyU3PUsbEventType_t event, uint16_t event_data) {
    metoo_fx3_app_t* app = g_metoo_app;
    if (app == NULL) return;

    switch (event) {
        case CY_U3P_USB_EVENT_SETCONF:
            if (event_data == METOO_FX3_USB_CONFIGURATION) {
                (void)metoo_fx3_app_start(app);
            } else {
                metoo_fx3_app_stop(app);
            }
            break;
        case CY_U3P_USB_EVENT_RESET:
        case CY_U3P_USB_EVENT_DISCONNECT:
            metoo_fx3_app_stop(app);
            break;
        default:
            break;
    }
}

void MetooFx3UsbEpEventCB(CyU3PUsbEpEvtType event,
                          CyU3PUSBSpeed_t speed, uint8_t endpoint) {
    metoo_fx3_app_t* app = g_metoo_app;
    (void)speed;
    if (app == NULL || event != CYU3P_USBEP_NAK_EVT ||
        endpoint != METOO_FX3_USB_BULK_IN_EP) return;
    (void)metoo_fx3_app_notify_bulk_in(app);
}

void MetooFx3DmaEventCB(CyU3PDmaChannel* channel, CyU3PDmaCbType_t type,
                        CyU3PDmaCBInput_t* input) {
    metoo_fx3_app_t* app = g_metoo_app;
    (void)input;
    if (app == NULL || app->dma == NULL || type != CY_U3P_DMA_CB_PROD_EVENT)
        return;
    if (channel == &app->dma->tx_channel)
        (void)metoo_fx3_app_notify_bulk_out(app);
}
