#include "metoo/wire_transport.hpp"

#include <chrono>
#include <limits>
#include <thread>
#include <utility>

#include "metoo/protocol_codec.hpp"

namespace metoo {

WireUsbTransport::WireUsbTransport(std::unique_ptr<IUsbIo> io, WireUsbOptions options)
    : io_(std::move(io)), options_(options) {}

Error WireUsbTransport::Enumerate(std::vector<DeviceInfo>& devices) {
    devices.clear();
    if (!io_) return Error::NotImplemented;
    return io_->Enumerate(devices);
}

Error WireUsbTransport::Open(std::string_view serial) {
    if (!io_) return Error::NotImplemented;
    if (io_->IsOpen()) return Error::InvalidState;
    const Error status = io_->Open(serial);
    if (Succeeded(status)) recovery_required_ = false;
    return status;
}

void WireUsbTransport::Close() noexcept {
    if (io_) io_->Close();
    recovery_required_ = false;
}

bool WireUsbTransport::IsOpen() const noexcept {
    return io_ && io_->IsOpen();
}

bool WireUsbTransport::NeedsRecovery() const noexcept {
    return recovery_required_;
}

Error WireUsbTransport::HardFailure(Error error) {
    recovery_required_ = true;
    return error;
}

Error WireUsbTransport::Transact(Transaction& transaction) {
    if (!io_) return Error::NotImplemented;
    if (!io_->IsOpen()) return Error::NotOpen;
    if (recovery_required_) return Error::InvalidState;

    const bool has_tx = transaction.tx_size != 0;
    const bool has_rx = transaction.rx_size != 0;
    const std::size_t max_u32 = std::numeric_limits<std::uint32_t>::max();
    if (transaction.command.sequence == 0 || transaction.command.flags != 0 ||
        (has_tx && has_rx) ||
        (has_tx && transaction.tx_data == nullptr) ||
        (has_rx && transaction.rx_data == nullptr) ||
        transaction.tx_size > max_u32 || transaction.rx_size > max_u32) {
        return Error::InvalidArgument;
    }

    const std::size_t data_size = has_tx ? transaction.tx_size : transaction.rx_size;
    if (transaction.command.length != data_size) return Error::InvalidArgument;

    CommandBytes command_bytes{};
    Error status = EncodeCommand(transaction.command, command_bytes);
    if (Failed(status)) return status;
    status = io_->ControlOut(METOO_USB_REQUEST_SUBMIT_COMMAND,
                             command_bytes.data(), command_bytes.size(),
                             transaction.timeout_ms);
    if (Failed(status)) return HardFailure(status);

    Error data_status = Error::Ok;
    std::size_t data_actual = 0;
    if (has_tx) {
        status = io_->BulkOut(options_.bulk_out_endpoint,
                              transaction.tx_data, transaction.tx_size,
                              data_actual, transaction.timeout_ms);
        if (status != Error::Ok && status != Error::ShortTransfer) {
            return HardFailure(status);
        }
        if (data_actual > transaction.tx_size) return Error::ProtocolError;
        data_status = status;
        if (data_actual != transaction.tx_size && data_status == Error::Ok) {
            data_status = Error::ShortTransfer;
        }
    } else if (has_rx) {
        status = io_->BulkIn(options_.bulk_in_endpoint,
                             transaction.rx_data, transaction.rx_size,
                             data_actual, transaction.timeout_ms);
        if (status != Error::Ok && status != Error::ShortTransfer) {
            return HardFailure(status);
        }
        if (data_actual > transaction.rx_size) return Error::ProtocolError;
        data_status = status;
        if (data_actual != transaction.rx_size && data_status == Error::Ok) {
            data_status = Error::ShortTransfer;
        }
    }

    const auto response_start = std::chrono::steady_clock::now();
    const auto ElapsedMs = [&]() -> std::uint64_t {
        return static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - response_start).count());
    };

    Response response;
    for (;;) {
        const std::uint64_t elapsed = ElapsedMs();
        const std::uint32_t remaining_ms = elapsed >= transaction.timeout_ms
            ? 0u : transaction.timeout_ms - static_cast<std::uint32_t>(elapsed);
        ResponseBytes response_bytes{};
        std::size_t response_actual = 0;
        status = io_->ControlIn(METOO_USB_REQUEST_GET_RESPONSE,
                                response_bytes.data(), response_bytes.size(),
                                response_actual, remaining_ms);
        if (Failed(status)) return HardFailure(status);
        if (response_actual != response_bytes.size()) return Error::ProtocolError;

        status = DecodeResponse(response_bytes, response);
        if (Failed(status)) return status;
        transaction.response = response;
        if (response.sequence != transaction.command.sequence) return Error::ProtocolError;
        if (response.status != Error::Busy) break;

        const std::uint64_t busy_elapsed = ElapsedMs();
        if (busy_elapsed >= transaction.timeout_ms) return HardFailure(Error::Timeout);
        const std::uint64_t remaining = transaction.timeout_ms - busy_elapsed;
        std::this_thread::sleep_for(std::chrono::milliseconds(
            remaining < 1u ? remaining : 1u));
    }
    if ((has_tx || has_rx) && response.transferred != data_actual) {
        return Error::ProtocolError;
    }

    /* Device errors travel in Response; local short data may be returned here. */
    if (data_status == Error::ShortTransfer && response.status == Error::Ok) {
        return Error::ShortTransfer;
    }
    return Error::Ok;
}

} // namespace metoo
