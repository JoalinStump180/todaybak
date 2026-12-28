#include "fake_libusb.hpp"

#include <algorithm>
#include <cstring>
#include <memory>
#include <utility>

#include <libusb-1.0/libusb.h>

struct libusb_context {
    int unused = 0;
};

struct libusb_device {
    fake_libusb::Device* device = nullptr;
};

struct libusb_device_handle {
    libusb_device* device = nullptr;
    bool claimed = false;
};

namespace {

std::vector<std::unique_ptr<fake_libusb::Device>> devices;
std::vector<std::unique_ptr<libusb_device>> usb_devices;
std::vector<fake_libusb::Transfer> transfers;
int init_status = LIBUSB_SUCCESS;
int device_list_status = LIBUSB_SUCCESS;
int next_transfer_status = LIBUSB_SUCCESS;
int init_count = 0;
int exit_count = 0;
int open_count = 0;
int close_count = 0;
int claim_count = 0;
int release_count = 0;
int last_interface = -1;

[[nodiscard]] int ToLibUsb(metoo::Error error) noexcept {
    switch (error) {
        case metoo::Error::Ok:
        case metoo::Error::ShortTransfer: return LIBUSB_SUCCESS;
        case metoo::Error::Timeout: return LIBUSB_ERROR_TIMEOUT;
        case metoo::Error::NoDevice:
        case metoo::Error::NotOpen: return LIBUSB_ERROR_NO_DEVICE;
        case metoo::Error::Busy: return LIBUSB_ERROR_BUSY;
        case metoo::Error::InvalidArgument: return LIBUSB_ERROR_INVALID_PARAM;
        case metoo::Error::Unsupported:
        case metoo::Error::NotImplemented: return LIBUSB_ERROR_NOT_SUPPORTED;
        case metoo::Error::Cancelled: return LIBUSB_ERROR_INTERRUPTED;
        case metoo::Error::InvalidCommand:
        case metoo::Error::DeviceError:
        case metoo::Error::IoError:
        case metoo::Error::ProtocolError:
        case metoo::Error::InvalidState:
        default: return LIBUSB_ERROR_IO;
    }
}

[[nodiscard]] int ConsumeTransferStatus() noexcept {
    const int result = next_transfer_status;
    next_transfer_status = LIBUSB_SUCCESS;
    return result;
}

void RecordControl(libusb_device_handle* handle,
                   fake_libusb::TransferKind kind,
                   std::uint8_t request_type,
                   std::uint8_t request,
                   std::uint16_t value,
                   std::uint16_t index,
                   const unsigned char* data,
                   std::uint16_t length,
                   unsigned int timeout) {
    (void)handle;
    fake_libusb::Transfer transfer;
    transfer.kind = kind;
    transfer.request_type = request_type;
    transfer.request = request;
    transfer.value = value;
    transfer.index = index;
    transfer.timeout_ms = timeout;
    transfer.requested = length;
    if (kind == fake_libusb::TransferKind::ControlOut && length != 0) {
        transfer.output_data.assign(data, data + length);
    }
    transfers.push_back(std::move(transfer));
}

void RecordBulk(fake_libusb::TransferKind kind,
                unsigned char endpoint,
                int length,
                unsigned int timeout,
                const unsigned char* data) {
    fake_libusb::Transfer transfer;
    transfer.kind = kind;
    transfer.endpoint = endpoint;
    transfer.timeout_ms = timeout;
    transfer.requested = static_cast<std::size_t>(length);
    if (kind == fake_libusb::TransferKind::BulkOut && length != 0) {
        transfer.output_data.assign(data, data + length);
    }
    transfers.push_back(std::move(transfer));
}

} // namespace

