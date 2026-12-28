#ifndef METOO_WIRE_TRANSPORT_HPP_INCLUDED
#define METOO_WIRE_TRANSPORT_HPP_INCLUDED

#include <cstdint>
#include <memory>

#include "metoo/transport.hpp"
#include "metoo/usb_io.hpp"

namespace metoo {

struct WireUsbOptions {
    std::uint8_t bulk_out_endpoint = METOO_USB_DEFAULT_BULK_OUT_EP;
    std::uint8_t bulk_in_endpoint = METOO_USB_DEFAULT_BULK_IN_EP;
};

/* Implements complete EP0/bulk transactions using the verified wire codec. */
class WireUsbTransport final : public IUsbTransport {
public:
    explicit WireUsbTransport(std::unique_ptr<IUsbIo> io,
                              WireUsbOptions options = {});
    ~WireUsbTransport() override = default;

    Error Enumerate(std::vector<DeviceInfo>& devices) override;
    Error Open(std::string_view serial) override;
    void Close() noexcept override;
    [[nodiscard]] bool IsOpen() const noexcept override;
    Error Transact(Transaction& transaction) override;

    [[nodiscard]] bool NeedsRecovery() const noexcept;

private:
    Error HardFailure(Error error);

    std::unique_ptr<IUsbIo> io_;
    WireUsbOptions options_;
    bool recovery_required_ = false;
};

} // namespace metoo

#endif // METOO_WIRE_TRANSPORT_HPP_INCLUDED
