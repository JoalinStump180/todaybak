#ifndef METOO_TEST_FAKE_LIBUSB_H_INCLUDED
#define METOO_TEST_FAKE_LIBUSB_H_INCLUDED

/* Minimal libusb-1.0 ABI surface used by metoo::LibUsbIo. Tests only. */

#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct libusb_context libusb_context;
typedef struct libusb_device libusb_device;
typedef struct libusb_device_handle libusb_device_handle;

typedef struct libusb_device_descriptor {
    uint8_t bLength;
    uint8_t bDescriptorType;
    uint16_t bcdUSB;
    uint8_t bDeviceClass;
    uint8_t bDeviceSubClass;
    uint8_t bDeviceProtocol;
    uint8_t bMaxPacketSize0;
    uint16_t idVendor;
    uint16_t idProduct;
    uint16_t bcdDevice;
    uint8_t iManufacturer;
    uint8_t iProduct;
    uint8_t iSerialNumber;
    uint8_t bNumConfigurations;
} libusb_device_descriptor;

enum libusb_error {
    LIBUSB_SUCCESS = 0,
    LIBUSB_ERROR_IO = -1,
    LIBUSB_ERROR_INVALID_PARAM = -2,
    LIBUSB_ERROR_ACCESS = -3,
    LIBUSB_ERROR_NO_DEVICE = -4,
    LIBUSB_ERROR_NOT_FOUND = -5,
    LIBUSB_ERROR_BUSY = -6,
    LIBUSB_ERROR_TIMEOUT = -7,
    LIBUSB_ERROR_OVERFLOW = -8,
    LIBUSB_ERROR_PIPE = -9,
    LIBUSB_ERROR_INTERRUPTED = -10,
    LIBUSB_ERROR_NO_MEM = -11,
    LIBUSB_ERROR_NOT_SUPPORTED = -12,
    LIBUSB_ERROR_OTHER = -99
};

#define LIBUSB_ENDPOINT_OUT        0x00u
#define LIBUSB_ENDPOINT_IN         0x80u
#define LIBUSB_REQUEST_TYPE_VENDOR (0x02u << 5)
#define LIBUSB_RECIPIENT_DEVICE    0x00u

int libusb_init(libusb_context** context);
void libusb_exit(libusb_context* context);
ssize_t libusb_get_device_list(libusb_context* context,
                               libusb_device*** list);
void libusb_free_device_list(libusb_device** list, int unref_devices);
int libusb_get_device_descriptor(libusb_device* device,
                                 libusb_device_descriptor* descriptor);
int libusb_open(libusb_device* device, libusb_device_handle** handle);
void libusb_close(libusb_device_handle* handle);
int libusb_get_string_descriptor_ascii(libusb_device_handle* handle,
                                       uint8_t descriptor_index,
                                       unsigned char* data,
                                       int length);
int libusb_claim_interface(libusb_device_handle* handle,
                           int interface_number);
int libusb_release_interface(libusb_device_handle* handle,
                             int interface_number);
int libusb_control_transfer(libusb_device_handle* handle,
                            uint8_t request_type,
                            uint8_t request,
                            uint16_t value,
                            uint16_t index,
                            unsigned char* data,
                            uint16_t length,
                            unsigned int timeout);
int libusb_bulk_transfer(libusb_device_handle* handle,
                         unsigned char endpoint,
                         unsigned char* data,
                         int length,
                         int* transferred,
                         unsigned int timeout);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* METOO_TEST_FAKE_LIBUSB_H_INCLUDED */
