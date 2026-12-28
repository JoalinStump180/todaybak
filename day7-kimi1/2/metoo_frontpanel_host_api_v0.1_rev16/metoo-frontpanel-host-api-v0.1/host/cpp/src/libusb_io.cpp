#include "metoo/libusb_io.hpp"

#include <algorithm>
#include <cstddef>
#include <limits>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <libusb-1.0/libusb.h>

namespace metoo {
namespace {

[[nodiscard]] Error FromLibUsb(int status) noexcept {
    switch (status) {
        case LIBUSB_SUCCESS: return Error::Ok;
        case LIBUSB_ERROR_TIMEOUT: return Error::Timeout;
        case LIBUSB_ERROR_NO_DEVICE:
        case LIBUSB_ERROR_NOT_FOUND: return Error::NoDevice;
        case LIBUSB_ERROR_BUSY: return Error::Busy;
        case LIBUSB_ERROR_INVALID_PARAM: return Error::InvalidArgument;
        case LIBUSB_ERROR_NOT_SUPPORTED: return Error::Unsupported;
        case LIBUSB_ERROR_INTERRUPTED: return Error::Cancelled;
        case LIBUSB_ERROR_IO:
        case LIBUSB_ERROR_ACCESS:
        case LIBUSB_ERROR_PIPE:
        case LIBUSB_ERROR_OVERFLOW:
        case LIBUSB_ERROR_NO_MEM:
        case LIBUSB_ERROR_OTHER:
        default: return Error::IoError;
    }
}

[[nodiscard]] bool ValidTimeout(std::uint32_t timeout_ms) noexcept {
    return timeout_ms <= std::numeric_limits<unsigned int>::max();
}

struct DeviceList {
    libusb_device** value = nullptr;
    ~DeviceList() {
        if (value != nullptr) libusb_free_device_list(value, 1);
    }
};

struct OpenHandle {
    libusb_device_handle* value = nullptr;
    explicit OpenHandle(libusb_device_handle* handle = nullptr) : value(handle) {}
    ~OpenHandle() {
        if (value != nullptr) libusb_close(value);
    }
    OpenHandle(const OpenHandle&) = delete;
    OpenHandle& operator=(const OpenHandle&) = delete;
    [[nodiscard]] libusb_device_handle* Release() noexcept {
        libusb_device_handle* result = value;
        value = nullptr;
        return result;
    }
};

[[nodiscard]] std::string ReadString(libusb_device_handle* handle,
                                     std::uint8_t descriptor_index) {
    if (descriptor_index == 0) return {};
    unsigned char buffer[256]{};
    const int result = libusb_get_string_descriptor_ascii(
        handle, descriptor_index, buffer, static_cast<int>(sizeof(buffer)));
    if (result <= 0) return {};
    const auto length = std::min<std::size_t>(static_cast<std::size_t>(result),
                                               sizeof(buffer));
    return std::string(reinterpret_cast<const char*>(buffer), length);
}

} // namespace

class LibUsbIo::Impl {
public:
    Impl(std::uint16_t vendor_id_in,
         std::uint16_t product_id_in,
         int interface_number_in)
        : vendor_id(vendor_id_in),
          product_id(product_id_in),
          interface_number(interface_number_in) {}

    ~Impl() {
        Close();
    }

    [[nodiscard]] Error EnsureContext() {
        if (interface_number < 0 || interface_number > 255) {
            return Error::InvalidArgument;
        }
        if (context != nullptr) return Error::Ok;
        return FromLibUsb(libusb_init(&context));
    }

    Error Enumerate(std::vector<DeviceInfo>& devices) {
        devices.clear();
        const Error context_status = EnsureContext();
        if (Failed(context_status)) return context_status;

        DeviceList list;
        const ssize_t count = libusb_get_device_list(context, &list.value);
        if (count < 0) return FromLibUsb(static_cast<int>(count));

        std::vector<DeviceInfo> result;
        for (ssize_t index = 0; index < count; ++index) {
            libusb_device_descriptor descriptor{};
            const int descriptor_status = libusb_get_device_descriptor(
                list.value[index], &descriptor);
            if (descriptor_status != LIBUSB_SUCCESS) {
                return FromLibUsb(descriptor_status);
            }
            if (descriptor.idVendor != vendor_id ||
                descriptor.idProduct != product_id) {
                continue;
            }

            DeviceInfo info;
            info.vendor_id = descriptor.idVendor;
            info.product_id = descriptor.idProduct;
            result.push_back(std::move(info));

            /* Permission failures do not hide a VID/PID match from discovery. */
            libusb_device_handle* raw_handle = nullptr;
            if (libusb_open(list.value[index], &raw_handle) == LIBUSB_SUCCESS) {
                OpenHandle handle(raw_handle);
                result.back().serial = ReadString(handle.value,
                                                  descriptor.iSerialNumber);
                result.back().product = ReadString(handle.value,
                                                   descriptor.iProduct);
            }
        }
        devices = std::move(result);
        return Error::Ok;
    }

