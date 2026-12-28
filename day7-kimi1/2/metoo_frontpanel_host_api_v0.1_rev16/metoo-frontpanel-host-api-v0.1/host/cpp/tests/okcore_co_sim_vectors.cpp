#include <array>
#include <cstdint>
#include <exception>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "metoo/front_panel.hpp"
#include "metoo/mock_transport.hpp"
#include "metoo/protocol.h"

namespace {

constexpr std::size_t kMaxVectorWords = 8;

void Check(bool condition, const char* expression, int line) {
    if (!condition) {
        throw std::runtime_error("CHECK failed at line " + std::to_string(line) +
                                 ": " + expression);
    }
}

#define CHECK(expression) Check(static_cast<bool>(expression), #expression, __LINE__)

struct Vector {
    metoo::Command command;
    std::array<std::uint32_t, kMaxVectorWords> tx_words{};
    std::size_t tx_count = 0;
    std::array<std::uint32_t, kMaxVectorWords> rx_words{};
    std::size_t rx_count = 0;
    std::uint32_t expected_value = 0;
    std::uint32_t expected_error = 0;
};

std::uint32_t PackLittleEndian(const std::vector<std::uint8_t>& bytes,
                               std::size_t word_index) {
    const std::size_t offset = word_index * 4;
    return static_cast<std::uint32_t>(bytes.at(offset)) |
           (static_cast<std::uint32_t>(bytes.at(offset + 1)) << 8) |
           (static_cast<std::uint32_t>(bytes.at(offset + 2)) << 16) |
           (static_cast<std::uint32_t>(bytes.at(offset + 3)) << 24);
}

bool IsPipeIn(std::uint8_t op) {
    return op == METOO_OP_WRITE_TO_PIPE_IN || op == METOO_OP_WRITE_TO_BT_PIPE_IN;
}

bool IsPipeOut(std::uint8_t op) {
    return op == METOO_OP_READ_FROM_PIPE_OUT || op == METOO_OP_READ_FROM_BT_PIPE_OUT;
}

bool IsPipe(std::uint8_t op) {
    return IsPipeIn(op) || IsPipeOut(op);
}

class Scenario {
public:
    Scenario()
        : owner(std::make_unique<metoo::MockUsbTransport>()),
          mock(owner.get()),
          panel(std::move(owner)) {}

    void Run() {
        CHECK(panel.OpenBySerial() == metoo::Error::Ok);
        RunWires();
        RunTriggers();
        RunRegisters();
        RunPipes();
    }

    const std::vector<metoo::Command>& Commands() const {
        return mock->CommandHistory();
    }

private:
    void RunWires() {
        CHECK(panel.SetWireInValue(0x03, 0x12345678) == metoo::Error::Ok);
        CHECK(panel.SetWireInValue(0x03, 0x0000AB00, 0x0000FF00) == metoo::Error::Ok);
        CHECK(panel.UpdateWireIns() == metoo::Error::Ok);
        CHECK(mock->CommittedWireInValue(0x03) == 0x1234AB78);

        mock->SetWireOutValue(0x21, 0xABCDEF01);
        CHECK(panel.UpdateWireOuts() == metoo::Error::Ok);
        std::uint32_t value = 0;
        CHECK(panel.GetWireOutValue(0x21, value) == metoo::Error::Ok);
        CHECK(value == 0xABCDEF01);
    }

    void RunTriggers() {
        CHECK(panel.ActivateTriggerIn(0x40, 5) == metoo::Error::Ok);
        mock->SetTriggerOutValue(0x60, 0x20);
        CHECK(panel.UpdateTriggerOuts() == metoo::Error::Ok);
        bool triggered = false;
        CHECK(panel.IsTriggered(0x60, 0x20, triggered) == metoo::Error::Ok);
        CHECK(triggered);
    }

    void RunRegisters() {
        CHECK(panel.WriteRegister(0x10203040, 0xCAFEBABE) == metoo::Error::Ok);
        std::uint32_t value = 0;
        CHECK(panel.ReadRegister(0x10203040, value) == metoo::Error::Ok);
        CHECK(value == 0xCAFEBABE);
    }

