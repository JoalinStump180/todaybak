#ifndef METOO_TEST_FAKE_LIBUSB_HPP_INCLUDED
#define METOO_TEST_FAKE_LIBUSB_HPP_INCLUDED

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "metoo/emulated_usb_io.hpp"
#include <libusb-1.0/libusb.h>

namespace fake_libusb {

struct Device {
    Device(std::uint16_t vendor_id,
           std::uint16_t product_id,
           std::string serial_number,
           std::string product_name);

    std::uint16_t vendor_id;
    std::uint16_t product_id;
    std::string serial;
    std::string product;
    int descriptor_status = 0;
    int open_status = 0;
    int claim_status = 0;
    int release_status = 0;
    std::shared_ptr<metoo::EmulatedUsbIo> io;
};

enum class TransferKind {
    ControlOut,
    ControlIn,
    BulkOut,
    BulkIn
};

struct Transfer {
    TransferKind kind = TransferKind::ControlOut;
    std::uint8_t request_type = 0;
    std::uint8_t request = 0;
    std::uint8_t endpoint = 0;
    std::uint16_t value = 0;
    std::uint16_t index = 0;
    std::uint32_t timeout_ms = 0;
    std::size_t requested = 0;
    std::vector<std::uint8_t> output_data;
};

void Reset();
Device& AddDevice(std::uint16_t vendor_id,
                  std::uint16_t product_id,
                  std::string serial,
                  std::string product);
void SetInitStatus(int status);
void SetDeviceListStatus(int status);
void SetNextTransferStatus(int status);

[[nodiscard]] int InitCount() noexcept;
[[nodiscard]] int ExitCount() noexcept;
[[nodiscard]] int OpenCount() noexcept;
[[nodiscard]] int CloseCount() noexcept;
[[nodiscard]] int ClaimCount() noexcept;
[[nodiscard]] int ReleaseCount() noexcept;
[[nodiscard]] int LastInterface() noexcept;
[[nodiscard]] const std::vector<Transfer>& Transfers() noexcept;
void ClearTransfers();

} // namespace fake_libusb

#endif // METOO_TEST_FAKE_LIBUSB_HPP_INCLUDED