    Error Open(std::string_view serial) {
        if (handle != nullptr) return Error::InvalidState;
        const Error context_status = EnsureContext();
        if (Failed(context_status)) return context_status;

        DeviceList list;
        const ssize_t count = libusb_get_device_list(context, &list.value);
        if (count < 0) return FromLibUsb(static_cast<int>(count));

        libusb_device* selected = nullptr;
        for (ssize_t index = 0; index < count && selected == nullptr; ++index) {
            libusb_device_descriptor descriptor{};
            if (libusb_get_device_descriptor(list.value[index], &descriptor) !=
                    LIBUSB_SUCCESS ||
                descriptor.idVendor != vendor_id ||
                descriptor.idProduct != product_id) {
                continue;
            }
            if (serial.empty()) {
                selected = list.value[index];
                break;
            }

            libusb_device_handle* raw_handle = nullptr;
            if (libusb_open(list.value[index], &raw_handle) != LIBUSB_SUCCESS) {
                continue;
            }
            OpenHandle candidate(raw_handle);
            unsigned char buffer[256]{};
            const int serial_size = libusb_get_string_descriptor_ascii(
                candidate.value, descriptor.iSerialNumber, buffer,
                static_cast<int>(sizeof(buffer)));
            if (serial_size >= 0) {
                const auto length = std::min<std::size_t>(
                    static_cast<std::size_t>(serial_size), sizeof(buffer));
                const std::string_view candidate_serial(
                    reinterpret_cast<const char*>(buffer), length);
                if (candidate_serial == serial) selected = list.value[index];
            }
        }
        if (selected == nullptr) return Error::NoDevice;

        libusb_device_handle* raw_handle = nullptr;
        const int open_status = libusb_open(selected, &raw_handle);
        if (open_status != LIBUSB_SUCCESS) return FromLibUsb(open_status);
        OpenHandle candidate(raw_handle);
        const int claim_status = libusb_claim_interface(candidate.value,
                                                        interface_number);
        if (claim_status != LIBUSB_SUCCESS) return FromLibUsb(claim_status);

        handle = candidate.Release();
        return Error::Ok;
    }

    void Close() noexcept {
        if (handle != nullptr) {
            libusb_release_interface(handle, interface_number);
            libusb_close(handle);
            handle = nullptr;
        }
        if (context != nullptr) {
            libusb_exit(context);
            context = nullptr;
        }
    }

    [[nodiscard]] bool IsOpen() const noexcept {
        return handle != nullptr;
    }

    Error ControlOut(std::uint8_t request,
                     const std::uint8_t* data,
                     std::size_t size,
                     std::uint32_t timeout_ms) {
        if (!IsOpen()) return Error::NotOpen;
        if ((size != 0 && data == nullptr) ||
            size > std::numeric_limits<std::uint16_t>::max() ||
            !ValidTimeout(timeout_ms)) {
            return Error::InvalidArgument;
        }
        const int result = libusb_control_transfer(
            handle,
            LIBUSB_ENDPOINT_OUT | LIBUSB_REQUEST_TYPE_VENDOR | LIBUSB_RECIPIENT_DEVICE,
            request, 0, 0,
            const_cast<unsigned char*>(reinterpret_cast<const unsigned char*>(data)),
            static_cast<std::uint16_t>(size),
            static_cast<unsigned int>(timeout_ms));
        if (result < 0) return FromLibUsb(result);
        return static_cast<std::size_t>(result) == size
                   ? Error::Ok : Error::ShortTransfer;
    }

    Error ControlIn(std::uint8_t request,
                    std::uint8_t* data,
                    std::size_t capacity,
                    std::size_t& actual,
                    std::uint32_t timeout_ms) {
        actual = 0;
        if (!IsOpen()) return Error::NotOpen;
        if ((capacity != 0 && data == nullptr) ||
            capacity > std::numeric_limits<std::uint16_t>::max() ||
            !ValidTimeout(timeout_ms)) {
            return Error::InvalidArgument;
        }
        const int result = libusb_control_transfer(
            handle,
            LIBUSB_ENDPOINT_IN | LIBUSB_REQUEST_TYPE_VENDOR | LIBUSB_RECIPIENT_DEVICE,
            request, 0, 0,
            reinterpret_cast<unsigned char*>(data),
            static_cast<std::uint16_t>(capacity),
            static_cast<unsigned int>(timeout_ms));
        if (result < 0) return FromLibUsb(result);
        actual = static_cast<std::size_t>(result);
        /* The wire layer validates the fixed response size after a short IN. */
        return Error::Ok;
    }

