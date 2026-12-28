#include <cstdint>
#include <exception>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "fake_libusb.hpp"
#include "metoo/front_panel.hpp"
#include "metoo/libusb_io.hpp"
#include "metoo/protocol_codec.hpp"
#include "metoo/wire_transport.hpp"

namespace {

constexpr std::uint16_t kVendorId = 0x2A19;
constexpr std::uint16_t kProductId = 0x0001;

void Check(bool condition, const char* expression, int line) {
    if (!condition) {
        throw std::runtime_error("CHECK failed at line " + std::to_string(line) +
                                 ": " + expression);
    }
}

#define CHECK(expression) Check(static_cast<bool>(expression), #expression, __LINE__)

struct Fixture {
    fake_libusb::Device* device;
    std::unique_ptr<metoo::LibUsbIo> io_owner;
    metoo::LibUsbIo* io;
    std::unique_ptr<metoo::WireUsbTransport> transport_owner;
    metoo::WireUsbTransport* transport;
    metoo::FrontPanel panel;

    explicit Fixture(int interface_number = 0)
        : device(nullptr),
          io_owner(nullptr),
          io(nullptr),
          transport_owner(nullptr),
          transport(nullptr),
          panel(nullptr) {
        fake_libusb::Reset();
        device = &fake_libusb::AddDevice(kVendorId, kProductId,
                                         "METOO-0001", "Metoo FX3");
        io_owner = std::make_unique<metoo::LibUsbIo>(kVendorId, kProductId,
                                                     interface_number);
        io = io_owner.get();
        transport_owner = std::make_unique<metoo::WireUsbTransport>(
            std::move(io_owner));
        transport = transport_owner.get();
        panel = metoo::FrontPanel(std::move(transport_owner));
    }
};

void Open(Fixture& fixture) {
    CHECK(fixture.panel.OpenBySerial() == metoo::Error::Ok);
}

metoo::CommandBytes ResetCommandBytes() {
    metoo::Command command;
    command.op = METOO_OP_RESET_FPGA;
    command.sequence = 1;
    metoo::CommandBytes bytes{};
    CHECK(metoo::EncodeCommand(command, bytes) == metoo::Error::Ok);
    return bytes;
}

void DiscoveryAndLifecycle() {
    fake_libusb::Reset();
    fake_libusb::AddDevice(0x1234, 0x5678, "OTHER", "Other USB device");
    auto& device = fake_libusb::AddDevice(kVendorId, kProductId,
                                          "METOO-0001", "Metoo FX3");
    metoo::LibUsbIo io(kVendorId, kProductId);

    std::vector<metoo::DeviceInfo> devices;
    CHECK(io.Enumerate(devices) == metoo::Error::Ok);
    CHECK(devices.size() == 1);
    CHECK(devices[0].serial == "METOO-0001");
    CHECK(devices[0].product == "Metoo FX3");
    CHECK(devices[0].vendor_id == kVendorId);
    CHECK(devices[0].product_id == kProductId);
    CHECK(fake_libusb::InitCount() == 1);
    CHECK(fake_libusb::ExitCount() == 0);

    CHECK(io.Open("") == metoo::Error::Ok);
    CHECK(io.IsOpen());
    CHECK(device.io->IsOpen());
    CHECK(fake_libusb::ClaimCount() == 1);
    CHECK(fake_libusb::LastInterface() == 0);

    io.Close();
    CHECK(!io.IsOpen());
    CHECK(!device.io->IsOpen());
    CHECK(fake_libusb::ReleaseCount() == 1);
    CHECK(fake_libusb::ExitCount() == 1);

    CHECK(io.Enumerate(devices) == metoo::Error::Ok);
    CHECK(fake_libusb::InitCount() == 2);
    io.Close();
    CHECK(fake_libusb::ExitCount() == 2);
}

void SerialSelectionAndOpenRules() {
    fake_libusb::Reset();
    auto& first = fake_libusb::AddDevice(kVendorId, kProductId,
                                         "METOO-A", "Metoo A");
    auto& second = fake_libusb::AddDevice(kVendorId, kProductId,
                                          "METOO-B", "Metoo B");
    metoo::LibUsbIo io(kVendorId, kProductId);

    CHECK(io.Open("METOO-B") == metoo::Error::Ok);
    CHECK(second.io->IsOpen());
    CHECK(!first.io->IsOpen());
    CHECK(io.Open("METOO-A") == metoo::Error::InvalidState);
    io.Close();

    CHECK(io.Open("MISSING") == metoo::Error::NoDevice);
    CHECK(!io.IsOpen());
    CHECK(io.Open("") == metoo::Error::Ok);
    CHECK(first.io->IsOpen());
    CHECK(!second.io->IsOpen());
    io.Close();
}

void DirectControlTransferFields() {
    Fixture fixture;
    Open(fixture);
    const metoo::CommandBytes command = ResetCommandBytes();
    CHECK(fixture.io->ControlOut(METOO_USB_REQUEST_SUBMIT_COMMAND,
                                 command.data(), command.size(), 1234) ==
          metoo::Error::Ok);
    CHECK(!fake_libusb::Transfers().empty());
    const auto& output = fake_libusb::Transfers().back();
    CHECK(output.kind == fake_libusb::TransferKind::ControlOut);
    CHECK(output.request_type ==
          (LIBUSB_ENDPOINT_OUT | LIBUSB_REQUEST_TYPE_VENDOR |
           LIBUSB_RECIPIENT_DEVICE));
    CHECK(output.request == METOO_USB_REQUEST_SUBMIT_COMMAND);
    CHECK(output.value == 0);
    CHECK(output.index == 0);
    CHECK(output.timeout_ms == 1234);
    CHECK(output.output_data == std::vector<std::uint8_t>(command.begin(),
                                                          command.end()));

    metoo::ResponseBytes response{};
    std::size_t actual = 0;
    CHECK(fixture.io->ControlIn(METOO_USB_REQUEST_GET_RESPONSE,
                                response.data(), response.size(), actual, 4321) ==
          metoo::Error::Ok);
    CHECK(actual == response.size());
    const auto& input = fake_libusb::Transfers().back();
    CHECK(input.kind == fake_libusb::TransferKind::ControlIn);
    CHECK(input.request_type ==
          (LIBUSB_ENDPOINT_IN | LIBUSB_REQUEST_TYPE_VENDOR |
           LIBUSB_RECIPIENT_DEVICE));
    CHECK(input.request == METOO_USB_REQUEST_GET_RESPONSE);
    CHECK(input.timeout_ms == 4321);

    metoo::Response decoded;
    CHECK(metoo::DecodeResponse(response, decoded) == metoo::Error::Ok);
    CHECK(decoded.status == metoo::Error::Ok);
    CHECK(decoded.sequence == 1);
}

void FullFrontPanelPipeIntegration() {
    Fixture fixture;
    Open(fixture);
    const std::vector<std::uint8_t> bytes{0, 1, 2, 3, 4, 5, 6, 7};
    std::size_t transferred = 0;

    fake_libusb::ClearTransfers();
    CHECK(fixture.panel.WriteToPipeIn(0x80, bytes.data(), bytes.size(),
                                      &transferred) == metoo::Error::Ok);
    CHECK(transferred == bytes.size());
    CHECK(fixture.device->io->Device().PipeInData(0x80) == bytes);
    CHECK(fake_libusb::Transfers().size() == 3);
    CHECK(fake_libusb::Transfers()[0].kind == fake_libusb::TransferKind::ControlOut);
    CHECK(fake_libusb::Transfers()[1].kind == fake_libusb::TransferKind::BulkOut);
    CHECK(fake_libusb::Transfers()[1].endpoint == METOO_USB_DEFAULT_BULK_OUT_EP);
    CHECK(fake_libusb::Transfers()[1].output_data == bytes);
    CHECK(fake_libusb::Transfers()[2].kind == fake_libusb::TransferKind::ControlIn);

    fixture.device->io->Device().SetPipeOutData(0xA0, bytes);
    std::vector<std::uint8_t> received(bytes.size(), 0);
    fake_libusb::ClearTransfers();
    CHECK(fixture.panel.ReadFromPipeOut(0xA0, received.data(), received.size(),
                                       &transferred) == metoo::Error::Ok);
    CHECK(received == bytes);
    CHECK(transferred == bytes.size());
    CHECK(fake_libusb::Transfers().size() == 3);
    CHECK(fake_libusb::Transfers()[1].kind == fake_libusb::TransferKind::BulkIn);
    CHECK(fake_libusb::Transfers()[1].endpoint == METOO_USB_DEFAULT_BULK_IN_EP);
}

void ExtendedFrontPanelIntegration() {
    Fixture fixture;
    Open(fixture);
    std::uint32_t value = 0;
    CHECK(fixture.panel.WriteRegister(0x12345678, 0xCAFEBABE) == metoo::Error::Ok);
    CHECK(fixture.panel.ReadRegister(0x12345678, value) == metoo::Error::Ok);
    CHECK(value == 0xCAFEBABE);

    const std::vector<std::uint8_t> bytes{0, 1, 2, 3, 4, 5, 6, 7};
    std::size_t transferred = 0;
    fake_libusb::ClearTransfers();
    CHECK(fixture.panel.WriteToBTPipeIn(0x80, bytes.data(), bytes.size(), 4,
                                       &transferred) == metoo::Error::Ok);
    CHECK(transferred == bytes.size());
    CHECK(fixture.device->io->Device().PipeInData(0x80) == bytes);
    CHECK(fixture.device->io->Device().CommandHistory().back().data == 1);
    CHECK(fake_libusb::Transfers().size() == 3);
    CHECK(fake_libusb::Transfers()[1].kind == fake_libusb::TransferKind::BulkOut);

    fixture.device->io->Device().SetPipeOutData(0xA0, bytes);
    std::vector<std::uint8_t> received(bytes.size(), 0);
    fake_libusb::ClearTransfers();
    CHECK(fixture.panel.ReadFromBTPipeOut(0xA0, received.data(), received.size(), 8,
                                         &transferred) == metoo::Error::Ok);
    CHECK(received == bytes);
    CHECK(fixture.device->io->Device().CommandHistory().back().data == 2);
    CHECK(fake_libusb::Transfers().size() == 3);
    CHECK(fake_libusb::Transfers()[1].kind == fake_libusb::TransferKind::BulkIn);
}

void ShortTransferSemantics() {
    Fixture fixture;
    Open(fixture);
    const std::vector<std::uint8_t> bytes{0, 1, 2, 3, 4, 5, 6, 7};
    std::size_t transferred = 0;

    fixture.device->io->InjectShortTransfer(4);
    CHECK(fixture.panel.WriteToPipeIn(0x80, bytes.data(), bytes.size(),
                                      &transferred) == metoo::Error::ShortTransfer);
    CHECK(transferred == 4);
    CHECK(!fixture.transport->NeedsRecovery());
    CHECK(fake_libusb::Transfers().back().kind ==
          fake_libusb::TransferKind::ControlIn);

    fixture.device->io->Device().SetPipeOutData(0xA0, bytes);
    std::vector<std::uint8_t> received(bytes.size(), 0);
    fixture.device->io->InjectShortTransfer(4);
    CHECK(fixture.panel.ReadFromPipeOut(0xA0, received.data(), received.size(),
                                       &transferred) == metoo::Error::ShortTransfer);
    CHECK(transferred == 4);
    CHECK(!fixture.transport->NeedsRecovery());

    fixture.device->io->TruncateNextResponse(8);
    CHECK(fixture.panel.ResetFpga() == metoo::Error::ProtocolError);
    CHECK(!fixture.transport->NeedsRecovery());
    CHECK(fixture.panel.ResetFpga() == metoo::Error::Ok);
}

void TimeoutAndRecovery() {
    Fixture fixture;
    Open(fixture);
    fake_libusb::SetNextTransferStatus(LIBUSB_ERROR_TIMEOUT);
    CHECK(fixture.panel.ResetFpga() == metoo::Error::Timeout);
    CHECK(fixture.transport->NeedsRecovery());
    CHECK(fixture.panel.ResetFpga() == metoo::Error::InvalidState);

    fixture.panel.Close();
    CHECK(!fixture.transport->NeedsRecovery());
    Open(fixture);
    CHECK(fixture.panel.ResetFpga() == metoo::Error::Ok);
}

void LibUsbErrorMapping() {
    Fixture fixture;
    Open(fixture);
    const metoo::CommandBytes command = ResetCommandBytes();
    const std::vector<std::pair<int, metoo::Error>> cases{
        {LIBUSB_ERROR_TIMEOUT, metoo::Error::Timeout},
        {LIBUSB_ERROR_NO_DEVICE, metoo::Error::NoDevice},
        {LIBUSB_ERROR_NOT_FOUND, metoo::Error::NoDevice},
        {LIBUSB_ERROR_BUSY, metoo::Error::Busy},
        {LIBUSB_ERROR_INVALID_PARAM, metoo::Error::InvalidArgument},
        {LIBUSB_ERROR_NOT_SUPPORTED, metoo::Error::Unsupported},
        {LIBUSB_ERROR_INTERRUPTED, metoo::Error::Cancelled},
        {LIBUSB_ERROR_PIPE, metoo::Error::IoError},
        {LIBUSB_ERROR_ACCESS, metoo::Error::IoError},
        {LIBUSB_ERROR_OVERFLOW, metoo::Error::IoError},
        {LIBUSB_ERROR_NO_MEM, metoo::Error::IoError},
        {LIBUSB_ERROR_OTHER, metoo::Error::IoError},
    };
    for (const auto& test : cases) {
        fake_libusb::SetNextTransferStatus(test.first);
        CHECK(fixture.io->ControlOut(METOO_USB_REQUEST_SUBMIT_COMMAND,
                                     command.data(), command.size(), 100) ==
              test.second);
    }
}

void TransferArgumentValidation() {
    Fixture fixture;
    std::size_t actual = 99;
    std::uint8_t byte = 0;
    CHECK(fixture.io->ControlIn(METOO_USB_REQUEST_GET_RESPONSE,
                                &byte, 1, actual, 100) == metoo::Error::NotOpen);
    CHECK(actual == 0);
    Open(fixture);

    CHECK(fixture.io->ControlOut(METOO_USB_REQUEST_SUBMIT_COMMAND,
                                 nullptr, 1, 100) == metoo::Error::InvalidArgument);
    CHECK(fixture.io->ControlIn(METOO_USB_REQUEST_GET_RESPONSE,
                                nullptr, 1, actual, 100) == metoo::Error::InvalidArgument);
    CHECK(actual == 0);
    CHECK(fixture.io->BulkOut(METOO_USB_DEFAULT_BULK_OUT_EP,
                              nullptr, 1, actual, 100) == metoo::Error::InvalidArgument);
    CHECK(fixture.io->BulkIn(METOO_USB_DEFAULT_BULK_IN_EP,
                             nullptr, 1, actual, 100) == metoo::Error::InvalidArgument);

    const std::size_t transfers_before = fake_libusb::Transfers().size();
    const std::size_t excessive_control =
        static_cast<std::size_t>(std::numeric_limits<std::uint16_t>::max()) + 1;
    const std::size_t excessive_bulk =
        static_cast<std::size_t>(std::numeric_limits<int>::max()) + 1;
    CHECK(fixture.io->ControlOut(METOO_USB_REQUEST_SUBMIT_COMMAND,
                                 &byte, excessive_control, 100) ==
          metoo::Error::InvalidArgument);
    CHECK(fixture.io->ControlIn(METOO_USB_REQUEST_GET_RESPONSE,
                                &byte, excessive_control, actual, 100) ==
          metoo::Error::InvalidArgument);
    CHECK(fixture.io->BulkOut(METOO_USB_DEFAULT_BULK_OUT_EP,
                              &byte, excessive_bulk, actual, 100) ==
          metoo::Error::InvalidArgument);
    CHECK(fixture.io->BulkIn(METOO_USB_DEFAULT_BULK_IN_EP,
                             &byte, excessive_bulk, actual, 100) ==
          metoo::Error::InvalidArgument);
    CHECK(fake_libusb::Transfers().size() == transfers_before);
    CHECK(actual == 0);
}

void SetupFailuresAndInterfaceValidation() {
    fake_libusb::Reset();
    fake_libusb::SetInitStatus(LIBUSB_ERROR_IO);
    metoo::LibUsbIo init_failure(kVendorId, kProductId);
    std::vector<metoo::DeviceInfo> devices(1);
    CHECK(init_failure.Enumerate(devices) == metoo::Error::IoError);
    CHECK(devices.empty());

    fake_libusb::Reset();
    fake_libusb::AddDevice(kVendorId, kProductId,
                           "METOO-0001", "Metoo FX3");
    fake_libusb::SetDeviceListStatus(LIBUSB_ERROR_TIMEOUT);
    metoo::LibUsbIo list_failure(kVendorId, kProductId);
    CHECK(list_failure.Open("") == metoo::Error::Timeout);

    fake_libusb::Reset();
    auto& inaccessible = fake_libusb::AddDevice(kVendorId, kProductId,
                                                "METOO-0001", "Metoo FX3");
    inaccessible.open_status = LIBUSB_ERROR_ACCESS;
    metoo::LibUsbIo open_failure(kVendorId, kProductId);
    CHECK(open_failure.Enumerate(devices) == metoo::Error::Ok);
    CHECK(devices.size() == 1);
    CHECK(devices[0].serial.empty());
    CHECK(devices[0].product.empty());
    CHECK(open_failure.Open("") == metoo::Error::IoError);
    CHECK(!open_failure.IsOpen());

    inaccessible.open_status = LIBUSB_SUCCESS;
    inaccessible.claim_status = LIBUSB_ERROR_BUSY;
    CHECK(open_failure.Open("") == metoo::Error::Busy);
    CHECK(!open_failure.IsOpen());
    inaccessible.claim_status = LIBUSB_SUCCESS;
    CHECK(open_failure.Open("") == metoo::Error::Ok);
    open_failure.Close();

    metoo::LibUsbIo bad_interface(kVendorId, kProductId, -1);
    CHECK(bad_interface.Open("") == metoo::Error::InvalidArgument);
    CHECK(fake_libusb::InitCount() == 1);
}

void CloseIsCompleteDespiteReleaseFailure() {
    fake_libusb::Reset();
    auto& device = fake_libusb::AddDevice(kVendorId, kProductId,
                                          "METOO-0001", "Metoo FX3");
    device.release_status = LIBUSB_ERROR_IO;
    metoo::LibUsbIo io(kVendorId, kProductId, 3);
    CHECK(io.Open("") == metoo::Error::Ok);
    CHECK(fake_libusb::LastInterface() == 3);
    io.Close();
    CHECK(!io.IsOpen());
    CHECK(!device.io->IsOpen());
    CHECK(fake_libusb::ReleaseCount() == 1);
    CHECK(fake_libusb::ExitCount() == 1);
    CHECK(io.Open("") == metoo::Error::Ok);
    io.Close();
    CHECK(fake_libusb::InitCount() == 2);
    CHECK(fake_libusb::ExitCount() == 2);
}

} // namespace

