#include "metoo/mock_transport.hpp"

#include <algorithm>
#include <cstring>
#include <stdexcept>
#include <utility>

#include "metoo/protocol.h"

namespace metoo {
namespace {

[[nodiscard]] bool InRange(std::uint8_t value, std::uint8_t base, std::uint8_t limit) {
    return value >= base && value < limit;
}

void RequireRange(std::uint8_t value, std::uint8_t base, std::uint8_t limit) {
    if (!InRange(value, base, limit)) throw std::out_of_range("Invalid metoo endpoint");
}

} // namespace

MockUsbTransport::MockUsbTransport() {
    DeviceInfo device;
    device.serial = "METOO-0001";
    device.product = "Metoo FrontPanel Mock";
    devices_.push_back(std::move(device));
}

MockUsbTransport::MockUsbTransport(std::vector<DeviceInfo> devices)
    : devices_(std::move(devices)) {}

Error MockUsbTransport::Enumerate(std::vector<DeviceInfo>& devices) {
    devices = devices_;
    return Error::Ok;
}

Error MockUsbTransport::Open(std::string_view serial) {
    if (open_) return Error::InvalidState;
    if (devices_.empty()) return Error::NoDevice;
    if (serial.empty()) {
        open_ = true;
        return Error::Ok;
    }
    const auto found = std::find_if(devices_.begin(), devices_.end(),
        [serial](const DeviceInfo& device) {
            return std::string_view(device.serial) == serial;
        });
    if (found == devices_.end()) return Error::NoDevice;
    open_ = true;
    return Error::Ok;
}

void MockUsbTransport::Close() noexcept {
    open_ = false;
}

bool MockUsbTransport::IsOpen() const noexcept {
    return open_;
}

Error MockUsbTransport::Transact(Transaction& transaction) {
    if (!open_) return Error::NotOpen;
    if ((transaction.tx_size != 0 && transaction.tx_data == nullptr) ||
        (transaction.rx_size != 0 && transaction.rx_data == nullptr) ||
        (transaction.tx_size != 0 && transaction.rx_size != 0)) {
        return Error::InvalidArgument;
    }

    command_history_.push_back(transaction.command);
    if (injected_transport_error_) {
        const Error error = *injected_transport_error_;
        injected_transport_error_.reset();
        return error;
    }

    Response response;
    response.sequence = injected_response_sequence_.value_or(transaction.command.sequence);
    injected_response_sequence_.reset();

    auto Complete = [&](Error status) {
        response.status = status;
        transaction.response = response;
        return Error::Ok;
    };

    if (injected_response_status_) {
        const Error status = *injected_response_status_;
        injected_response_status_.reset();
        return Complete(status);
    }

    auto DataLength = [&](std::size_t requested) {
        std::size_t actual = requested;
        if (injected_short_transfer_) {
            actual = std::min(actual, *injected_short_transfer_);
            injected_short_transfer_.reset();
        }
        return actual;
    };

    const auto& command = transaction.command;
    switch (command.op) {
        case METOO_OP_SET_WIRE_IN: {
            if (!InRange(command.endpoint, METOO_EP_WIRE_IN_BASE, METOO_EP_WIRE_IN_LIMIT)) {
                return Complete(Error::InvalidArgument);
            }
            wire_in_staging_.at(command.endpoint - METOO_EP_WIRE_IN_BASE) = command.data;
            return Complete(Error::Ok);
        }
        case METOO_OP_UPDATE_WIRE_INS:
            wire_in_committed_ = wire_in_staging_;
            ++wire_in_commit_count_;
            return Complete(Error::Ok);

        case METOO_OP_UPDATE_WIRE_OUTS:
            wire_out_snapshot_ = wire_out_live_;
            return Complete(Error::Ok);

        case METOO_OP_GET_WIRE_OUT: {
            if (!InRange(command.endpoint, METOO_EP_WIRE_OUT_BASE, METOO_EP_WIRE_OUT_LIMIT)) {
                return Complete(Error::InvalidArgument);
            }
            response.value = wire_out_snapshot_.at(command.endpoint - METOO_EP_WIRE_OUT_BASE);
            return Complete(Error::Ok);
        }
        case METOO_OP_ACTIVATE_TRIGGER_IN: {
            if (!InRange(command.endpoint, METOO_EP_TRIGGER_IN_BASE, METOO_EP_TRIGGER_IN_LIMIT)) {
                return Complete(Error::InvalidArgument);
            }
            trigger_in_last_.at(command.endpoint - METOO_EP_TRIGGER_IN_BASE) = command.data;
            return Complete(Error::Ok);
        }
        case METOO_OP_UPDATE_TRIGGER_OUTS:
            trigger_out_snapshot_ = trigger_out_live_;
            return Complete(Error::Ok);

        case METOO_OP_GET_TRIGGER_OUT: {
            if (!InRange(command.endpoint, METOO_EP_TRIGGER_OUT_BASE, METOO_EP_TRIGGER_OUT_LIMIT)) {
                return Complete(Error::InvalidArgument);
            }
            response.value = trigger_out_snapshot_.at(command.endpoint - METOO_EP_TRIGGER_OUT_BASE);
            return Complete(Error::Ok);
        }
        case METOO_OP_WRITE_REGISTER:
            registers_[command.address] = command.data;
            return Complete(Error::Ok);

        case METOO_OP_READ_REGISTER:
            response.value = registers_[command.address];
            return Complete(Error::Ok);

        case METOO_OP_WRITE_TO_PIPE_IN:
        case METOO_OP_WRITE_TO_BT_PIPE_IN: {
            const bool block_throttled = command.op == METOO_OP_WRITE_TO_BT_PIPE_IN;
            if (!InRange(command.endpoint, METOO_EP_PIPE_IN_BASE, METOO_EP_PIPE_IN_LIMIT) ||
                transaction.rx_size != 0 || transaction.tx_size != command.length ||
                command.length % METOO_PIPE_ALIGNMENT_BYTES != 0 ||
                (block_throttled && command.length != 0 && command.data == 0)) {
                return Complete(Error::InvalidArgument);
            }
            if (command.length == 0) return Complete(Error::Ok);
            const std::size_t actual = DataLength(command.length);
            auto& destination = pipe_in_data_[command.endpoint];
            destination.assign(transaction.tx_data, transaction.tx_data + actual);
            response.transferred = static_cast<std::uint32_t>(actual);
            return Complete(actual == command.length ? Error::Ok : Error::ShortTransfer);
        }
        case METOO_OP_READ_FROM_PIPE_OUT:
        case METOO_OP_READ_FROM_BT_PIPE_OUT: {
            const bool block_throttled = command.op == METOO_OP_READ_FROM_BT_PIPE_OUT;
            if (!InRange(command.endpoint, METOO_EP_PIPE_OUT_BASE, METOO_EP_PIPE_OUT_LIMIT) ||
                transaction.tx_size != 0 || transaction.rx_size != command.length ||
                command.length % METOO_PIPE_ALIGNMENT_BYTES != 0 ||
                (block_throttled && command.length != 0 && command.data == 0)) {
                return Complete(Error::InvalidArgument);
            }
            if (command.length == 0) return Complete(Error::Ok);
            const auto& source = pipe_out_data_[command.endpoint];
            std::size_t actual = std::min<std::size_t>(command.length, source.size());
            actual = std::min(actual, DataLength(actual));
            if (actual != 0) {
                std::memcpy(transaction.rx_data, source.data(), actual);
            }
            response.transferred = static_cast<std::uint32_t>(actual);
            return Complete(actual == command.length ? Error::Ok : Error::ShortTransfer);
        }
        case METOO_OP_GET_DEVICE_INFO:
            response.value = (METOO_PROTOCOL_VERSION_MAJOR << 8) |
                             METOO_PROTOCOL_VERSION_MINOR;
            return Complete(Error::Ok);

        case METOO_OP_IS_FRONTPANEL_ENABLED:
            response.value = front_panel_enabled_ ? 1u : 0u;
            return Complete(Error::Ok);

        case METOO_OP_RESET_FPGA:
            ++reset_count_;
            wire_in_staging_.fill(0);
            wire_in_committed_.fill(0);
            wire_out_snapshot_.fill(0);
            trigger_in_last_.fill(0);
            trigger_out_snapshot_.fill(0);
            return Complete(Error::Ok);

        case METOO_OP_CONFIGURE_BEGIN: {
            if (command.length == 0 || transaction.rx_size != 0 ||
                transaction.tx_size != command.length) {
                return Complete(Error::InvalidArgument);
            }
            const std::size_t actual = DataLength(command.length);
            configured_bitstream_.assign(transaction.tx_data, transaction.tx_data + actual);
            fpga_configured_ = false;
            response.transferred = static_cast<std::uint32_t>(actual);
            return Complete(actual == command.length ? Error::Ok : Error::ShortTransfer);
        }
        case METOO_OP_CONFIGURE_END:
            if (configured_bitstream_.empty()) return Complete(Error::InvalidState);
            fpga_configured_ = true;
            return Complete(Error::Ok);

        default:
            return Complete(Error::InvalidCommand);
    }
}

std::size_t MockUsbTransport::CommandCount() const noexcept {
    return command_history_.size();
}

const std::vector<Command>& MockUsbTransport::CommandHistory() const noexcept {
    return command_history_;
}

void MockUsbTransport::ClearCommandHistory() {
    command_history_.clear();
}

std::uint32_t MockUsbTransport::CommittedWireInValue(std::uint8_t endpoint) const {
    RequireRange(endpoint, METOO_EP_WIRE_IN_BASE, METOO_EP_WIRE_IN_LIMIT);
    return wire_in_committed_.at(endpoint - METOO_EP_WIRE_IN_BASE);
}

std::size_t MockUsbTransport::WireInCommitCount() const noexcept {
    return wire_in_commit_count_;
}

std::uint32_t MockUsbTransport::LastTriggerInMask(std::uint8_t endpoint) const {
    RequireRange(endpoint, METOO_EP_TRIGGER_IN_BASE, METOO_EP_TRIGGER_IN_LIMIT);
    return trigger_in_last_.at(endpoint - METOO_EP_TRIGGER_IN_BASE);
}

void MockUsbTransport::SetWireOutValue(std::uint8_t endpoint, std::uint32_t value) {
    RequireRange(endpoint, METOO_EP_WIRE_OUT_BASE, METOO_EP_WIRE_OUT_LIMIT);
    wire_out_live_.at(endpoint - METOO_EP_WIRE_OUT_BASE) = value;
}

void MockUsbTransport::SetTriggerOutValue(std::uint8_t endpoint, std::uint32_t value) {
    RequireRange(endpoint, METOO_EP_TRIGGER_OUT_BASE, METOO_EP_TRIGGER_OUT_LIMIT);
    trigger_out_live_.at(endpoint - METOO_EP_TRIGGER_OUT_BASE) = value;
}

void MockUsbTransport::SetPipeOutData(std::uint8_t endpoint, std::vector<std::uint8_t> data) {
    RequireRange(endpoint, METOO_EP_PIPE_OUT_BASE, METOO_EP_PIPE_OUT_LIMIT);
    pipe_out_data_[endpoint] = std::move(data);
}

const std::vector<std::uint8_t>& MockUsbTransport::PipeInData(std::uint8_t endpoint) const {
    RequireRange(endpoint, METOO_EP_PIPE_IN_BASE, METOO_EP_PIPE_IN_LIMIT);
    return pipe_in_data_.at(endpoint);
}

void MockUsbTransport::SetFrontPanelEnabled(bool enabled) noexcept {
    front_panel_enabled_ = enabled;
}

bool MockUsbTransport::FpgaConfigured() const noexcept {
    return fpga_configured_;
}

std::size_t MockUsbTransport::ResetCount() const noexcept {
    return reset_count_;
}

const std::vector<std::uint8_t>& MockUsbTransport::ConfiguredBitstream() const noexcept {
    return configured_bitstream_;
}

void MockUsbTransport::InjectTransportError(Error error) {
    if (error == Error::Ok) injected_transport_error_.reset();
    else injected_transport_error_ = error;
}

void MockUsbTransport::InjectResponseStatus(Error error) {
    if (error == Error::Ok) injected_response_status_.reset();
    else injected_response_status_ = error;
}

void MockUsbTransport::InjectResponseSequence(std::uint32_t sequence) {
    injected_response_sequence_ = sequence;
}

void MockUsbTransport::InjectShortTransfer(std::size_t actual_bytes) {
    injected_short_transfer_ = actual_bytes;
}

} // namespace metoo
