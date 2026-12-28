#ifndef METOO_FX3_DESCRIPTORS_H_INCLUDED
#define METOO_FX3_DESCRIPTORS_H_INCLUDED

#include <stdint.h>

#include "metoo_fx3_usb_identity.h"

#ifdef __cplusplus
extern "C" {
#endif

extern const uint8_t MetooFx3Usb30DeviceDescriptor[];
extern const uint8_t MetooFx3Usb20DeviceDescriptor[];
extern const uint8_t MetooFx3UsbBosDescriptor[];
extern const uint8_t MetooFx3UsbDeviceQualifierDescriptor[];
extern const uint8_t MetooFx3UsbSsConfigDescriptor[];
extern const uint8_t MetooFx3UsbHsConfigDescriptor[];
extern const uint8_t MetooFx3UsbFsConfigDescriptor[];
extern const uint8_t MetooFx3UsbStringLangIdDescriptor[];
extern const uint8_t MetooFx3UsbManufacturerDescriptor[];
extern const uint8_t MetooFx3UsbProductDescriptor[];
extern const uint8_t MetooFx3UsbSerialDescriptor[];

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* METOO_FX3_DESCRIPTORS_H_INCLUDED */
