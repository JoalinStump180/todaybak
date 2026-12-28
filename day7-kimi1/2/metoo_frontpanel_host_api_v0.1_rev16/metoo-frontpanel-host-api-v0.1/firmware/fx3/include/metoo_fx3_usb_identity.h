#ifndef METOO_FX3_USB_IDENTITY_H_INCLUDED
#define METOO_FX3_USB_IDENTITY_H_INCLUDED

#include <stdint.h>

/*
 * Provisional identity from the Cypress AN65974 Slave FIFO example.
 * These values are for bench enumeration only. They are not an assigned metoo
 * product identity and must be replaced before distributing a product.
 */
#ifndef METOO_FX3_USB_VID
#define METOO_FX3_USB_VID                 0x04B4u
#endif
#ifndef METOO_FX3_USB_PID
#define METOO_FX3_USB_PID                 0x00F1u
#endif

#define METOO_FX3_USB_INTERFACE_NUMBER    0u
#define METOO_FX3_USB_CONFIGURATION       1u
#define METOO_FX3_USB_BULK_OUT_EP         0x01u
#define METOO_FX3_USB_BULK_IN_EP          0x81u

#define METOO_FX3_USB_VENDOR_DEVICE_OUT   0x40u
#define METOO_FX3_USB_VENDOR_DEVICE_IN    0xC0u

#define METOO_FX3_USB_LANGID_EN_US        0x0409u
#define METOO_FX3_USB_MANUFACTURER_INDEX  1u
#define METOO_FX3_USB_PRODUCT_INDEX       2u
#define METOO_FX3_USB_SERIAL_INDEX        3u

#define METOO_FX3_USB_LE_BYTE(value)      ((uint8_t)((value) & 0xFFu))
#define METOO_FX3_USB_HE_BYTE(value)      ((uint8_t)((value) >> 8))

#endif /* METOO_FX3_USB_IDENTITY_H_INCLUDED */
