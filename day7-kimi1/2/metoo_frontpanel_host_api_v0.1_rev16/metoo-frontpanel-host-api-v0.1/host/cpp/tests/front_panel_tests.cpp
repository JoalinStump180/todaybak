#include <algorithm>
#include <cstdint>
#include <exception>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "metoo/front_panel.hpp"
#include "metoo/mock_transport.hpp"
#include "metoo/protocol.h"

namespace {

void Check(bool condition, const char* expression, int line) {
    if (!condition) {
        throw std::runtime_error("CHECK failed at line " + std::to_string(line) +
                                 ": " + expression);
    }
}

#define CHECK(expression) Check(static_cast<bool>(expression), #expression, __LINE__)

struct Fixture {
    std::unique_ptr<metoo::MockUsbTransport> owner;
    metoo::MockUsbTransport* mock;
    metoo::FrontPanel panel;

    Fixture()
        : owner(std::make_unique<metoo::MockUsbTransport>()),
          mock(owner.get()),
          panel(std::move(owner)) {}

    explicit Fixture(std::vector<metoo::DeviceInfo> devices)
        : owner(std::make_unique<metoo::MockUsbTransport>(std::move(devices))),
          mock(owner.get()),
          panel(std::move(owner)) {}
};

void Open(Fixture& fixture) {
    CHECK(fixture.panel.OpenBySerial() == metoo::Error::Ok);
}

void DeviceEnumerationAndOwnership() {
    std::vector<metoo::DeviceInfo> devices(2);
    devices[0].serial = "A";
    devices[0].product = "First";
    devices[1].serial = "B";
    devices[1].product = "Second";
    Fixture fixture(devices);

    std::size_t count = 99;
    CHECK(fixture.panel.GetDeviceCount(count) == metoo::Error::Ok);
    CHECK(count == 2);
    std::vector<metoo::DeviceInfo> listed;
    CHECK(fixture.panel.GetDeviceList(listed) == metoo::Error::Ok);
    CHECK(listed.size() == 2);
    CHECK(listed[1].product == "Second");

    CHECK(fixture.panel.OpenBySerial("missing") == metoo::Error::NoDevice);
    CHECK(fixture.panel.OpenBySerial("B") == metoo::Error::Ok);
    CHECK(fixture.panel.IsOpen());
    CHECK(fixture.panel.OpenBySerial("A") == metoo::Error::InvalidState);
    fixture.panel.Close();
    CHECK(!fixture.panel.IsOpen());
    CHECK(fixture.panel.UpdateWireIns() == metoo::Error::NotOpen);
}

void DefaultBackendFailsExplicitly() {
    metoo::FrontPanel panel;
    std::size_t count = 0;
    CHECK(panel.GetDeviceCount(count) == metoo::Error::NotImplemented);
    CHECK(panel.UpdateWireIns() == metoo::Error::NotImplemented);
    CHECK(!panel.IsOpen());
}

void WireInCachingMaskAndCommitOrder() {
    Fixture fixture;
    CHECK(fixture.panel.SetWireInValue(0x03, 0x11223344) == metoo::Error::Ok);
    CHECK(fixture.mock->CommandCount() == 0);
    Open(fixture);

    CHECK(fixture.panel.SetWireInValue(0x03, 0x12345678) == metoo::Error::Ok);
    CHECK(fixture.panel.SetWireInValue(0x03, 0x0000AB00, 0x0000FF00) == metoo::Error::Ok);
    CHECK(fixture.mock->CommandCount() == 0);
    CHECK(fixture.panel.SetWireInValue(0x20, 1) == metoo::Error::InvalidArgument);

    CHECK(fixture.panel.UpdateWireIns() == metoo::Error::Ok);
    CHECK(fixture.mock->CommandCount() == 33);
    CHECK(fixture.mock->WireInCommitCount() == 1);
    CHECK(fixture.mock->CommittedWireInValue(0x03) == 0x1234AB78);
    const auto& history = fixture.mock->CommandHistory();
    CHECK(history.front().op == METOO_OP_SET_WIRE_IN);
    CHECK(history.back().op == METOO_OP_UPDATE_WIRE_INS);
    for (std::size_t index = 1; index < history.size(); ++index) {
        CHECK(history[index].sequence == history[index - 1].sequence + 1);
    }
}

void WireOutSnapshotsAreCached() {
    Fixture fixture;
    Open(fixture);
    std::uint32_t value = 0;
    CHECK(fixture.panel.GetWireOutValue(0x21, value) == metoo::Error::InvalidState);

    fixture.mock->SetWireOutValue(0x21, 0x11112222);
    fixture.mock->SetWireOutValue(0x23, 0x33334444);
    CHECK(fixture.panel.UpdateWireOuts() == metoo::Error::Ok);
    CHECK(fixture.mock->CommandCount() == 33);
    CHECK(fixture.panel.GetWireOutValue(0x21, value) == metoo::Error::Ok);
    CHECK(value == 0x11112222);

    const auto calls = fixture.mock->CommandCount();
    fixture.mock->SetWireOutValue(0x21, 0x55556666);
    CHECK(fixture.panel.GetWireOutValue(0x21, value) == metoo::Error::Ok);
    CHECK(value == 0x11112222);
    CHECK(fixture.mock->CommandCount() == calls);
    CHECK(fixture.panel.GetWireOutValue(0x03, value) == metoo::Error::InvalidArgument);

    CHECK(fixture.panel.UpdateWireOuts() == metoo::Error::Ok);
    CHECK(fixture.panel.GetWireOutValue(0x21, value) == metoo::Error::Ok);
    CHECK(value == 0x55556666);
}

void TriggerMasksAndCachedReadback() {
    Fixture fixture;
    Open(fixture);
    CHECK(fixture.panel.ActivateTriggerIn(0x40, 32) == metoo::Error::InvalidArgument);
    CHECK(fixture.mock->CommandCount() == 0);
    CHECK(fixture.panel.ActivateTriggerIn(0x40, 5) == metoo::Error::Ok);
    CHECK(fixture.mock->LastTriggerInMask(0x40) == (std::uint32_t{1} << 5));

    bool triggered = true;
    CHECK(fixture.panel.IsTriggered(0x60, 0x20, triggered) == metoo::Error::InvalidState);
    fixture.mock->SetTriggerOutValue(0x60, 0x20);
    CHECK(fixture.panel.UpdateTriggerOuts() == metoo::Error::Ok);
    CHECK(fixture.mock->CommandCount() == 34); // One activation plus 33 readback calls.
    const auto calls = fixture.mock->CommandCount();
    CHECK(fixture.panel.IsTriggered(0x60, 0x20, triggered) == metoo::Error::Ok);
    CHECK(triggered);
    CHECK(fixture.panel.IsTriggered(0x60, 0x40, triggered) == metoo::Error::Ok);
    CHECK(!triggered);
    CHECK(fixture.mock->CommandCount() == calls);
}

void BasicPipeTransfersAndValidation() {
    Fixture fixture;
    Open(fixture);
    const std::vector<std::uint8_t> bytes{0, 1, 2, 3, 4, 5, 6, 7};
    std::size_t transferred = 99;

    CHECK(fixture.panel.WriteToPipeIn(0x80, bytes.data(), 3) == metoo::Error::InvalidArgument);
    CHECK(fixture.panel.WriteToPipeIn(0x80, nullptr, 4) == metoo::Error::InvalidArgument);
    CHECK(fixture.panel.WriteToPipeIn(0xA0, bytes.data(), 4) == metoo::Error::InvalidArgument);
    CHECK(fixture.mock->CommandCount() == 0);

    CHECK(fixture.panel.WriteToPipeIn(0x80, bytes.data(), bytes.size(), &transferred) == metoo::Error::Ok);
    CHECK(transferred == bytes.size());
    CHECK(fixture.mock->PipeInData(0x80) == bytes);
    CHECK(fixture.mock->CommandHistory().back().length == bytes.size());
    CHECK(fixture.mock->CommandHistory().back().op == METOO_OP_WRITE_TO_PIPE_IN);

    fixture.mock->SetPipeOutData(0xA0, bytes);
    std::vector<std::uint8_t> received(bytes.size(), 0xFF);
    CHECK(fixture.panel.ReadFromPipeOut(0xA0, received.data(), received.size(), &transferred) == metoo::Error::Ok);
    CHECK(transferred == bytes.size());
    CHECK(received == bytes);

    CHECK(fixture.panel.WriteToPipeIn(0x80, nullptr, 0, &transferred) == metoo::Error::Ok);
    CHECK(transferred == 0);
    CHECK(fixture.panel.ReadFromPipeOut(0xA0, nullptr, 0, &transferred) == metoo::Error::Ok);
    CHECK(transferred == 0);
}

void ShortPipeTransfersPropagate() {
    Fixture fixture;
    Open(fixture);
    const std::vector<std::uint8_t> bytes{0, 1, 2, 3, 4, 5, 6, 7};
    std::size_t transferred = 0;

    fixture.mock->InjectShortTransfer(4);
    CHECK(fixture.panel.WriteToPipeIn(0x80, bytes.data(), bytes.size(), &transferred) == metoo::Error::ShortTransfer);
    CHECK(transferred == 4);
    CHECK(fixture.mock->PipeInData(0x80).size() == 4);

    fixture.mock->SetPipeOutData(0xA0, bytes);
    std::vector<std::uint8_t> received(bytes.size(), 0);
    fixture.mock->InjectShortTransfer(4);
    CHECK(fixture.panel.ReadFromPipeOut(0xA0, received.data(), received.size(), &transferred) == metoo::Error::ShortTransfer);
    CHECK(transferred == 4);
    CHECK(std::equal(received.begin(), received.begin() + 4, bytes.begin()));

    const std::vector<std::uint8_t> short_source{9, 8, 7, 6};
    fixture.mock->SetPipeOutData(0xA0, short_source);
    CHECK(fixture.panel.ReadFromPipeOut(0xA0, received.data(), received.size(), &transferred) == metoo::Error::ShortTransfer);
    CHECK(transferred == 4);
}

void RegisterOperationsUseAddressAndDataFields() {
    Fixture fixture;
    std::uint32_t value = 99;
    CHECK(fixture.panel.ReadRegister(0x10203040, value) == metoo::Error::NotOpen);
    CHECK(value == 0);
    Open(fixture);

    CHECK(fixture.panel.WriteRegister(0x10203040, 0x55AA1234) == metoo::Error::Ok);
    const auto& write = fixture.mock->CommandHistory().back();
    CHECK(write.op == METOO_OP_WRITE_REGISTER);
    CHECK(write.endpoint == 0);
    CHECK(write.address == 0x10203040);
    CHECK(write.data == 0x55AA1234);
    CHECK(write.length == 0);

    CHECK(fixture.panel.ReadRegister(0x10203040, value) == metoo::Error::Ok);
    CHECK(value == 0x55AA1234);
    const auto& read = fixture.mock->CommandHistory().back();
    CHECK(read.op == METOO_OP_READ_REGISTER);
    CHECK(read.endpoint == 0);
    CHECK(read.address == 0x10203040);
    CHECK(read.data == 0);
    CHECK(read.length == 0);

    CHECK(fixture.panel.ReadRegister(0xFFFFFFFF, value) == metoo::Error::Ok);
    CHECK(value == 0);
}

void BlockThrottledPipesConvertBytesToWords() {
    Fixture fixture;
    Open(fixture);
    const std::vector<std::uint8_t> bytes{0, 1, 2, 3, 4, 5, 6, 7};
    std::vector<std::uint8_t> received(bytes.size(), 0);
    std::size_t transferred = 99;

    CHECK(fixture.panel.WriteToBTPipeIn(0xA0, bytes.data(), bytes.size(), 4) ==
          metoo::Error::InvalidArgument);
    CHECK(fixture.panel.WriteToBTPipeIn(0x80, bytes.data(), 3, 4) ==
          metoo::Error::InvalidArgument);
    CHECK(fixture.panel.WriteToBTPipeIn(0x80, bytes.data(), bytes.size(), 0) ==
          metoo::Error::InvalidArgument);
    CHECK(fixture.panel.WriteToBTPipeIn(0x80, bytes.data(), bytes.size(), 3) ==
          metoo::Error::InvalidArgument);
    CHECK(fixture.panel.WriteToBTPipeIn(0x80, nullptr, bytes.size(), 4) ==
          metoo::Error::InvalidArgument);
    CHECK(fixture.panel.ReadFromBTPipeOut(0x80, received.data(), received.size(), 4) ==
          metoo::Error::InvalidArgument);
    CHECK(fixture.mock->CommandCount() == 0);

    CHECK(fixture.panel.WriteToBTPipeIn(0x80, bytes.data(), bytes.size(), 4,
                                       &transferred) == metoo::Error::Ok);
    CHECK(transferred == bytes.size());
    CHECK(fixture.mock->PipeInData(0x80) == bytes);
    const auto& write = fixture.mock->CommandHistory().back();
    CHECK(write.op == METOO_OP_WRITE_TO_BT_PIPE_IN);
    CHECK(write.length == bytes.size());
    CHECK(write.data == 1); // Four public bytes become one 32-bit RTL word.

    fixture.mock->SetPipeOutData(0xA0, bytes);
    CHECK(fixture.panel.ReadFromBTPipeOut(0xA0, received.data(), received.size(), 8,
                                         &transferred) == metoo::Error::Ok);
    CHECK(transferred == bytes.size());
    CHECK(received == bytes);
    const auto& read = fixture.mock->CommandHistory().back();
    CHECK(read.op == METOO_OP_READ_FROM_BT_PIPE_OUT);
    CHECK(read.length == bytes.size());
    CHECK(read.data == 2);

    fixture.mock->InjectShortTransfer(4);
    CHECK(fixture.panel.WriteToBTPipeIn(0x80, bytes.data(), bytes.size(), 4,
                                       &transferred) == metoo::Error::ShortTransfer);
    CHECK(transferred == 4);

    CHECK(fixture.panel.WriteToBTPipeIn(0x80, nullptr, 0, 0, &transferred) ==
          metoo::Error::Ok);
    CHECK(transferred == 0);
    CHECK(fixture.panel.ReadFromBTPipeOut(0xA0, nullptr, 0, 4, &transferred) ==
          metoo::Error::Ok);
    CHECK(transferred == 0);
}

void InjectedErrorsAndCacheInvalidation() {
    Fixture fixture;
    Open(fixture);
    fixture.mock->InjectTransportError(metoo::Error::Timeout);
    CHECK(fixture.panel.ResetFpga() == metoo::Error::Timeout);
    fixture.mock->InjectResponseStatus(metoo::Error::DeviceError);
    CHECK(fixture.panel.ResetFpga() == metoo::Error::DeviceError);
    fixture.mock->InjectResponseSequence(0xFFFFFFFFu);
    CHECK(fixture.panel.ResetFpga() == metoo::Error::ProtocolError);

    fixture.mock->SetWireOutValue(0x20, 0x1234);
    CHECK(fixture.panel.UpdateWireOuts() == metoo::Error::Ok);
    std::uint32_t value = 0;
    CHECK(fixture.panel.GetWireOutValue(0x20, value) == metoo::Error::Ok);
    fixture.mock->InjectTransportError(metoo::Error::Timeout);
    CHECK(fixture.panel.UpdateWireOuts() == metoo::Error::Timeout);
    CHECK(fixture.panel.GetWireOutValue(0x20, value) == metoo::Error::InvalidState);
}

void ConfigurationStatusAndReset() {
    Fixture fixture;
    Open(fixture);
    bool enabled = false;
    CHECK(fixture.panel.IsFrontPanelEnabled(enabled) == metoo::Error::Ok);
    CHECK(enabled);
    fixture.mock->SetFrontPanelEnabled(false);
    CHECK(fixture.panel.IsFrontPanelEnabled(enabled) == metoo::Error::Ok);
    CHECK(!enabled);

    const std::vector<std::uint8_t> bitstream{1, 3, 3, 7, 9, 8, 7, 6};
    CHECK(fixture.panel.ConfigureFpgaFromMemory(bitstream.data(), bitstream.size()) == metoo::Error::Ok);
    CHECK(fixture.mock->FpgaConfigured());
    CHECK(fixture.mock->ConfiguredBitstream() == bitstream);
    CHECK(fixture.panel.ConfigureFpgaFromMemory(nullptr, 0) == metoo::Error::InvalidArgument);
    CHECK(fixture.panel.ConfigureFpga("/definitely/not/a/metoo-bitfile.bit") == metoo::Error::IoError);

    fixture.mock->SetWireOutValue(0x20, 1);
    fixture.mock->SetTriggerOutValue(0x60, 1);
    CHECK(fixture.panel.UpdateWireOuts() == metoo::Error::Ok);
    CHECK(fixture.panel.UpdateTriggerOuts() == metoo::Error::Ok);
    CHECK(fixture.panel.ResetFpga() == metoo::Error::Ok);
    CHECK(fixture.mock->ResetCount() == 1);
    std::uint32_t value = 0;
    bool triggered = false;
    CHECK(fixture.panel.GetWireOutValue(0x20, value) == metoo::Error::InvalidState);
    CHECK(fixture.panel.IsTriggered(0x60, 1, triggered) == metoo::Error::InvalidState);
}

void MockDirectProtocolValidation() {
    metoo::MockUsbTransport mock;
    metoo::Transaction transaction;
    transaction.command.op = 0xFF;
    CHECK(mock.Transact(transaction) == metoo::Error::NotOpen);
    CHECK(mock.Open("") == metoo::Error::Ok);
    CHECK(mock.Transact(transaction) == metoo::Error::Ok);
    CHECK(transaction.response.status == metoo::Error::InvalidCommand);

    const std::uint8_t tx = 0;
    std::uint8_t rx = 0;
    transaction.tx_data = &tx;
    transaction.tx_size = 1;
    transaction.rx_data = &rx;
    transaction.rx_size = 1;
    CHECK(mock.Transact(transaction) == metoo::Error::InvalidArgument);
    CHECK(std::string(metoo::ToString(metoo::Error::Ok)) == "OK");
    CHECK(std::string(metoo::ToString(static_cast<metoo::Error>(0xFF))) == "Unknown error");
}

} // namespace

int main() {
    using Test = std::pair<const char*, void(*)()>;
    const std::vector<Test> tests{
        {"device enumeration and ownership", DeviceEnumerationAndOwnership},
        {"default backend failure", DefaultBackendFailsExplicitly},
        {"Wire-In caching and commit order", WireInCachingMaskAndCommitOrder},
        {"Wire-Out cached snapshots", WireOutSnapshotsAreCached},
        {"trigger masks and readback", TriggerMasksAndCachedReadback},
        {"basic pipes and validation", BasicPipeTransfersAndValidation},
        {"short pipe transfers", ShortPipeTransfersPropagate},
        {"register operations", RegisterOperationsUseAddressAndDataFields},
        {"block-throttled pipes and word units", BlockThrottledPipesConvertBytesToWords},
        {"injected errors and cache invalidation", InjectedErrorsAndCacheInvalidation},
        {"configuration, status, and reset", ConfigurationStatusAndReset},
        {"mock protocol validation", MockDirectProtocolValidation},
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
              << tests.size() << " tests passed\n";
    return failures == 0 ? 0 : 1;
}
