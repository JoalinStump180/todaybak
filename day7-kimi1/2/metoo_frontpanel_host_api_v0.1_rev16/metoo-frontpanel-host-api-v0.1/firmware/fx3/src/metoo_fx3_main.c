#include "cyu3os.h"
#include "cyu3system.h"
#include "metoo_fx3_app.h"
#include "metoo_fx3_mock_core.h"

#define METOO_FX3_BACKEND_MOCK 0
#define METOO_FX3_BACKEND_DMA  1
#ifndef METOO_FX3_BACKEND
#define METOO_FX3_BACKEND METOO_FX3_BACKEND_MOCK
#endif
#if METOO_FX3_BACKEND != METOO_FX3_BACKEND_MOCK && \
    METOO_FX3_BACKEND != METOO_FX3_BACKEND_DMA
#error "Unknown METOO_FX3_BACKEND"
#endif
#if METOO_FX3_BACKEND == METOO_FX3_BACKEND_DMA
/* Step 3B must add the matching CyU3PGpifLoad/Start calls. Requiring the real
 * generated header here prevents a production selection from silently using a
 * fictional configuration. Board capabilities still default to disabled. */
#ifndef METOO_FX3_GPIF_CONFIG_HEADER
#error "DMA backend requires METOO_FX3_GPIF_CONFIG_HEADER for the real generated GPIF header"
#endif
#include METOO_FX3_GPIF_CONFIG_HEADER
#endif

#define METOO_FX3_THREAD_STACK_BYTES  0x1000u
#define METOO_FX3_THREAD_PRIORITY     8u
#define METOO_FX3_ASYNC_TIMEOUT_TICKS 5000u

static CyU3PThread g_metoo_thread;
static metoo_fx3_app_t g_metoo_app;
static metoo_fx3_mock_core_t g_metoo_mock;
#if METOO_FX3_BACKEND == METOO_FX3_BACKEND_DMA
static metoo_fx3_dma_transport_t g_metoo_dma;
#endif

static void MetooFx3AppThreadEntry(uint32_t input) {
    (void)input;

#if METOO_FX3_BACKEND == METOO_FX3_BACKEND_DMA
    {
        /* Safe production default: a board port must explicitly enable only
         * endpoints implemented by its FPGA image before hardware use. */
        const metoo_fx3_dma_config_t config = metoo_fx3_dma_default_config();
        if (metoo_fx3_app_init_dma(&g_metoo_app, &g_metoo_dma, &config,
                METOO_FX3_ASYNC_TIMEOUT_TICKS) != METOO_STATUS_OK) {
            for (;;) {
            }
        }
    }
#else
    metoo_fx3_async_transport_t transport;
    metoo_fx3_mock_init(&g_metoo_mock);
    transport = metoo_fx3_mock_async_transport(&g_metoo_mock);
    if (metoo_fx3_app_init_async(&g_metoo_app, &transport,
                                 METOO_FX3_ASYNC_TIMEOUT_TICKS) != METOO_STATUS_OK) {
        for (;;) {
        }
    }
#endif
    if (metoo_fx3_app_usb_init(&g_metoo_app) != CY_U3P_SUCCESS) {
        for (;;) {
        }
    }

    for (;;) {
        /* USB callbacks only submit/retrieve protocol state. This worker owns
         * executor advancement and never waits for FPGA completion. */
        (void)metoo_fx3_app_poll(&g_metoo_app, CyU3PGetTime());
        CyU3PThreadSleep(1);
    }
}

void CyFxApplicationDefine(void) {
    void* stack = CyU3PMemAlloc(METOO_FX3_THREAD_STACK_BYTES);
    const uint32_t status = CyU3PThreadCreate(
        &g_metoo_thread,
        "metoo_fx3",
        MetooFx3AppThreadEntry,
        0,
        stack,
        METOO_FX3_THREAD_STACK_BYTES,
        METOO_FX3_THREAD_PRIORITY,
        METOO_FX3_THREAD_PRIORITY,
        CYU3P_NO_TIME_SLICE,
        CYU3P_AUTO_START);
    if (status != CY_U3P_SUCCESS) {
        for (;;) {
        }
    }
}

int main(void) {
    CyU3PSysClockConfig_t clock_config;
    CyU3PIoMatrixConfig_t io_config;
    CyU3PReturnStatus_t status;

    clock_config.setSysClk400 = CyTrue;
    clock_config.cpuClkDiv = 2;
    clock_config.dmaClkDiv = 2;
    clock_config.mmioClkDiv = 2;
    clock_config.useStandbyClk = CyFalse;
    clock_config.clkSrc = CY_U3P_SYS_CLK;

    status = CyU3PDeviceInit(&clock_config);
    if (status != CY_U3P_SUCCESS) {
        for (;;) {
        }
    }
    status = CyU3PDeviceCacheControl(CyTrue, CyFalse, CyFalse);
    if (status != CY_U3P_SUCCESS) {
        for (;;) {
        }
    }

    /* Provisional 32-bit GPIF-capable IO configuration; no optional LPP blocks. */
    io_config.useUart = CyFalse;
    io_config.useI2C = CyFalse;
    io_config.useI2S = CyFalse;
    io_config.useSpi = CyFalse;
    io_config.s0Mode = CY_U3P_SPORT_INACTIVE;
    io_config.s1Mode = CY_U3P_SPORT_INACTIVE;
    io_config.isDQ32Bit = CyTrue;
    io_config.lppMode = CY_U3P_IO_MATRIX_LPP_DEFAULT;
    io_config.gpioSimpleEn[0] = 0;
    io_config.gpioSimpleEn[1] = 0;
    io_config.gpioComplexEn[0] = 0;
    io_config.gpioComplexEn[1] = 0;
    status = CyU3PDeviceConfigureIOMatrix(&io_config);
    if (status != CY_U3P_SUCCESS) {
        for (;;) {
        }
    }

    CyU3PKernelEntry();
    return 0;
}
