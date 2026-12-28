#ifndef METOO_TEST_CY_U3USB_H_INCLUDED
#define METOO_TEST_CY_U3USB_H_INCLUDED

#include <stddef.h>
#include <stdint.h>

#include "cyu3error.h"
#include "cyu3types.h"

#ifdef __cplusplus
extern "C" {
#endif

#define CY_U3P_USB_REQUEST_TYPE_MASK  0x000000FFu
#define CY_U3P_USB_REQUEST_MASK       0x0000FF00u
#define CY_U3P_USB_REQUEST_POS        8u
#define CY_U3P_USB_VALUE_MASK         0xFFFF0000u
#define CY_U3P_USB_VALUE_POS          16u
#define CY_U3P_USB_INDEX_MASK         0x0000FFFFu
#define CY_U3P_USB_INDEX_POS          0u
#define CY_U3P_USB_LENGTH_MASK        0xFFFF0000u
#define CY_U3P_USB_LENGTH_POS         16u
#define CY_U3P_USB_TYPE_MASK          0x00000060u
#define CY_U3P_USB_TARGET_MASK        0x0000001Fu
#define CY_U3P_USB_STANDARD_RQT       0x00u
#define CY_U3P_USB_VENDOR_RQT         0x40u
#define CY_U3P_USB_TARGET_DEVICE      0x00u
#define CY_U3P_USB_TARGET_INTF        0x01u
#define CY_U3P_USB_TARGET_ENDPT       0x02u
#define CY_U3P_USB_SC_CLEAR_FEATURE   0x01u
#define CY_U3P_USB_SC_SET_FEATURE     0x03u
#define CY_U3P_USBX_FS_EP_HALT        0x0000u
#define CY_U3P_USB_EP_BULK            0x02u

typedef enum CyU3PUSBSetDescType_t {
    CY_U3P_USB_SET_SS_DEVICE_DESCR = 0,
    CY_U3P_USB_SET_HS_DEVICE_DESCR,
    CY_U3P_USB_SET_SS_BOS_DESCR,
    CY_U3P_USB_SET_DEVQUAL_DESCR,
    CY_U3P_USB_SET_SS_CONFIG_DESCR,
    CY_U3P_USB_SET_HS_CONFIG_DESCR,
    CY_U3P_USB_SET_FS_CONFIG_DESCR,
    CY_U3P_USB_SET_STRING_DESCR
} CyU3PUSBSetDescType_t;

typedef enum CyU3PUSBSpeed_t {
    CY_U3P_NOT_CONNECTED = 0,
    CY_U3P_FULL_SPEED,
    CY_U3P_HIGH_SPEED,
    CY_U3P_SUPER_SPEED
} CyU3PUSBSpeed_t;

typedef enum CyU3PUsbEventType_t {
    CY_U3P_USB_EVENT_CONNECT = 0,
    CY_U3P_USB_EVENT_DISCONNECT,
    CY_U3P_USB_EVENT_SUSPEND,
    CY_U3P_USB_EVENT_RESUME,
    CY_U3P_USB_EVENT_RESET,
    CY_U3P_USB_EVENT_SETCONF
} CyU3PUsbEventType_t;

typedef enum CyU3PUsbEpEvtType {
    CYU3P_USBEP_NAK_EVT = 1,
    CYU3P_USBEP_ZLP_EVT = 2,
    CYU3P_USBEP_SLP_EVT = 4,
    CYU3P_USBEP_ISOERR_EVT = 8,
    CYU3P_USBEP_SS_RETRY_EVT = 16,
    CYU3P_USBEP_SS_SEQERR_EVT = 32,
    CYU3P_USBEP_SS_STREAMERR_EVT = 64
} CyU3PUsbEpEvtType;

typedef int CyU3PUsbEpType_t;

typedef struct CyU3PEpConfig_t {
    CyBool_t enable;
    CyU3PUsbEpType_t epType;
    uint32_t burstLen;
    uint32_t streams;
    uint16_t pcktSize;
} CyU3PEpConfig_t;

typedef CyBool_t (*CyU3PUSBSetupCb_t)(uint32_t setupdat0, uint32_t setupdat1);
typedef void (*CyU3PUSBEventCb_t)(CyU3PUsbEventType_t event, uint16_t event_data);
typedef void (*CyU3PUsbEpEvtCb_t)(CyU3PUsbEpEvtType event,
                                  CyU3PUSBSpeed_t speed, uint8_t endpoint);

CyU3PReturnStatus_t CyU3PUsbStart(void);
CyU3PReturnStatus_t CyU3PUsbStop(void);
void CyU3PUsbRegisterSetupCallback(CyU3PUSBSetupCb_t callback, CyBool_t fast_enum);
void CyU3PUsbRegisterEventCallback(CyU3PUSBEventCb_t callback);
void CyU3PUsbRegisterEpEvtCallback(CyU3PUsbEpEvtCb_t callback,
                                   uint32_t event_mask,
                                   uint16_t out_endpoint_mask,
                                   uint16_t in_endpoint_mask);
CyU3PReturnStatus_t CyU3PUsbSetDesc(CyU3PUSBSetDescType_t type,
                                    uint8_t index,
                                    uint8_t* descriptor);
CyU3PReturnStatus_t CyU3PConnectState(CyBool_t enable, CyBool_t super_speed);
CyU3PUSBSpeed_t CyU3PUsbGetSpeed(void);
CyU3PReturnStatus_t CyU3PSetEpConfig(uint8_t endpoint, CyU3PEpConfig_t* config);
void CyU3PUsbFlushEp(uint8_t endpoint);
void CyU3PUsbResetEp(uint8_t endpoint);
void CyU3PUsbStall(uint8_t endpoint, CyBool_t stall, CyBool_t toggle_reset);
CyU3PReturnStatus_t CyU3PUsbGetEP0Data(uint16_t count,
                                       uint8_t* buffer,
                                       uint16_t* read_count);
CyU3PReturnStatus_t CyU3PUsbSendEP0Data(uint16_t count, uint8_t* buffer);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* METOO_TEST_CY_U3USB_H_INCLUDED */