namespace fake_libusb {

Device::Device(std::uint16_t vendor_id_in,
               std::uint16_t product_id_in,
               std::string serial_number,
               std::string product_name)
    : vendor_id(vendor_id_in),
      product_id(product_id_in),
      serial(std::move(serial_number)),
      product(std::move(product_name)) {
    std::vector<metoo::DeviceInfo> logical_devices(1);
    logical_devices[0].serial = serial;
    logical_devices[0].product = product;
    logical_devices[0].vendor_id = vendor_id;
    logical_devices[0].product_id = product_id;
    io = std::make_shared<metoo::EmulatedUsbIo>(std::move(logical_devices));
}

void Reset() {
    transfers.clear();
    usb_devices.clear();
    devices.clear();
    init_status = LIBUSB_SUCCESS;
    device_list_status = LIBUSB_SUCCESS;
    next_transfer_status = LIBUSB_SUCCESS;
    init_count = 0;
    exit_count = 0;
    open_count = 0;
    close_count = 0;
    claim_count = 0;
    release_count = 0;
    last_interface = -1;
}

Device& AddDevice(std::uint16_t vendor_id,
                  std::uint16_t product_id,
                  std::string serial,
                  std::string product) {
    auto device = std::make_unique<Device>(vendor_id, product_id,
                                           std::move(serial), std::move(product));
    Device& result = *device;
    devices.push_back(std::move(device));
    auto usb_device = std::make_unique<libusb_device>();
    usb_device->device = &result;
    usb_devices.push_back(std::move(usb_device));
    return result;
}

void SetInitStatus(int status) {
    init_status = status;
}

void SetDeviceListStatus(int status) {
    device_list_status = status;
}

void SetNextTransferStatus(int status) {
    next_transfer_status = status;
}

int InitCount() noexcept { return init_count; }
int ExitCount() noexcept { return exit_count; }
int OpenCount() noexcept { return open_count; }
int CloseCount() noexcept { return close_count; }
int ClaimCount() noexcept { return claim_count; }
int ReleaseCount() noexcept { return release_count; }
int LastInterface() noexcept { return last_interface; }
const std::vector<Transfer>& Transfers() noexcept { return transfers; }
void ClearTransfers() { transfers.clear(); }

} // namespace fake_libusb

int libusb_init(libusb_context** context) {
    if (context == nullptr) return LIBUSB_ERROR_INVALID_PARAM;
    *context = nullptr;
    if (init_status != LIBUSB_SUCCESS) return init_status;
    *context = new libusb_context;
    ++init_count;
    return LIBUSB_SUCCESS;
}

void libusb_exit(libusb_context* context) {
    if (context == nullptr) return;
    delete context;
    ++exit_count;
}

ssize_t libusb_get_device_list(libusb_context* context,
                               libusb_device*** list) {
    if (context == nullptr || list == nullptr) return LIBUSB_ERROR_INVALID_PARAM;
    *list = nullptr;
    if (device_list_status != LIBUSB_SUCCESS) return device_list_status;
    const std::size_t count = usb_devices.size();
    libusb_device** result = new libusb_device*[count + 1];
    for (std::size_t index = 0; index < count; ++index) {
        result[index] = usb_devices[index].get();
    }
    result[count] = nullptr;
    *list = result;
    return static_cast<ssize_t>(count);
}

void libusb_free_device_list(libusb_device** list, int unref_devices) {
    (void)unref_devices;
    delete[] list;
}

int libusb_get_device_descriptor(libusb_device* device,
                                 libusb_device_descriptor* descriptor) {
    if (device == nullptr || device->device == nullptr || descriptor == nullptr) {
        return LIBUSB_ERROR_INVALID_PARAM;
    }
    if (device->device->descriptor_status != LIBUSB_SUCCESS) {
        return device->device->descriptor_status;
    }
    std::memset(descriptor, 0, sizeof(*descriptor));
    descriptor->idVendor = device->device->vendor_id;
    descriptor->idProduct = device->device->product_id;
    descriptor->iSerialNumber = device->device->serial.empty() ? 0 : 1;
    descriptor->iProduct = device->device->product.empty() ? 0 : 2;
    return LIBUSB_SUCCESS;
}

int libusb_open(libusb_device* device, libusb_device_handle** handle) {
    if (device == nullptr || device->device == nullptr || handle == nullptr) {
        return LIBUSB_ERROR_INVALID_PARAM;
    }
    *handle = nullptr;
    if (device->device->open_status != LIBUSB_SUCCESS) {
        return device->device->open_status;
    }
    const metoo::Error status = device->device->io->Open(device->device->serial);
    if (metoo::Failed(status)) return ToLibUsb(status);
    *handle = new libusb_device_handle;
    (*handle)->device = device;
    ++open_count;
    return LIBUSB_SUCCESS;
}

void libusb_close(libusb_device_handle* handle) {
    if (handle == nullptr) return;
    handle->device->device->io->Close();
    delete handle;
    ++close_count;
}

