#include "metoo/front_panel.hpp"

#include <algorithm>
#include <array>
#include <fstream>
#include <limits>
#include <utility>

#include "metoo/protocol.h"

namespace metoo {
namespace {

[[nodiscard]] bool InRange(std::uint8_t value, std::uint8_t base, std::uint8_t limit) {
    return value >= base && value < limit;
}

[[nodiscard]] bool ValidPipeLength(std::size_t length) {
    return length <= std::numeric_limits<std::uint32_t>::max() &&
           length % METOO_PIPE_ALIGNMENT_BYTES == 0;
}

[[nodiscard]] bool ValidBlockSize(std::size_t length, std::size_t block_size_bytes) {
    return ValidPipeLength(block_size_bytes) &&
           (length == 0 || block_size_bytes != 0);
}

void StoreTransferred(std::size_t* destination, std::uint32_t value) {
    if (destination != nullptr) *destination = static_cast<std::size_t>(value);
}

} // namespace

class FrontPanel::Impl {
public:
    explicit Impl(std::unique_ptr<IUsbTransport> transport_in)
        : transport(std::move(transport_in)) {}

    std::unique_ptr<IUsbTransport> transport;
    std::array<std::uint32_t, METOO_WIRE_ENDPOINT_COUNT> wire_in_cache{};
    std::array<std::uint32_t, METOO_WIRE_ENDPOINT_COUNT> wire_out_cache{};
    std::array<std::uint32_t, METOO_TRIGGER_ENDPOINT_COUNT> trigger_out_cache{};
    bool wire_out_valid = false;
    bool trigger_out_valid = false;
    std::uint32_t next_sequence = 1;

    [[nodiscard]] Error RequireTransport() const {
        return transport ? Error::Ok : Error::NotImplemented;
    }

    [[nodiscard]] Error RequireOpen() const {
        if (!transport) return Error::NotImplemented;
        return transport->IsOpen() ? Error::Ok : Error::NotOpen;
    }

    void InvalidateSnapshots() {
        wire_out_valid = false;
        trigger_out_valid = false;
    }

    void ResetState() {
        wire_in_cache.fill(0);
        wire_out_cache.fill(0);
        trigger_out_cache.fill(0);
        InvalidateSnapshots();
        next_sequence = 1;
    }

    [[nodiscard]] std::uint32_t AllocateSequence() {
        const std::uint32_t result = next_sequence++;
        if (next_sequence == 0) next_sequence = 1;
        return result;
    }

    Error Run(Transaction& transaction) {
        const Error open_status = RequireOpen();
        if (Failed(open_status)) return open_status;

        transaction.command.sequence = AllocateSequence();
        transaction.response = Response{};
        const Error transport_status = transport->Transact(transaction);
        if (Failed(transport_status)) return transport_status;
        if (transaction.response.sequence != transaction.command.sequence) {
            return Error::ProtocolError;
        }
        return transaction.response.status;
    }

    Error RunSimple(std::uint8_t op,
                    std::uint8_t endpoint = 0,
                    std::uint32_t data = 0,
                    std::uint32_t address = 0,
                    Response* response = nullptr) {
        Transaction transaction;
        transaction.command.op = op;
        transaction.command.endpoint = endpoint;
        transaction.command.data = data;
        transaction.command.address = address;
        const Error status = Run(transaction);
        if (response != nullptr) *response = transaction.response;
        return status;
    }

