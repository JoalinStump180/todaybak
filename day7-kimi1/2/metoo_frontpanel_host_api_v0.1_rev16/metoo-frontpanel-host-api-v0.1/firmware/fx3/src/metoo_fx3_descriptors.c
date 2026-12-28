#include "metoo_fx3_descriptors.h"
#include "metoo/protocol.h"

/* Original metoo descriptors using standard USB descriptor values. */
#define METOO_USB_DESC_DEVICE              0x01u
#define METOO_USB_DESC_CONFIGURATION       0x02u
#define METOO_USB_DESC_STRING              0x03u
#define METOO_USB_DESC_INTERFACE           0x04u
#define METOO_USB_DESC_ENDPOINT            0x05u
#define METOO_USB_DESC_DEVICE_QUALIFIER    0x06u
#define METOO_USB_DESC_BOS                 0x0Fu
#define METOO_USB_DESC_DEVICE_CAPABILITY   0x10u
#define METOO_USB_DESC_SS_EP_COMPANION     0x30u
#define METOO_USB_BULK_ENDPOINT            0x02u
#define METOO_USB_VENDOR_INTERFACE_CLASS   0xFFu

const uint8_t MetooFx3Usb30DeviceDescriptor[] __attribute__((aligned(32))) = {
    0x12, METOO_USB_DESC_DEVICE,
    0x00, 0x03,
    0x00, 0x00, 0x00,
    0x09,
    METOO_FX3_USB_LE_BYTE(METOO_FX3_USB_VID),
    METOO_FX3_USB_HE_BYTE(METOO_FX3_USB_VID),
    METOO_FX3_USB_LE_BYTE(METOO_FX3_USB_PID),
    METOO_FX3_USB_HE_BYTE(METOO_FX3_USB_PID),
    0x00, 0x00,
    METOO_FX3_USB_MANUFACTURER_INDEX,
    METOO_FX3_USB_PRODUCT_INDEX,
    METOO_FX3_USB_SERIAL_INDEX,
    0x01
};

const uint8_t MetooFx3Usb20DeviceDescriptor[] __attribute__((aligned(32))) = {
    0x12, METOO_USB_DESC_DEVICE,
    0x10, 0x02,
    0x00, 0x00, 0x00,
    0x40,
    METOO_FX3_USB_LE_BYTE(METOO_FX3_USB_VID),
    METOO_FX3_USB_HE_BYTE(METOO_FX3_USB_VID),
    METOO_FX3_USB_LE_BYTE(METOO_FX3_USB_PID),
    METOO_FX3_USB_HE_BYTE(METOO_FX3_USB_PID),
    0x00, 0x00,
    METOO_FX3_USB_MANUFACTURER_INDEX,
    METOO_FX3_USB_PRODUCT_INDEX,
    METOO_FX3_USB_SERIAL_INDEX,
    0x01
};

const uint8_t MetooFx3UsbBosDescriptor[] __attribute__((aligned(32))) = {
    0x05, METOO_USB_DESC_BOS,
    0x16, 0x00,
    0x02,

    0x07, METOO_USB_DESC_DEVICE_CAPABILITY,
    0x02,
    0x02, 0x00, 0x00, 0x00,

    0x0A, METOO_USB_DESC_DEVICE_CAPABILITY,
    0x03,
    0x00,
    0x0E, 0x00,
    0x03,
    0x00,
    0x00, 0x00
};

const uint8_t MetooFx3UsbDeviceQualifierDescriptor[] __attribute__((aligned(32))) = {
    0x0A, METOO_USB_DESC_DEVICE_QUALIFIER,
    0x00, 0x02,
    0x00, 0x00, 0x00,
    0x40,
    0x01,
    0x00
};

const uint8_t MetooFx3UsbSsConfigDescriptor[] __attribute__((aligned(32))) = {
    0x09, METOO_USB_DESC_CONFIGURATION,
    0x2C, 0x00,
    0x01,
    METOO_FX3_USB_CONFIGURATION,
    0x00,
    0x80,
    0x32,

    0x09, METOO_USB_DESC_INTERFACE,
    METOO_FX3_USB_INTERFACE_NUMBER,
    0x00,
    0x02,
    METOO_USB_VENDOR_INTERFACE_CLASS,
    0x00, 0x00,
    0x00,

    0x07, METOO_USB_DESC_ENDPOINT,
    METOO_FX3_USB_BULK_OUT_EP,
    METOO_USB_BULK_ENDPOINT,
    0x00, 0x04,
    0x00,

    0x06, METOO_USB_DESC_SS_EP_COMPANION,
    0x00,
    0x00,
    0x00, 0x00,

    0x07, METOO_USB_DESC_ENDPOINT,
    METOO_FX3_USB_BULK_IN_EP,
    METOO_USB_BULK_ENDPOINT,
    0x00, 0x04,
    0x00,

    0x06, METOO_USB_DESC_SS_EP_COMPANION,
    0x00,
    0x00,
    0x00, 0x00
};

