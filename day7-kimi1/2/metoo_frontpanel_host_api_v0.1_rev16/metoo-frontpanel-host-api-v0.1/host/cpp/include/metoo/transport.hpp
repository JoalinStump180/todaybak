#ifndef METOO_TRANSPORT_HPP_INCLUDED
#define METOO_TRANSPORT_HPP_INCLUDED

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "metoo/error.hpp"

namespace metoo {

struct DeviceInfo {
    std::string serial;
    std::string product;
    std::uint16_t vendor_id = 0;
    std::uint16_t product_id = 0;
};

/* Native host representation; the USB backend serializes this to 24 bytes. */
struct Command {
    std::uint8_t op = 0;
    std::uint8_t endpoint = 0;
    std::uint8_t flags = 0;
    std::uint32_t sequence = 0;
    std::uint32_t address = 0;
    std::uint32_t length = 0; /* Bytes for pipes/configuration. */
    std::uint32_t data = 0;   /* BT block size is in 32-bit words. */
};

/* Native host representation; the USB backend parses this from 16 bytes. */
struct Response {
    Error status = Error::ProtocolError;
    std::uint32_t sequence = 0;
    std::uint32_t value = 0;
    std::uint32_t transferred = 0; /* Bytes actually transferred. */
};

/*
 * One synchronous, complete device transaction.
 *
 * tx_data/rx_data refer to bulk payloads, not the EP0 command packet. At most
 * one direction is used by a transaction. Buffers remain owned by the caller
 * and must stay alive until Transact() returns.
 */
struct Transaction {
    Command command;
    const std::uint8_t* tx_data = nullptr;
    std::size_t tx_size = 0;
    std::uint8_t* rx_data = nullptr;
    std::size_t rx_size = 0;
    std::uint32_t timeout_ms = METOO_USB_DEFAULT_TIMEOUT_MS;
    Response response;
};

class IUsbTransport {
public:
    virtual ~IUsbTransport() = default;

    /* An empty serial requests the first matching metoo device. */
    virtual Error Enumerate(std::vector<DeviceInfo>& devices) = 0;
    virtual Error Open(std::string_view serial) = 0;
    virtual void Close() noexcept = 0;
    [[nodiscard]] virtual bool IsOpen() const noexcept = 0;

    /*
     * Executes command submission, optional bulk data, and response retrieval.
     * Implementations must reject a new transaction while one is outstanding.
     */
    virtual Error Transact(Transaction& transaction) = 0;
};

} // namespace metoo

#endif // METOO_TRANSPORT_HPP_INCLUDED