    Error RunPipe(std::uint8_t op,
                  std::uint8_t endpoint,
                  const std::uint8_t* tx_data,
                  std::uint8_t* rx_data,
                  std::size_t length,
                  std::size_t block_size_bytes,
                  std::size_t* transferred) {
        StoreTransferred(transferred, 0);
        Transaction transaction;
        transaction.command.op = op;
        transaction.command.endpoint = endpoint;
        transaction.command.length = static_cast<std::uint32_t>(length);
        transaction.command.data = static_cast<std::uint32_t>(
            block_size_bytes / METOO_PIPE_ALIGNMENT_BYTES);
        if (op == METOO_OP_WRITE_TO_PIPE_IN || op == METOO_OP_WRITE_TO_BT_PIPE_IN) {
            transaction.tx_data = tx_data;
            transaction.tx_size = length;
        } else {
            transaction.rx_data = rx_data;
            transaction.rx_size = length;
        }
        const Error status = Run(transaction);
        StoreTransferred(transferred, transaction.response.transferred);
        if (Failed(status)) return status;
        return transaction.response.transferred == length ? Error::Ok : Error::ShortTransfer;
    }
};

FrontPanel::FrontPanel()
    : FrontPanel(std::unique_ptr<IUsbTransport>{}) {}

FrontPanel::FrontPanel(std::unique_ptr<IUsbTransport> transport)
    : impl_(std::make_unique<Impl>(std::move(transport))) {}

FrontPanel::~FrontPanel() = default;
FrontPanel::FrontPanel(FrontPanel&&) noexcept = default;
FrontPanel& FrontPanel::operator=(FrontPanel&&) noexcept = default;

Error FrontPanel::GetDeviceCount(std::size_t& count) {
    count = 0;
    const Error transport_status = impl_->RequireTransport();
    if (Failed(transport_status)) return transport_status;

    std::vector<DeviceInfo> devices;
    const Error status = impl_->transport->Enumerate(devices);
    if (Succeeded(status)) count = devices.size();
    return status;
}

Error FrontPanel::GetDeviceList(std::vector<DeviceInfo>& devices) {
    devices.clear();
    const Error transport_status = impl_->RequireTransport();
    if (Failed(transport_status)) return transport_status;

    std::vector<DeviceInfo> result;
    const Error status = impl_->transport->Enumerate(result);
    if (Succeeded(status)) devices = std::move(result);
    return status;
}

Error FrontPanel::OpenBySerial(std::string_view serial) {
    const Error transport_status = impl_->RequireTransport();
    if (Failed(transport_status)) return transport_status;
    if (impl_->transport->IsOpen()) return Error::InvalidState;

    const Error status = impl_->transport->Open(serial);
    if (Succeeded(status)) impl_->ResetState();
    return status;
}

void FrontPanel::Close() noexcept {
    if (impl_->transport) impl_->transport->Close();
    impl_->ResetState();
}

bool FrontPanel::IsOpen() const noexcept {
    return impl_->transport && impl_->transport->IsOpen();
}

Error FrontPanel::ConfigureFpga(const std::string& bitfile_path) {
    std::ifstream input(bitfile_path, std::ios::binary);
    if (!input) return Error::IoError;

    std::vector<std::uint8_t> data;
    char byte = 0;
    while (input.get(byte)) {
        data.push_back(static_cast<std::uint8_t>(static_cast<unsigned char>(byte)));
    }
    if (!input.eof()) return Error::IoError;
    return ConfigureFpgaFromMemory(data.data(), data.size());
}

Error FrontPanel::ConfigureFpgaFromMemory(const std::uint8_t* data, std::size_t size) {
    if (data == nullptr || size == 0 ||
        size > std::numeric_limits<std::uint32_t>::max()) {
        return Error::InvalidArgument;
    }
    const Error open_status = impl_->RequireOpen();
    if (Failed(open_status)) return open_status;

    Transaction begin;
    begin.command.op = METOO_OP_CONFIGURE_BEGIN;
    begin.command.length = static_cast<std::uint32_t>(size);
    begin.tx_data = data;
    begin.tx_size = size;
    const Error begin_status = impl_->Run(begin);
    if (Failed(begin_status)) return begin_status;
    if (begin.response.transferred != size) return Error::ShortTransfer;

    return impl_->RunSimple(METOO_OP_CONFIGURE_END);
}

Error FrontPanel::IsFrontPanelEnabled(bool& enabled) {
    enabled = false;
    Response response;
    const Error status = impl_->RunSimple(METOO_OP_IS_FRONTPANEL_ENABLED, 0, 0, 0, &response);
    if (Failed(status)) return status;
    if (response.value > 1) return Error::ProtocolError;
    enabled = response.value != 0;
    return Error::Ok;
}

Error FrontPanel::ResetFpga() {
    const Error status = impl_->RunSimple(METOO_OP_RESET_FPGA);
    if (Succeeded(status)) impl_->InvalidateSnapshots();
    return status;
}

Error FrontPanel::SetWireInValue(std::uint8_t endpoint,
                                 std::uint32_t value,
                                 std::uint32_t mask) {
    if (!InRange(endpoint, METOO_EP_WIRE_IN_BASE, METOO_EP_WIRE_IN_LIMIT)) {
        return Error::InvalidArgument;
    }
    auto& cached = impl_->wire_in_cache[endpoint - METOO_EP_WIRE_IN_BASE];
    cached = (cached & ~mask) | (value & mask);
    return Error::Ok;
}

Error FrontPanel::UpdateWireIns() {
    const Error open_status = impl_->RequireOpen();
    if (Failed(open_status)) return open_status;

    for (std::uint32_t index = 0; index < METOO_WIRE_ENDPOINT_COUNT; ++index) {
        const Error status = impl_->RunSimple(
            METOO_OP_SET_WIRE_IN,
            static_cast<std::uint8_t>(METOO_EP_WIRE_IN_BASE + index),
            impl_->wire_in_cache[index]);
        if (Failed(status)) return status;
    }
    return impl_->RunSimple(METOO_OP_UPDATE_WIRE_INS);
}

Error FrontPanel::UpdateWireOuts() {
    impl_->wire_out_valid = false;
    const Error open_status = impl_->RequireOpen();
    if (Failed(open_status)) return open_status;

    Error status = impl_->RunSimple(METOO_OP_UPDATE_WIRE_OUTS);
    if (Failed(status)) return status;

    std::array<std::uint32_t, METOO_WIRE_ENDPOINT_COUNT> updated{};
    for (std::uint32_t index = 0; index < METOO_WIRE_ENDPOINT_COUNT; ++index) {
        Response response;
        status = impl_->RunSimple(
            METOO_OP_GET_WIRE_OUT,
            static_cast<std::uint8_t>(METOO_EP_WIRE_OUT_BASE + index),
            0, 0, &response);
        if (Failed(status)) return status;
        updated[index] = response.value;
    }
    impl_->wire_out_cache = updated;
    impl_->wire_out_valid = true;
    return Error::Ok;
}

Error FrontPanel::GetWireOutValue(std::uint8_t endpoint, std::uint32_t& value) const {
    value = 0;
    if (!InRange(endpoint, METOO_EP_WIRE_OUT_BASE, METOO_EP_WIRE_OUT_LIMIT)) {
        return Error::InvalidArgument;
    }
    if (!impl_->wire_out_valid) return Error::InvalidState;
    value = impl_->wire_out_cache[endpoint - METOO_EP_WIRE_OUT_BASE];
    return Error::Ok;
}

Error FrontPanel::ActivateTriggerIn(std::uint8_t endpoint, std::uint32_t bit_index) {
    if (!InRange(endpoint, METOO_EP_TRIGGER_IN_BASE, METOO_EP_TRIGGER_IN_LIMIT) ||
        bit_index >= 32) {
        return Error::InvalidArgument;
    }
    return impl_->RunSimple(METOO_OP_ACTIVATE_TRIGGER_IN,
                            endpoint,
                            std::uint32_t{1} << bit_index);
}

Error FrontPanel::UpdateTriggerOuts() {
    impl_->trigger_out_valid = false;
    const Error open_status = impl_->RequireOpen();
    if (Failed(open_status)) return open_status;

    Error status = impl_->RunSimple(METOO_OP_UPDATE_TRIGGER_OUTS);
    if (Failed(status)) return status;

    std::array<std::uint32_t, METOO_TRIGGER_ENDPOINT_COUNT> updated{};
    for (std::uint32_t index = 0; index < METOO_TRIGGER_ENDPOINT_COUNT; ++index) {
        Response response;
        status = impl_->RunSimple(
            METOO_OP_GET_TRIGGER_OUT,
            static_cast<std::uint8_t>(METOO_EP_TRIGGER_OUT_BASE + index),
            0, 0, &response);
        if (Failed(status)) return status;
        updated[index] = response.value;
    }
    impl_->trigger_out_cache = updated;
    impl_->trigger_out_valid = true;
    return Error::Ok;
}

Error FrontPanel::IsTriggered(std::uint8_t endpoint,
                              std::uint32_t mask,
                              bool& triggered) const {
    triggered = false;
    if (!InRange(endpoint, METOO_EP_TRIGGER_OUT_BASE, METOO_EP_TRIGGER_OUT_LIMIT)) {
        return Error::InvalidArgument;
    }
    if (!impl_->trigger_out_valid) return Error::InvalidState;
    const auto value = impl_->trigger_out_cache[endpoint - METOO_EP_TRIGGER_OUT_BASE];
    triggered = (value & mask) != 0;
    return Error::Ok;
}

Error FrontPanel::WriteRegister(std::uint32_t address, std::uint32_t value) {
    return impl_->RunSimple(METOO_OP_WRITE_REGISTER, 0, value, address);
}

Error FrontPanel::ReadRegister(std::uint32_t address, std::uint32_t& value) {
    value = 0;
    Response response;
    const Error status = impl_->RunSimple(METOO_OP_READ_REGISTER,
                                          0, 0, address, &response);
    if (Failed(status)) return status;
    value = response.value;
    return Error::Ok;
}

Error FrontPanel::WriteToPipeIn(std::uint8_t endpoint,
                                const std::uint8_t* data,
                                std::size_t length,
                                std::size_t* transferred) {
    if (!InRange(endpoint, METOO_EP_PIPE_IN_BASE, METOO_EP_PIPE_IN_LIMIT) ||
        !ValidPipeLength(length) || (length != 0 && data == nullptr)) {
        StoreTransferred(transferred, 0);
        return Error::InvalidArgument;
    }
    return impl_->RunPipe(METOO_OP_WRITE_TO_PIPE_IN, endpoint,
                          data, nullptr, length, 0, transferred);
}

Error FrontPanel::ReadFromPipeOut(std::uint8_t endpoint,
                                  std::uint8_t* data,
                                  std::size_t length,
                                  std::size_t* transferred) {
    if (!InRange(endpoint, METOO_EP_PIPE_OUT_BASE, METOO_EP_PIPE_OUT_LIMIT) ||
        !ValidPipeLength(length) || (length != 0 && data == nullptr)) {
        StoreTransferred(transferred, 0);
        return Error::InvalidArgument;
    }
    return impl_->RunPipe(METOO_OP_READ_FROM_PIPE_OUT, endpoint,
                          nullptr, data, length, 0, transferred);
}

Error FrontPanel::WriteToBTPipeIn(std::uint8_t endpoint,
                                  const std::uint8_t* data,
                                  std::size_t length,
                                  std::size_t block_size_bytes,
                                  std::size_t* transferred) {
    if (!InRange(endpoint, METOO_EP_PIPE_IN_BASE, METOO_EP_PIPE_IN_LIMIT) ||
        !ValidPipeLength(length) || !ValidBlockSize(length, block_size_bytes) ||
        (length != 0 && data == nullptr)) {
        StoreTransferred(transferred, 0);
        return Error::InvalidArgument;
    }
    return impl_->RunPipe(METOO_OP_WRITE_TO_BT_PIPE_IN, endpoint,
                          data, nullptr, length, block_size_bytes, transferred);
}

Error FrontPanel::ReadFromBTPipeOut(std::uint8_t endpoint,
                                    std::uint8_t* data,
                                    std::size_t length,
                                    std::size_t block_size_bytes,
                                    std::size_t* transferred) {
    if (!InRange(endpoint, METOO_EP_PIPE_OUT_BASE, METOO_EP_PIPE_OUT_LIMIT) ||
        !ValidPipeLength(length) || !ValidBlockSize(length, block_size_bytes) ||
        (length != 0 && data == nullptr)) {
        StoreTransferred(transferred, 0);
        return Error::InvalidArgument;
    }
    return impl_->RunPipe(METOO_OP_READ_FROM_BT_PIPE_OUT, endpoint,
                          nullptr, data, length, block_size_bytes, transferred);
}

} // namespace metoo