    Error BulkOut(std::uint8_t endpoint,
                  const std::uint8_t* data,
                  std::size_t size,
                  std::size_t& actual,
                  std::uint32_t timeout_ms) {
        actual = 0;
        if (!IsOpen()) return Error::NotOpen;
        if ((size != 0 && data == nullptr) ||
            size > static_cast<std::size_t>(std::numeric_limits<int>::max()) ||
            !ValidTimeout(timeout_ms)) {
            return Error::InvalidArgument;
        }
        int transferred = 0;
        const int result = libusb_bulk_transfer(
            handle, endpoint,
            const_cast<unsigned char*>(reinterpret_cast<const unsigned char*>(data)),
            static_cast<int>(size), &transferred,
            static_cast<unsigned int>(timeout_ms));
        if (result != LIBUSB_SUCCESS) return FromLibUsb(result);
        if (transferred < 0 || static_cast<std::size_t>(transferred) > size) {
            return Error::ProtocolError;
        }
        actual = static_cast<std::size_t>(transferred);
        return actual == size ? Error::Ok : Error::ShortTransfer;
    }

    Error BulkIn(std::uint8_t endpoint,
                 std::uint8_t* data,
                 std::size_t capacity,
                 std::size_t& actual,
                 std::uint32_t timeout_ms) {
        actual = 0;
        if (!IsOpen()) return Error::NotOpen;
        if ((capacity != 0 && data == nullptr) ||
            capacity > static_cast<std::size_t>(std::numeric_limits<int>::max()) ||
            !ValidTimeout(timeout_ms)) {
            return Error::InvalidArgument;
        }
        int transferred = 0;
        const int result = libusb_bulk_transfer(
            handle, endpoint, reinterpret_cast<unsigned char*>(data),
            static_cast<int>(capacity), &transferred,
            static_cast<unsigned int>(timeout_ms));
        if (result != LIBUSB_SUCCESS) return FromLibUsb(result);
        if (transferred < 0 || static_cast<std::size_t>(transferred) > capacity) {
            return Error::ProtocolError;
        }
        actual = static_cast<std::size_t>(transferred);
        return actual == capacity ? Error::Ok : Error::ShortTransfer;
    }

private:
    std::uint16_t vendor_id;
    std::uint16_t product_id;
    int interface_number;
    libusb_context* context = nullptr;
    libusb_device_handle* handle = nullptr;
};

LibUsbIo::LibUsbIo(std::uint16_t vendor_id,
                   std::uint16_t product_id,
                   int interface_number)
    : impl_(std::make_unique<Impl>(vendor_id, product_id, interface_number)) {}

LibUsbIo::~LibUsbIo() = default;

Error LibUsbIo::Enumerate(std::vector<DeviceInfo>& devices) {
    return impl_->Enumerate(devices);
}

Error LibUsbIo::Open(std::string_view serial) {
    return impl_->Open(serial);
}

void LibUsbIo::Close() noexcept {
    impl_->Close();
}

bool LibUsbIo::IsOpen() const noexcept {
    return impl_->IsOpen();
}

Error LibUsbIo::ControlOut(std::uint8_t request,
                           const std::uint8_t* data,
                           std::size_t size,
                           std::uint32_t timeout_ms) {
    return impl_->ControlOut(request, data, size, timeout_ms);
}

Error LibUsbIo::ControlIn(std::uint8_t request,
                          std::uint8_t* data,
                          std::size_t capacity,
                          std::size_t& actual,
                          std::uint32_t timeout_ms) {
    return impl_->ControlIn(request, data, capacity, actual, timeout_ms);
}

Error LibUsbIo::BulkOut(std::uint8_t endpoint,
                        const std::uint8_t* data,
                        std::size_t size,
                        std::size_t& actual,
                        std::uint32_t timeout_ms) {
    return impl_->BulkOut(endpoint, data, size, actual, timeout_ms);
}

Error LibUsbIo::BulkIn(std::uint8_t endpoint,
                       std::uint8_t* data,
                       std::size_t capacity,
                       std::size_t& actual,
                       std::uint32_t timeout_ms) {
    return impl_->BulkIn(endpoint, data, capacity, actual, timeout_ms);
}

} // namespace metoo