const uint8_t MetooFx3UsbHsConfigDescriptor[] __attribute__((aligned(32))) = {
    0x09, METOO_USB_DESC_CONFIGURATION,
    0x20, 0x00,
    0x01,
    METOO_FX3_USB_CONFIGURATION,
    0x00,
    0x80,
    0x32,

    0x09, METOO_USB_DESC_INTERFACE,
    METOO_FX3_USB_INTERFACE_NUMBER,
    0x00,
    0x02,
    METOO_USB_VENDOR_INTERFACE_CLASS,
    0x00, 0x00,
    0x00,

    0x07, METOO_USB_DESC_ENDPOINT,
    METOO_FX3_USB_BULK_OUT_EP,
    METOO_USB_BULK_ENDPOINT,
    0x00, 0x02,
    0x00,

    0x07, METOO_USB_DESC_ENDPOINT,
    METOO_FX3_USB_BULK_IN_EP,
    METOO_USB_BULK_ENDPOINT,
    0x00, 0x02,
    0x00
};

const uint8_t MetooFx3UsbFsConfigDescriptor[] __attribute__((aligned(32))) = {
    0x09, METOO_USB_DESC_CONFIGURATION,
    0x20, 0x00,
    0x01,
    METOO_FX3_USB_CONFIGURATION,
    0x00,
    0x80,
    0x32,

    0x09, METOO_USB_DESC_INTERFACE,
    METOO_FX3_USB_INTERFACE_NUMBER,
    0x00,
    0x02,
    METOO_USB_VENDOR_INTERFACE_CLASS,
    0x00, 0x00,
    0x00,

    0x07, METOO_USB_DESC_ENDPOINT,
    METOO_FX3_USB_BULK_OUT_EP,
    METOO_USB_BULK_ENDPOINT,
    0x40, 0x00,
    0x00,

    0x07, METOO_USB_DESC_ENDPOINT,
    METOO_FX3_USB_BULK_IN_EP,
    METOO_USB_BULK_ENDPOINT,
    0x40, 0x00,
    0x00
};

const uint8_t MetooFx3UsbStringLangIdDescriptor[] __attribute__((aligned(32))) = {
    0x04, METOO_USB_DESC_STRING,
    METOO_FX3_USB_LE_BYTE(METOO_FX3_USB_LANGID_EN_US),
    METOO_FX3_USB_HE_BYTE(METOO_FX3_USB_LANGID_EN_US)
};

const uint8_t MetooFx3UsbManufacturerDescriptor[] __attribute__((aligned(32))) = {
    0x0C, METOO_USB_DESC_STRING,
    'M', 0x00, 'e', 0x00, 't', 0x00, 'o', 0x00, 'o', 0x00
};

const uint8_t MetooFx3UsbProductDescriptor[] __attribute__((aligned(32))) = {
    0x2A, METOO_USB_DESC_STRING,
    'M', 0x00, 'e', 0x00, 't', 0x00, 'o', 0x00, 'o', 0x00,
    ' ', 0x00,
    'F', 0x00, 'X', 0x00, '3', 0x00,
    ' ', 0x00,
    'F', 0x00, 'r', 0x00, 'o', 0x00, 'n', 0x00, 't', 0x00,
    'P', 0x00, 'a', 0x00, 'n', 0x00, 'e', 0x00, 'l', 0x00
};

const uint8_t MetooFx3UsbSerialDescriptor[] __attribute__((aligned(32))) = {
    0x16, METOO_USB_DESC_STRING,
    'M', 0x00, 'E', 0x00, 'T', 0x00, 'O', 0x00, 'O', 0x00,
    '-', 0x00,
    '0', 0x00, '0', 0x00, '0', 0x00, '1', 0x00
};

_Static_assert(sizeof(MetooFx3Usb30DeviceDescriptor) == 18,
               "USB device descriptor size");
_Static_assert(sizeof(MetooFx3UsbBosDescriptor) == 22,
               "BOS descriptor size");
_Static_assert(sizeof(MetooFx3UsbSsConfigDescriptor) == 44,
               "SuperSpeed configuration descriptor size");
_Static_assert(sizeof(MetooFx3UsbHsConfigDescriptor) == 32,
               "High-speed configuration descriptor size");
_Static_assert(sizeof(MetooFx3UsbFsConfigDescriptor) == 32,
               "Full-speed configuration descriptor size");
_Static_assert(METOO_FX3_USB_BULK_OUT_EP == METOO_USB_DEFAULT_BULK_OUT_EP,
               "Descriptor and protocol bulk OUT endpoints differ");
_Static_assert(METOO_FX3_USB_BULK_IN_EP == METOO_USB_DEFAULT_BULK_IN_EP,
               "Descriptor and protocol bulk IN endpoints differ");

/* Keep the final descriptor cache-line aligned and isolated. */
const uint8_t MetooFx3UsbDescriptorAlignBuffer[32] __attribute__((aligned(32)));
