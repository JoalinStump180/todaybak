#include <algorithm>
#include <cstdint>
#include <exception>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "metoo/emulated_usb_io.hpp"
#include "metoo/front_panel.hpp"
#include "metoo/protocol_codec.hpp"
#include "metoo/wire_transport.hpp"

namespace {

void Check(bool condition, const char* expression, int line) {
    if (!condition) {
        throw std::runtime_error("CHECK failed at line " + std::to_string(line) +
                                 ": " + expression);
    }
}

#define CHECK(expression) Check(static_cast<bool>(expression), #expression, __LINE__)

struct WireFixture {
    std::unique_ptr<metoo::EmulatedUsbIo> io_owner;
    metoo::EmulatedUsbIo* io;
    std::unique_ptr<metoo::WireUsbTransport> transport_owner;
    metoo::WireUsbTransport* transport;
    metoo::FrontPanel panel;

    WireFixture()
        : io_owner(std::make_unique<metoo::EmulatedUsbIo>()),
          io(io_owner.get()),
          transport_owner(std::make_unique<metoo::WireUsbTransport>(std::move(io_owner))),
          transport(transport_owner.get()),
          panel(std::move(transport_owner)) {}
};

void Open(WireFixture& fixture) {
    CHECK(fixture.panel.OpenBySerial() == metoo::Error::Ok);
}

void CheckEventOrder(const std::vector<metoo::UsbIoEvent>& events,
                     const std::vector<metoo::UsbIoEvent>& expected) {
    CHECK(events == expected);
}

void EndToEndControlAndConfiguration() {
    WireFixture fixture;
    Open(fixture);
    CHECK(fixture.panel.SetWireInValue(0x03, 0x12345678) == metoo::Error::Ok);
    CHECK(fixture.panel.UpdateWireIns() == metoo::Error::Ok);
    CHECK(fixture.io->Device().CommittedWireInValue(0x03) == 0x12345678);

    fixture.io->Device().SetWireOutValue(0x21, 0xABCDEF01);
    CHECK(fixture.panel.UpdateWireOuts() == metoo::Error::Ok);
    std::uint32_t value = 0;
    CHECK(fixture.panel.GetWireOutValue(0x21, value) == metoo::Error::Ok);
    CHECK(value == 0xABCDEF01);

    fixture.io->ClearIoHistory();
    CHECK(fixture.panel.ActivateTriggerIn(0x40, 7) == metoo::Error::Ok);
    CheckEventOrder(fixture.io->IoHistory(),
                    {metoo::UsbIoEvent::ControlOut, metoo::UsbIoEvent::ControlIn});
    CHECK(fixture.io->Device().LastTriggerInMask(0x40) == (std::uint32_t{1} << 7));

    const std::vector<std::uint8_t> bitstream{1, 2, 3, 4, 5, 6, 7, 8};
    fixture.io->ClearIoHistory();
    CHECK(fixture.panel.ConfigureFpgaFromMemory(bitstream.data(), bitstream.size()) == metoo::Error::Ok);
    CHECK(fixture.io->Device().ConfiguredBitstream() == bitstream);
    CHECK(fixture.io->Device().FpgaConfigured());
    CheckEventOrder(fixture.io->IoHistory(),
                    {metoo::UsbIoEvent::ControlOut, metoo::UsbIoEvent::BulkOut,
                     metoo::UsbIoEvent::ControlIn, metoo::UsbIoEvent::ControlOut,
                     metoo::UsbIoEvent::ControlIn});
}

void PipeDataAndBulkOrdering() {
    WireFixture fixture;
    Open(fixture);
    const std::vector<std::uint8_t> bytes{0, 1, 2, 3, 4, 5, 6, 7};
    std::size_t transferred = 0;

    fixture.io->ClearIoHistory();
    CHECK(fixture.panel.WriteToPipeIn(0x80, bytes.data(), bytes.size(), &transferred) == metoo::Error::Ok);
    CHECK(transferred == bytes.size());
    CHECK(fixture.io->Device().PipeInData(0x80) == bytes);
    CheckEventOrder(fixture.io->IoHistory(),
                    {metoo::UsbIoEvent::ControlOut, metoo::UsbIoEvent::BulkOut,
                     metoo::UsbIoEvent::ControlIn});

    fixture.io->Device().SetPipeOutData(0xA0, bytes);
    std::vector<std::uint8_t> received(bytes.size(), 0);
    fixture.io->ClearIoHistory();
    CHECK(fixture.panel.ReadFromPipeOut(0xA0, received.data(), received.size(), &transferred) == metoo::Error::Ok);
    CHECK(received == bytes);
    CheckEventOrder(fixture.io->IoHistory(),
                    {metoo::UsbIoEvent::ControlOut, metoo::UsbIoEvent::BulkIn,
                     metoo::UsbIoEvent::ControlIn});

    fixture.io->ClearIoHistory();
    CHECK(fixture.panel.ReadFromPipeOut(0xA0, nullptr, 0, &transferred) == metoo::Error::Ok);
    CHECK(transferred == 0);
    CheckEventOrder(fixture.io->IoHistory(),
                    {metoo::UsbIoEvent::ControlOut, metoo::UsbIoEvent::ControlIn});
}

void ExtendedApiSurvivesWireEncoding() {
    WireFixture fixture;
    Open(fixture);
    std::uint32_t value = 0;

    CHECK(fixture.panel.WriteRegister(0x10203040, 0xAABBCCDD) == metoo::Error::Ok);
    CHECK(fixture.panel.ReadRegister(0x10203040, value) == metoo::Error::Ok);
    CHECK(value == 0xAABBCCDD);
    CHECK(fixture.io->Device().CommandHistory().back().op == METOO_OP_READ_REGISTER);

    const std::vector<std::uint8_t> bytes{0, 1, 2, 3, 4, 5, 6, 7};
    std::size_t transferred = 0;
    fixture.io->ClearIoHistory();
    CHECK(fixture.panel.WriteToBTPipeIn(0x80, bytes.data(), bytes.size(), 4,
                                       &transferred) == metoo::Error::Ok);
    CHECK(transferred == bytes.size());
    CHECK(fixture.io->Device().PipeInData(0x80) == bytes);
    CHECK(fixture.io->Device().CommandHistory().back().data == 1);
    CheckEventOrder(fixture.io->IoHistory(),
                    {metoo::UsbIoEvent::ControlOut, metoo::UsbIoEvent::BulkOut,
                     metoo::UsbIoEvent::ControlIn});

    fixture.io->Device().SetPipeOutData(0xA0, bytes);
    std::vector<std::uint8_t> received(bytes.size(), 0);
    fixture.io->ClearIoHistory();
    CHECK(fixture.panel.ReadFromBTPipeOut(0xA0, received.data(), received.size(), 8,
                                         &transferred) == metoo::Error::Ok);
    CHECK(received == bytes);
    CHECK(fixture.io->Device().CommandHistory().back().data == 2);
    CheckEventOrder(fixture.io->IoHistory(),
                    {metoo::UsbIoEvent::ControlOut, metoo::UsbIoEvent::BulkIn,
                     metoo::UsbIoEvent::ControlIn});

    fixture.io->ClearIoHistory();
    CHECK(fixture.panel.ReadFromBTPipeOut(0xA0, nullptr, 0, 4, &transferred) ==
          metoo::Error::Ok);
    CheckEventOrder(fixture.io->IoHistory(),
                    {metoo::UsbIoEvent::ControlOut, metoo::UsbIoEvent::ControlIn});
}

void ShortTransfersStillReturnResponse() {
    WireFixture fixture;
    Open(fixture);
    const std::vector<std::uint8_t> bytes{0, 1, 2, 3, 4, 5, 6, 7};
    std::size_t transferred = 0;

    fixture.io->InjectShortTransfer(4);
    fixture.io->ClearIoHistory();
    CHECK(fixture.panel.WriteToPipeIn(0x80, bytes.data(), bytes.size(), &transferred) == metoo::Error::ShortTransfer);
    CHECK(transferred == 4);
    CHECK(fixture.io->Device().PipeInData(0x80).size() == 4);
    CHECK(fixture.io->IoHistory().back() == metoo::UsbIoEvent::ControlIn);
    CHECK(!fixture.transport->NeedsRecovery());

    fixture.io->Device().SetPipeOutData(0xA0, bytes);
    std::vector<std::uint8_t> received(bytes.size(), 0);
    fixture.io->InjectShortTransfer(4);
    CHECK(fixture.panel.ReadFromPipeOut(0xA0, received.data(), received.size(), &transferred) == metoo::Error::ShortTransfer);
    CHECK(transferred == 4);
    CHECK(std::equal(received.begin(), received.begin() + 4, bytes.begin()));
    CHECK(!fixture.transport->NeedsRecovery());
}

void DeviceErrorsAndSequenceMismatch() {
    WireFixture fixture;
    Open(fixture);
    fixture.io->Device().InjectResponseStatus(metoo::Error::DeviceError);
    CHECK(fixture.panel.ResetFpga() == metoo::Error::DeviceError);
    CHECK(!fixture.transport->NeedsRecovery());

    fixture.io->Device().InjectResponseSequence(0xFFFFFFFFu);
    CHECK(fixture.panel.ResetFpga() == metoo::Error::ProtocolError);
    CHECK(!fixture.transport->NeedsRecovery());
    CHECK(fixture.panel.ResetFpga() == metoo::Error::Ok);
}

void HardFailureRequiresReopen() {
    WireFixture fixture;
    Open(fixture);
    fixture.io->InjectNextIoError(metoo::Error::Timeout);
    CHECK(fixture.panel.ResetFpga() == metoo::Error::Timeout);
    CHECK(fixture.transport->NeedsRecovery());
    CHECK(fixture.panel.ResetFpga() == metoo::Error::InvalidState);

    fixture.panel.Close();
    CHECK(!fixture.transport->NeedsRecovery());
    Open(fixture);
    CHECK(fixture.panel.ResetFpga() == metoo::Error::Ok);
}

void MalformedResponsesAreRejected() {
    WireFixture fixture;
    Open(fixture);
    fixture.io->CorruptNextResponseMagic();
    CHECK(fixture.panel.ResetFpga() == metoo::Error::ProtocolError);
    CHECK(!fixture.transport->NeedsRecovery());
    CHECK(fixture.panel.ResetFpga() == metoo::Error::Ok);

    fixture.io->TruncateNextResponse(8);
    CHECK(fixture.panel.ResetFpga() == metoo::Error::ProtocolError);
    CHECK(!fixture.transport->NeedsRecovery());
    CHECK(fixture.panel.ResetFpga() == metoo::Error::Ok);
}

void WireInputValidation() {
    auto io = std::make_unique<metoo::EmulatedUsbIo>();
    auto* device = io.get();
    metoo::WireUsbTransport transport(std::move(io));
    metoo::Transaction transaction;
    CHECK(transport.Transact(transaction) == metoo::Error::NotOpen);
    CHECK(transport.Open("") == metoo::Error::Ok);

    transaction.command.sequence = 0;
    CHECK(transport.Transact(transaction) == metoo::Error::InvalidArgument);
    transaction.command.sequence = 1;
    transaction.command.flags = 1;
    CHECK(transport.Transact(transaction) == metoo::Error::InvalidArgument);
    transaction.command.flags = 0;
    transaction.command.length = 4;
    CHECK(transport.Transact(transaction) == metoo::Error::InvalidArgument);

    const std::uint8_t tx[4]{};
    std::uint8_t rx[4]{};
    transaction.tx_data = tx;
    transaction.tx_size = 4;
    transaction.rx_data = rx;
    transaction.rx_size = 4;
    CHECK(transport.Transact(transaction) == metoo::Error::InvalidArgument);
    CHECK(device->IoHistory().empty());
}

void BusyResponsesArePolledAndTimeoutIsBounded() {
    WireFixture fixture;
    Open(fixture);
    fixture.io->InjectBusyResponses(3);
    fixture.io->ClearIoHistory();
    CHECK(fixture.panel.ResetFpga() == metoo::Error::Ok);
    CHECK(std::count(fixture.io->IoHistory().begin(), fixture.io->IoHistory().end(),
                     metoo::UsbIoEvent::ControlIn) == 4);
    CHECK(!fixture.transport->NeedsRecovery());

    auto io = std::make_unique<metoo::EmulatedUsbIo>();
    auto* device = io.get();
    metoo::WireUsbTransport transport(std::move(io));
    CHECK(transport.Open("") == metoo::Error::Ok);
    device->InjectBusyResponses(1);
    metoo::Transaction transaction;
    transaction.command.op = METOO_OP_RESET_FPGA;
    transaction.command.sequence = 77;
    transaction.timeout_ms = 0;
    CHECK(transport.Transact(transaction) == metoo::Error::Timeout);
    CHECK(transaction.response.status == metoo::Error::Busy);
    CHECK(transaction.response.sequence == 77);
    CHECK(transport.NeedsRecovery());
}

void LowLevelOutstandingCommandState() {
    metoo::EmulatedUsbIo io;
    CHECK(io.Open("") == metoo::Error::Ok);
    metoo::Command command;
    command.op = METOO_OP_RESET_FPGA;
    command.sequence = 1;
    metoo::CommandBytes command_bytes{};
    CHECK(metoo::EncodeCommand(command, command_bytes) == metoo::Error::Ok);
    CHECK(io.ControlOut(METOO_USB_REQUEST_SUBMIT_COMMAND,
                        command_bytes.data(), command_bytes.size(), 100) == metoo::Error::Ok);
    CHECK(io.ControlOut(METOO_USB_REQUEST_SUBMIT_COMMAND,
                        command_bytes.data(), command_bytes.size(), 100) == metoo::Error::Busy);

    metoo::ResponseBytes response_bytes{};
    std::size_t actual = 0;
    CHECK(io.ControlIn(METOO_USB_REQUEST_GET_RESPONSE,
                       response_bytes.data(), response_bytes.size(), actual, 100) == metoo::Error::Ok);
    CHECK(actual == response_bytes.size());
    CHECK(io.ControlIn(METOO_USB_REQUEST_GET_RESPONSE,
                       response_bytes.data(), response_bytes.size(), actual, 100) == metoo::Error::InvalidState);
    CHECK(io.BulkOut(METOO_USB_DEFAULT_BULK_OUT_EP,
                     command_bytes.data(), command_bytes.size(), actual, 100) == metoo::Error::InvalidState);
}

} // namespace

int main() {
    using Test = std::pair<const char*, void(*)()>;
    const std::vector<Test> tests{
        {"wire control and configuration", EndToEndControlAndConfiguration},
        {"wire pipe data and event ordering", PipeDataAndBulkOrdering},
        {"wire extended API encoding", ExtendedApiSurvivesWireEncoding},
        {"wire short transfers", ShortTransfersStillReturnResponse},
        {"wire device errors and sequence mismatch", DeviceErrorsAndSequenceMismatch},
        {"wire hard-failure recovery", HardFailureRequiresReopen},
        {"wire malformed responses", MalformedResponsesAreRejected},
        {"wire input validation", WireInputValidation},
        {"wire busy-response polling", BusyResponsesArePolledAndTimeoutIsBounded},
        {"low-level outstanding state", LowLevelOutstandingCommandState},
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
              << tests.size() << " wire transport test groups passed\n";
    return failures == 0 ? 0 : 1;
}