    void RunPipes() {
        const std::vector<std::uint8_t> standard{0, 1, 2, 3, 4, 5, 6, 7};
        const std::vector<std::uint8_t> block{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
        std::size_t transferred = 0;

        CHECK(panel.WriteToPipeIn(0x80, standard.data(), standard.size(),
                                  &transferred) == metoo::Error::Ok);
        CHECK(transferred == standard.size());

        mock->SetPipeOutData(0xA0, standard);
        std::vector<std::uint8_t> received(standard.size(), 0);
        CHECK(panel.ReadFromPipeOut(0xA0, received.data(), received.size(),
                                    &transferred) == metoo::Error::Ok);
        CHECK(received == standard);

        CHECK(panel.WriteToBTPipeIn(0x81, block.data(), block.size(), 4,
                                    &transferred) == metoo::Error::Ok);
        CHECK(transferred == block.size());

        mock->SetPipeOutData(0xA1, block);
        received.resize(block.size());
        CHECK(panel.ReadFromBTPipeOut(0xA1, received.data(), received.size(), 8,
                                      &transferred) == metoo::Error::Ok);
        CHECK(received == block);
    }

    std::unique_ptr<metoo::MockUsbTransport> owner;
    metoo::MockUsbTransport* mock;
    metoo::FrontPanel panel;
};

const std::vector<std::uint8_t>& PipeBytes(const metoo::Command& command) {
    static const std::vector<std::uint8_t> standard{0, 1, 2, 3, 4, 5, 6, 7};
    static const std::vector<std::uint8_t> block{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
    const bool block_endpoint = command.endpoint == 0x81 || command.endpoint == 0xA1;
    return block_endpoint ? block : standard;
}

Vector MakeVector(const metoo::Command& command) {
    Vector vector;
    vector.command = command;
    CHECK(command.op <= METOO_OP_READ_FROM_BT_PIPE_OUT);

    switch (command.op) {
        case METOO_OP_GET_WIRE_OUT:
            vector.expected_value = command.endpoint == 0x21 ? 0xABCDEF01 : 0;
            break;
        case METOO_OP_GET_TRIGGER_OUT:
            vector.expected_value = command.endpoint == 0x60 ? 0x20 : 0;
            break;
        case METOO_OP_READ_REGISTER:
            vector.expected_value = command.address == 0x10203040 ? 0xCAFEBABE : 0;
            break;
        default:
            break;
    }

    if (IsPipe(command.op)) {
        CHECK(command.length % METOO_PIPE_ALIGNMENT_BYTES == 0);
        const std::size_t words = command.length / METOO_PIPE_ALIGNMENT_BYTES;
        CHECK(words <= kMaxVectorWords);
        const auto& bytes = PipeBytes(command);
        CHECK(bytes.size() == command.length);
        if (IsPipeIn(command.op)) {
            vector.tx_count = words;
            for (std::size_t index = 0; index < words; ++index) {
                vector.tx_words[index] = PackLittleEndian(bytes, index);
            }
        } else {
            vector.rx_count = words;
            for (std::size_t index = 0; index < words; ++index) {
                vector.rx_words[index] = PackLittleEndian(bytes, index);
            }
        }
    }
    return vector;
}

void WriteHex(std::ostream& output, std::uint32_t value) {
    output << std::hex << value << std::dec;
}

void WriteVector(std::ostream& output, const Vector& vector) {
    const auto& command = vector.command;
    const std::uint32_t rtl_length = IsPipe(command.op)
        ? command.length / METOO_PIPE_ALIGNMENT_BYTES
        : command.length;
    WriteHex(output, command.op);
    output << ' ';
    WriteHex(output, command.endpoint);
    output << ' ';
    WriteHex(output, command.address);
    output << ' ';
    WriteHex(output, rtl_length);
    output << ' ';
    WriteHex(output, command.data);
    output << ' ';
    WriteHex(output, static_cast<std::uint32_t>(vector.tx_count));
    for (std::uint32_t word : vector.tx_words) {
        output << ' ';
        WriteHex(output, word);
    }
    output << ' ';
    WriteHex(output, static_cast<std::uint32_t>(vector.rx_count));
    for (std::uint32_t word : vector.rx_words) {
        output << ' ';
        WriteHex(output, word);
    }
    output << ' ';
    WriteHex(output, vector.expected_value);
    output << ' ';
    WriteHex(output, vector.expected_error);
    output << '\n';
}

} // namespace

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "Usage: okcore_co_sim_vectors OUTPUT_FILE\n";
        return 2;
    }

    try {
        Scenario scenario;
        scenario.Run();
        const auto& commands = scenario.Commands();
        CHECK(!commands.empty());

        std::ofstream output(argv[1]);
        if (!output) throw std::runtime_error("Cannot open output vector file");
        for (const auto& command : commands) {
            const Vector vector = MakeVector(command);
            if (IsPipe(command.op)) {
                CHECK(vector.command.length % METOO_PIPE_ALIGNMENT_BYTES == 0);
                if (command.op == METOO_OP_WRITE_TO_BT_PIPE_IN ||
                    command.op == METOO_OP_READ_FROM_BT_PIPE_OUT) {
                    CHECK(command.data != 0);
                }
            }
            WriteVector(output, vector);
        }
        if (!output) throw std::runtime_error("Failed while writing vectors");
        std::cout << "Generated " << commands.size()
                  << " public-API commands for okCore RTL co-simulation\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
