#ifndef METOO_EMULATED_USB_IO_HPP_INCLUDED
#define METOO_EMULATED_USB_IO_HPP_INCLUDED

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include "metoo/mock_transport.hpp"
#include "metoo/usb_io.hpp"

namespace metoo {

enum class UsbIoEvent {
    ControlOut,
    ControlIn,
    BulkOut,
    BulkIn
};

/* Byte-level device emulator built on the stateful logical mock. */
class EmulatedUsbIo final : public IUsbIo {
public:
    EmulatedUsbIo() = default;
    explicit EmulatedUsbIo(std::vector<DeviceInfo> devices);
    ~EmulatedUsbIo() override = default;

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

    [[nodiscard]] MockUsbTransport& Device() noexcept;
    [[nodiscard]] const MockUsbTransport& Device() const noexcept;
    [[nodiscard]] const std::vector<UsbIoEvent>& IoHistory() const noexcept;
    void ClearIoHistory();

    void InjectNextIoError(Error error);
    void InjectShortTransfer(std::size_t actual_bytes);
    void InjectBusyResponses(std::size_t response_count);
    void TruncateNextResponse(std::size_t response_bytes);
    void CorruptNextResponseMagic();

private:
    void ResetPending();
    Error ExecutePending(std::uint8_t* rx_data, std::size_t rx_size);

    MockUsbTransport device_;
    std::vector<UsbIoEvent> io_history_;
    std::optional<Error> injected_io_error_;
    std::optional<std::size_t> injected_short_transfer_;
    std::size_t busy_responses_remaining_ = 0;
    std::optional<std::size_t> truncated_response_size_;
    bool corrupt_response_magic_ = false;

    bool pending_ = false;
    bool data_phase_seen_ = false;
    bool executed_ = false;
    Command pending_command_;
    std::vector<std::uint8_t> pending_tx_;
    Response pending_response_;
};

} // namespace metoo

#endif // METOO_EMULATED_USB_IO_HPP_INCLUDED
