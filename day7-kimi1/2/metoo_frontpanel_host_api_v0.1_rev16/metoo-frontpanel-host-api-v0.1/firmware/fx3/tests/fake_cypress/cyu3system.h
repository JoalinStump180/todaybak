#ifndef METOO_TEST_CY_U3SYSTEM_H_INCLUDED
#define METOO_TEST_CY_U3SYSTEM_H_INCLUDED

#include <stdint.h>

#include "cyu3error.h"
#include "cyu3types.h"

#define CY_U3P_SYS_CLK                 0u
#define CY_U3P_SPORT_INACTIVE          0u
#define CY_U3P_IO_MATRIX_LPP_DEFAULT   0u

typedef struct CyU3PSysClockConfig_t {
    CyBool_t setSysClk400;
    uint32_t cpuClkDiv;
    uint32_t dmaClkDiv;
    uint32_t mmioClkDiv;
    CyBool_t useStandbyClk;
    uint32_t clkSrc;
} CyU3PSysClockConfig_t;

typedef struct CyU3PIoMatrixConfig_t {
    CyBool_t useUart;
    CyBool_t useI2C;
    CyBool_t useI2S;
    CyBool_t useSpi;
    uint32_t s0Mode;
    uint32_t s1Mode;
    CyBool_t isDQ32Bit;
    uint32_t lppMode;
    uint32_t gpioSimpleEn[2];
    uint32_t gpioComplexEn[2];
} CyU3PIoMatrixConfig_t;

CyU3PReturnStatus_t CyU3PDeviceInit(const CyU3PSysClockConfig_t* config);
CyU3PReturnStatus_t CyU3PDeviceCacheControl(CyBool_t instruction,
                                            CyBool_t data,
                                            CyBool_t dma);
CyU3PReturnStatus_t CyU3PDeviceConfigureIOMatrix(
    const CyU3PIoMatrixConfig_t* config);

#endif /* METOO_TEST_CY_U3SYSTEM_H_INCLUDED */