int main() {
    using Test = std::pair<const char*, void(*)()>;
    const std::vector<Test> tests{
        {"libusb discovery and lifecycle", DiscoveryAndLifecycle},
        {"libusb serial selection and open rules", SerialSelectionAndOpenRules},
        {"libusb direct control transfer fields", DirectControlTransferFields},
        {"libusb full FrontPanel pipe integration", FullFrontPanelPipeIntegration},
        {"libusb extended FrontPanel integration", ExtendedFrontPanelIntegration},
        {"libusb short-transfer semantics", ShortTransferSemantics},
        {"libusb timeout and recovery", TimeoutAndRecovery},
        {"libusb error mapping", LibUsbErrorMapping},
        {"libusb transfer argument validation", TransferArgumentValidation},
        {"libusb setup failures and interface validation", SetupFailuresAndInterfaceValidation},
        {"libusb close after release failure", CloseIsCompleteDespiteReleaseFailure},
    };

    int failures = 0;
    for (const auto& test : tests) {
        try {
            test.second();
            std::cout << "[PASS] " << test.first << '\n';
        } catch (const std::exception& error) {
            ++failures;
            std::cerr << "[FAIL] " << test.first << ": " << error.what() << '\n';
        }
    }
    std::cout << tests.size() - static_cast<std::size_t>(failures) << "/"
              << tests.size() << " libusb adapter test groups passed\n";
    return failures == 0 ? 0 : 1;
}
