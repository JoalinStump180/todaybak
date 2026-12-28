#ifndef METOO_LIBUSB_IO_HPP_INCLUDED
#define METOO_LIBUSB_IO_HPP_INCLUDED

#include <cstdint>
#include <memory>

#include "metoo/usb_io.hpp"

namespace metoo {

/*
 * Synchronous libusb-1.0 implementation of IUsbIo.
 *
 * The caller supplies the metoo firmware VID/PID; no Opal Kelly identifiers
 * are assumed. The interface belongs to the device's active configuration.
 * One instance owns one libusb context and at most one claimed interface.
 * This class is not internally thread-safe.
 */
class LibUsbIo final : public IUsbIo {
public:
    LibUsbIo(std::uint16_t vendor_id,
             std::uint16_t product_id,
             int interface_number = 0);
    ~LibUsbIo() override;

    LibUsbIo(const LibUsbIo&) = delete;
    LibUsbIo& operator=(const LibUsbIo&) = delete;
    LibUsbIo(LibUsbIo&&) = delete;
    LibUsbIo& operator=(LibUsbIo&&) = delete;

    Error Enumerate(std::vector<DeviceInfo>& devices) override;
    Error Open(std::string_view serial) override;
    void Close() noexcept override;
    [[nodiscard]] bool IsOpen() const noexcept override;

    Error ControlOut(std::uint8_t request,
                     const std::uint8_t* data,
                     std::size_t size,
                     std::uint32_t timeout_ms) override;
    Error ControlIn(std::uint8_t request,
                    std::uint8_t* data,
                    std::size_t capacity,
                    std::size_t& actual,
                    std::uint32_t timeout_ms) override;
    Error BulkOut(std::uint8_t endpoint,
                  const std::uint8_t* data,
                  std::size_t size,
                  std::size_t& actual,
                  std::uint32_t timeout_ms) override;
    Error BulkIn(std::uint8_t endpoint,
                 std::uint8_t* data,
                 std::size_t capacity,
                 std::size_t& actual,
                 std::uint32_t timeout_ms) override;

private:
    class Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace metoo

#endif // METOO_LIBUSB_IO_HPP_INCLUDED
