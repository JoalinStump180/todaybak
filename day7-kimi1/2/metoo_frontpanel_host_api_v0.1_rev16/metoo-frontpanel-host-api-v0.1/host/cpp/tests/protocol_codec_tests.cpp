#include <algorithm>
#include <array>
#include <cstdint>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "metoo/protocol_codec.hpp"

namespace {

void Check(bool condition, const char* expression, int line) {
    if (!condition) {
        throw std::runtime_error("CHECK failed at line " + std::to_string(line) +
                                 ": " + expression);
    }
}

#define CHECK(expression) Check(static_cast<bool>(expression), #expression, __LINE__)

const metoo::CommandBytes kCommandBytes{
    0x4D, 0x54, 0x01, 0x09, 0x80, 0x00, 0x18, 0x00,
    0x44, 0x33, 0x22, 0x11, 0x88, 0x77, 0x66, 0x55,
    0x00, 0x04, 0x00, 0x00, 0xEF, 0xBE, 0xAD, 0xDE
};

const metoo::ResponseBytes kResponseBytes{
    0x4D, 0x54, 0x01, 0x05, 0x04, 0x03, 0x02, 0x01,
    0xD4, 0xC3, 0xB2, 0xA1, 0x00, 0x10, 0x00, 0x00
};

void CommandKnownVector() {
    metoo::Command command;
    command.op = METOO_OP_WRITE_TO_PIPE_IN;
    command.endpoint = 0x80;
    command.sequence = 0x11223344;
    command.address = 0x55667788;
    command.length = 0x400;
    command.data = 0xDEADBEEF;

    metoo::CommandBytes encoded{};
    CHECK(metoo::EncodeCommand(command, encoded) == metoo::Error::Ok);
    CHECK(encoded == kCommandBytes);

    metoo::Command decoded;
    CHECK(metoo::DecodeCommand(encoded, decoded) == metoo::Error::Ok);
    CHECK(decoded.op == command.op);
    CHECK(decoded.endpoint == command.endpoint);
    CHECK(decoded.flags == 0);
    CHECK(decoded.sequence == command.sequence);
    CHECK(decoded.address == command.address);
    CHECK(decoded.length == command.length);
    CHECK(decoded.data == command.data);

    metoo::CommandBytes reencoded{};
    CHECK(metoo::EncodeCommand(decoded, reencoded) == metoo::Error::Ok);
    CHECK(reencoded == encoded);
}

void ResponseKnownVector() {
    metoo::Response response;
    response.status = metoo::Error::DeviceError;
    response.sequence = 0x01020304;
    response.value = 0xA1B2C3D4;
    response.transferred = 0x1000;

    metoo::ResponseBytes encoded{};
    CHECK(metoo::EncodeResponse(response, encoded) == metoo::Error::Ok);
    CHECK(encoded == kResponseBytes);

    metoo::Response decoded;
    CHECK(metoo::DecodeResponse(encoded, decoded) == metoo::Error::Ok);
    CHECK(decoded.status == response.status);
    CHECK(decoded.sequence == response.sequence);
    CHECK(decoded.value == response.value);
    CHECK(decoded.transferred == response.transferred);
}

void MalformedCommandHandling() {
    auto bytes = kCommandBytes;
    metoo::Command output;
    output.sequence = 0xCAFEBABE;

    bytes[0] = 0;
    CHECK(metoo::DecodeCommand(bytes, output) == metoo::Error::ProtocolError);
    CHECK(output.sequence == 0xCAFEBABE);
    bytes = kCommandBytes;
    bytes[2] = 2;
    CHECK(metoo::DecodeCommand(bytes, output) == metoo::Error::Unsupported);
    bytes = kCommandBytes;
    bytes[6] = 0;
    CHECK(metoo::DecodeCommand(bytes, output) == metoo::Error::ProtocolError);
    bytes = kCommandBytes;
    bytes[5] = 1;
    CHECK(metoo::DecodeCommand(bytes, output) == metoo::Error::Unsupported);
    bytes = kCommandBytes;
    bytes[3] = 0xFF;
    CHECK(metoo::DecodeCommand(bytes, output) == metoo::Error::Ok);
    CHECK(output.op == 0xFF);
}

void MalformedResponseHandling() {
    auto bytes = kResponseBytes;
    metoo::Response output;
    output.sequence = 0xCAFEBABE;

    bytes[1] = 0;
    CHECK(metoo::DecodeResponse(bytes, output) == metoo::Error::ProtocolError);
    CHECK(output.sequence == 0xCAFEBABE);
    bytes = kResponseBytes;
    bytes[2] = 0;
    CHECK(metoo::DecodeResponse(bytes, output) == metoo::Error::Unsupported);
    bytes = kResponseBytes;
    bytes[3] = 0xFF;
    CHECK(metoo::DecodeResponse(bytes, output) == metoo::Error::ProtocolError);
    CHECK(output.sequence == 0xCAFEBABE);

    output.status = static_cast<metoo::Error>(0xFF);
    metoo::ResponseBytes encoded{};
    CHECK(metoo::EncodeResponse(output, encoded) == metoo::Error::InvalidArgument);
}

} // namespace

int main() {
    using Test = std::pair<const char*, void(*)()>;
    const std::vector<Test> tests{
        {"C++ command known vector", CommandKnownVector},
        {"C++ response known vector", ResponseKnownVector},
        {"C++ malformed command handling", MalformedCommandHandling},
        {"C++ malformed response handling", MalformedResponseHandling},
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
              << tests.size() << " C++ codec test groups passed\n";
    return failures == 0 ? 0 : 1;
}
