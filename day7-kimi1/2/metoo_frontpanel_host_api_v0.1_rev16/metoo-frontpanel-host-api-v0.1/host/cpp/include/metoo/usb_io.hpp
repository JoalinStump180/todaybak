#ifndef METOO_USB_IO_HPP_INCLUDED
#define METOO_USB_IO_HPP_INCLUDED

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

#include "metoo/transport.hpp"

namespace metoo {

/* Thin synchronous USB operations. A libusb adapter only needs this interface. */
class IUsbIo {
public:
    virtual ~IUsbIo() = default;

    virtual Error Enumerate(std::vector<DeviceInfo>& devices) = 0;
    virtual Error Open(std::string_view serial) = 0;
    virtual void Close() noexcept = 0;
    [[nodiscard]] virtual bool IsOpen() const noexcept = 0;

    /* Control OUT must send the complete payload or return an error. */
    virtual Error ControlOut(std::uint8_t request,
                             const std::uint8_t* data,
                             std::size_t size,
                             std::uint32_t timeout_ms) = 0;
    virtual Error ControlIn(std::uint8_t request,
                            std::uint8_t* data,
                            std::size_t capacity,
                            std::size_t& actual,
                            std::uint32_t timeout_ms) = 0;
    virtual Error BulkOut(std::uint8_t endpoint,
                          const std::uint8_t* data,
                          std::size_t size,
                          std::size_t& actual,
                          std::uint32_t timeout_ms) = 0;
    virtual Error BulkIn(std::uint8_t endpoint,
                         std::uint8_t* data,
                         std::size_t capacity,
                         std::size_t& actual,
                         std::uint32_t timeout_ms) = 0;
};

} // namespace metoo

#endif // METOO_USB_IO_HPP_INCLUDED
