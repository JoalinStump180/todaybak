#include "metoo/emulated_usb_io.hpp"

#include <algorithm>
#include <cstring>
#include <utility>

#include "metoo/protocol_codec.hpp"

namespace metoo {
namespace {

[[nodiscard]] bool IsBulkOutOperation(std::uint8_t op) {
    return op == METOO_OP_WRITE_TO_PIPE_IN ||
           op == METOO_OP_WRITE_TO_BT_PIPE_IN ||
           op == METOO_OP_CONFIGURE_BEGIN;
}

[[nodiscard]] bool IsBulkInOperation(std::uint8_t op) {
    return op == METOO_OP_READ_FROM_PIPE_OUT ||
           op == METOO_OP_READ_FROM_BT_PIPE_OUT;
}

} // namespace

EmulatedUsbIo::EmulatedUsbIo(std::vector<DeviceInfo> devices)
    : device_(std::move(devices)) {}

Error EmulatedUsbIo::Enumerate(std::vector<DeviceInfo>& devices) {
    return device_.Enumerate(devices);
}

Error EmulatedUsbIo::Open(std::string_view serial) {
    const Error status = device_.Open(serial);
    if (Succeeded(status)) ResetPending();
    return status;
}

void EmulatedUsbIo::Close() noexcept {
    ResetPending();
    device_.Close();
}

bool EmulatedUsbIo::IsOpen() const noexcept {
    return device_.IsOpen();
}

Error EmulatedUsbIo::ControlOut(std::uint8_t request,
                                const std::uint8_t* data,
                                std::size_t size,
                                std::uint32_t) {
    if (!IsOpen()) return Error::NotOpen;
    io_history_.push_back(UsbIoEvent::ControlOut);
    if (injected_io_error_) {
        const Error error = *injected_io_error_;
        injected_io_error_.reset();
        return error;
    }
    if (request != METOO_USB_REQUEST_SUBMIT_COMMAND) return Error::InvalidCommand;
    if (pending_) return Error::Busy;
    if (data == nullptr || size != METOO_COMMAND_BYTES) return Error::InvalidArgument;

    CommandBytes bytes{};
    std::copy_n(data, bytes.size(), bytes.begin());
    Command command;
    const Error status = DecodeCommand(bytes, command);
    if (Failed(status)) return status;

    ResetPending();
    pending_ = true;
    pending_command_ = command;
    return Error::Ok;
}

Error EmulatedUsbIo::ControlIn(std::uint8_t request,
                               std::uint8_t* data,
                               std::size_t capacity,
                               std::size_t& actual,
                               std::uint32_t) {
    actual = 0;
    if (!IsOpen()) return Error::NotOpen;
    io_history_.push_back(UsbIoEvent::ControlIn);
    if (injected_io_error_) {
        const Error error = *injected_io_error_;
        injected_io_error_.reset();
        return error;
    }
    if (request != METOO_USB_REQUEST_GET_RESPONSE) return Error::InvalidCommand;
    if (!pending_) return Error::InvalidState;
    if (data == nullptr || capacity < METOO_RESPONSE_BYTES) return Error::InvalidArgument;
    if (IsBulkOutOperation(pending_command_.op) &&
        pending_command_.length != 0 && !data_phase_seen_) {
        return Error::InvalidState;
    }
    if (IsBulkInOperation(pending_command_.op) &&
        pending_command_.length != 0 && !executed_) {
        return Error::InvalidState;
    }

    if (busy_responses_remaining_ != 0) {
        --busy_responses_remaining_;
        Response busy{};
        busy.status = Error::Busy;
        busy.sequence = pending_command_.sequence;
        ResponseBytes bytes{};
        const Error status = EncodeResponse(busy, bytes);
        if (Failed(status)) return status;
        if (capacity < bytes.size()) return Error::InvalidArgument;
        std::copy_n(bytes.data(), bytes.size(), data);
        actual = bytes.size();
        return Error::Ok;
    }

    if (!executed_) {
        const Error status = ExecutePending(nullptr, 0);
        if (Failed(status)) return status;
    }

    ResponseBytes bytes{};
    Error status = EncodeResponse(pending_response_, bytes);
    if (Failed(status)) return status;
    if (corrupt_response_magic_) {
        bytes[0] ^= 0xFFu;
        corrupt_response_magic_ = false;
    }

    std::size_t response_size = bytes.size();
    if (truncated_response_size_) {
        response_size = std::min(response_size, *truncated_response_size_);
        truncated_response_size_.reset();
    }
    actual = std::min(capacity, response_size);
    if (actual != 0) std::memcpy(data, bytes.data(), actual);
    ResetPending();
    return Error::Ok;
}

Error EmulatedUsbIo::BulkOut(std::uint8_t endpoint,
                             const std::uint8_t* data,
                             std::size_t size,
                             std::size_t& actual,
                             std::uint32_t) {
    actual = 0;
    if (!IsOpen()) return Error::NotOpen;
    io_history_.push_back(UsbIoEvent::BulkOut);
    if (injected_io_error_) {
        const Error error = *injected_io_error_;
        injected_io_error_.reset();
        return error;
    }
    if (!pending_ || !IsBulkOutOperation(pending_command_.op)) return Error::InvalidState;
    if (data_phase_seen_) return Error::Busy;
    if (endpoint != METOO_USB_DEFAULT_BULK_OUT_EP ||
        (size != 0 && data == nullptr) || pending_command_.length != size) {
        return Error::InvalidArgument;
    }

    if (size != 0) pending_tx_.assign(data, data + size);
    data_phase_seen_ = true;
    actual = size;
    if (injected_short_transfer_) {
        actual = std::min(actual, *injected_short_transfer_);
        injected_short_transfer_.reset();
        device_.InjectShortTransfer(actual);
    }
    return actual == size ? Error::Ok : Error::ShortTransfer;
}

Error EmulatedUsbIo::BulkIn(std::uint8_t endpoint,
                            std::uint8_t* data,
                            std::size_t capacity,
                            std::size_t& actual,
                            std::uint32_t) {
    actual = 0;
    if (!IsOpen()) return Error::NotOpen;
    io_history_.push_back(UsbIoEvent::BulkIn);
    if (injected_io_error_) {
        const Error error = *injected_io_error_;
        injected_io_error_.reset();
        return error;
    }
    if (!pending_ || !IsBulkInOperation(pending_command_.op)) return Error::InvalidState;
    if (executed_) return Error::Busy;
    if (endpoint != METOO_USB_DEFAULT_BULK_IN_EP ||
        (capacity != 0 && data == nullptr) || pending_command_.length != capacity) {
        return Error::InvalidArgument;
    }

    data_phase_seen_ = true;
    if (injected_short_transfer_) {
        device_.InjectShortTransfer(*injected_short_transfer_);
        injected_short_transfer_.reset();
    }
    const Error status = ExecutePending(data, capacity);
    if (Failed(status)) return status;
    actual = pending_response_.transferred;
    return actual == capacity ? Error::Ok : Error::ShortTransfer;
}

MockUsbTransport& EmulatedUsbIo::Device() noexcept {
    return device_;
}

const MockUsbTransport& EmulatedUsbIo::Device() const noexcept {
    return device_;
}

const std::vector<UsbIoEvent>& EmulatedUsbIo::IoHistory() const noexcept {
    return io_history_;
}

void EmulatedUsbIo::ClearIoHistory() {
    io_history_.clear();
}

void EmulatedUsbIo::InjectNextIoError(Error error) {
    if (error == Error::Ok) injected_io_error_.reset();
    else injected_io_error_ = error;
}

void EmulatedUsbIo::InjectShortTransfer(std::size_t actual_bytes) {
    injected_short_transfer_ = actual_bytes;
}

void EmulatedUsbIo::InjectBusyResponses(std::size_t response_count) {
    busy_responses_remaining_ = response_count;
}

void EmulatedUsbIo::TruncateNextResponse(std::size_t response_bytes) {
    truncated_response_size_ = response_bytes;
}

void EmulatedUsbIo::CorruptNextResponseMagic() {
    corrupt_response_magic_ = true;
}

void EmulatedUsbIo::ResetPending() {
    pending_ = false;
    data_phase_seen_ = false;
    executed_ = false;
    pending_command_ = Command{};
    pending_tx_.clear();
    pending_response_ = Response{};
}

Error EmulatedUsbIo::ExecutePending(std::uint8_t* rx_data, std::size_t rx_size) {
    Transaction transaction;
    transaction.command = pending_command_;
    if (!pending_tx_.empty()) {
        transaction.tx_data = pending_tx_.data();
        transaction.tx_size = pending_tx_.size();
    }
    transaction.rx_data = rx_data;
    transaction.rx_size = rx_size;
    const Error status = device_.Transact(transaction);
    pending_response_ = transaction.response;
    executed_ = true;
    return status;
}

} // namespace metoo