int libusb_get_string_descriptor_ascii(libusb_device_handle* handle,
                                       std::uint8_t descriptor_index,
                                       unsigned char* data,
                                       int length) {
    if (handle == nullptr || data == nullptr || length <= 0) {
        return LIBUSB_ERROR_INVALID_PARAM;
    }
    const std::string* value = nullptr;
    if (descriptor_index == 1) value = &handle->device->device->serial;
    if (descriptor_index == 2) value = &handle->device->device->product;
    if (value == nullptr) return LIBUSB_ERROR_NOT_FOUND;
    const std::size_t count = std::min<std::size_t>(
        value->size(), static_cast<std::size_t>(length - 1));
    if (count != 0) std::memcpy(data, value->data(), count);
    data[count] = 0;
    return static_cast<int>(count);
}

int libusb_claim_interface(libusb_device_handle* handle,
                           int interface_number) {
    if (handle == nullptr) return LIBUSB_ERROR_INVALID_PARAM;
    ++claim_count;
    last_interface = interface_number;
    if (handle->device->device->claim_status != LIBUSB_SUCCESS) {
        return handle->device->device->claim_status;
    }
    handle->claimed = true;
    return LIBUSB_SUCCESS;
}

int libusb_release_interface(libusb_device_handle* handle,
                             int interface_number) {
    if (handle == nullptr) return LIBUSB_ERROR_INVALID_PARAM;
    ++release_count;
    last_interface = interface_number;
    handle->claimed = false;
    return handle->device->device->release_status;
}

int libusb_control_transfer(libusb_device_handle* handle,
                            std::uint8_t request_type,
                            std::uint8_t request,
                            std::uint16_t value,
                            std::uint16_t index,
                            unsigned char* data,
                            std::uint16_t length,
                            unsigned int timeout) {
    if (handle == nullptr || (length != 0 && data == nullptr)) {
        return LIBUSB_ERROR_INVALID_PARAM;
    }
    const bool input = (request_type & LIBUSB_ENDPOINT_IN) != 0;
    RecordControl(handle,
                  input ? fake_libusb::TransferKind::ControlIn
                        : fake_libusb::TransferKind::ControlOut,
                  request_type, request, value, index, data, length, timeout);
    const int injected = ConsumeTransferStatus();
    if (injected != LIBUSB_SUCCESS) return injected;

    if (input) {
        std::size_t actual = 0;
        const metoo::Error status = handle->device->device->io->ControlIn(
            request, reinterpret_cast<std::uint8_t*>(data), length, actual, timeout);
        if (metoo::Failed(status) && status != metoo::Error::ShortTransfer) {
            return ToLibUsb(status);
        }
        return static_cast<int>(actual);
    }
    const metoo::Error status = handle->device->device->io->ControlOut(
        request, reinterpret_cast<const std::uint8_t*>(data), length, timeout);
    return metoo::Succeeded(status) ? length : ToLibUsb(status);
}

int libusb_bulk_transfer(libusb_device_handle* handle,
                         unsigned char endpoint,
                         unsigned char* data,
                         int length,
                         int* transferred,
                         unsigned int timeout) {
    if (handle == nullptr || transferred == nullptr || length < 0 ||
        (length != 0 && data == nullptr)) {
        return LIBUSB_ERROR_INVALID_PARAM;
    }
    *transferred = 0;
    const bool input = (endpoint & LIBUSB_ENDPOINT_IN) != 0;
    RecordBulk(input ? fake_libusb::TransferKind::BulkIn
                     : fake_libusb::TransferKind::BulkOut,
               endpoint, length, timeout, data);
    const int injected = ConsumeTransferStatus();
    if (injected != LIBUSB_SUCCESS) return injected;
    if (!handle->claimed) return LIBUSB_ERROR_IO;

    std::size_t actual = 0;
    if (input) {
        const metoo::Error status = handle->device->device->io->BulkIn(
            endpoint, reinterpret_cast<std::uint8_t*>(data),
            static_cast<std::size_t>(length), actual, timeout);
        if (metoo::Failed(status) && status != metoo::Error::ShortTransfer) {
            return ToLibUsb(status);
        }
    } else {
        const metoo::Error status = handle->device->device->io->BulkOut(
            endpoint, reinterpret_cast<const std::uint8_t*>(data),
            static_cast<std::size_t>(length), actual, timeout);
        if (metoo::Failed(status) && status != metoo::Error::ShortTransfer) {
            return ToLibUsb(status);
        }
    }
    *transferred = static_cast<int>(actual);
    return LIBUSB_SUCCESS;
}
