#ifndef METOO_FRONT_PANEL_HPP_INCLUDED
#define METOO_FRONT_PANEL_HPP_INCLUDED

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "metoo/error.hpp"
#include "metoo/transport.hpp"

namespace metoo {

/*
 * Original FrontPanel-like host API for the metoo project.
 *
 * This class is not ABI- or wire-compatible with okCFrontPanel. Calls are
 * synchronous. One FrontPanel instance owns one open device, and callers must
 * serialize access; the class does not provide internal thread safety.
 */
class FrontPanel final {
public:
    /* No transport is attached; device operations return NotImplemented. */
    FrontPanel();

    /* Dependency-injection constructor used by tests and custom backends. */
    explicit FrontPanel(std::unique_ptr<IUsbTransport> transport);

    ~FrontPanel();

    FrontPanel(const FrontPanel&) = delete;
    FrontPanel& operator=(const FrontPanel&) = delete;
    FrontPanel(FrontPanel&&) noexcept;
    FrontPanel& operator=(FrontPanel&&) noexcept;

    Error GetDeviceCount(std::size_t& count);
    Error GetDeviceList(std::vector<DeviceInfo>& devices);

    /* An empty serial selects the first enumerated metoo device. */
    Error OpenBySerial(std::string_view serial = {});
    void Close() noexcept;
    [[nodiscard]] bool IsOpen() const noexcept;

    Error ConfigureFpga(const std::string& bitfile_path);
    Error ConfigureFpgaFromMemory(const std::uint8_t* data, std::size_t size);
    Error IsFrontPanelEnabled(bool& enabled);
    Error ResetFpga();

    /*
     * Local-cache operations do not perform USB I/O.
     * new_value = (old_value & ~mask) | (value & mask)
     */
    Error SetWireInValue(std::uint8_t endpoint,
                         std::uint32_t value,
                         std::uint32_t mask = 0xFFFFFFFFu);
    Error UpdateWireIns();
    Error UpdateWireOuts();
    Error GetWireOutValue(std::uint8_t endpoint, std::uint32_t& value) const;

    /* bit_index must be 0-31. */
    Error ActivateTriggerIn(std::uint8_t endpoint, std::uint32_t bit_index);
    Error UpdateTriggerOuts();
    Error IsTriggered(std::uint8_t endpoint,
                      std::uint32_t mask,
                      bool& triggered) const;

    /* Application-owned Register Bridge access; no endpoint is involved. */
    Error WriteRegister(std::uint32_t address, std::uint32_t value);
    Error ReadRegister(std::uint32_t address, std::uint32_t& value);

    /*
     * v0.1 pipes require length % 4 == 0 because Stage 7.1 okCore
     * consumes/produces 32-bit words. Zero-length transfers are permitted;
     * data may be nullptr only when length is zero.
     */
    Error WriteToPipeIn(std::uint8_t endpoint,
                        const std::uint8_t* data,
                        std::size_t length,
                        std::size_t* transferred = nullptr);
    Error ReadFromPipeOut(std::uint8_t endpoint,
                          std::uint8_t* data,
                          std::size_t length,
                          std::size_t* transferred = nullptr);

    /*
     * Block-throttled variants take block_size_bytes from the caller. The
     * command carries block_size_bytes / 4 in 32-bit words for okCore. A
     * nonzero transfer requires a nonzero, four-byte-aligned block size.
     */
    Error WriteToBTPipeIn(std::uint8_t endpoint,
                          const std::uint8_t* data,
                          std::size_t length,
                          std::size_t block_size_bytes,
                          std::size_t* transferred = nullptr);
    Error ReadFromBTPipeOut(std::uint8_t endpoint,
                            std::uint8_t* data,
                            std::size_t length,
                            std::size_t block_size_bytes,
                            std::size_t* transferred = nullptr);

private:
    class Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace metoo

#endif // METOO_FRONT_PANEL_HPP_INCLUDED
