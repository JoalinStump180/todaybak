#include "metoo/protocol_codec.hpp"

#include "metoo/protocol_codec.h"

namespace metoo {

Error EncodeCommand(const Command& command, CommandBytes& output) noexcept {
    metoo_command_t native{};
    native.op = command.op;
    native.endpoint = command.endpoint;
    native.flags = command.flags;
    native.sequence = command.sequence;
    native.address = command.address;
    native.length = command.length;
    native.data = command.data;
    return static_cast<Error>(metoo_command_encode(&native, output.data(), output.size()));
}

Error DecodeCommand(const CommandBytes& input, Command& command) noexcept {
    metoo_command_t native{};
    const metoo_status_t status = metoo_command_decode(input.data(), input.size(), &native);
    if (status != METOO_STATUS_OK) return static_cast<Error>(status);

    Command parsed;
    parsed.op = native.op;
    parsed.endpoint = native.endpoint;
    parsed.flags = native.flags;
    parsed.sequence = native.sequence;
    parsed.address = native.address;
    parsed.length = native.length;
    parsed.data = native.data;
    command = parsed;
    return Error::Ok;
}

Error EncodeResponse(const Response& response, ResponseBytes& output) noexcept {
    metoo_response_t native{};
    native.status = static_cast<std::uint8_t>(response.status);
    native.sequence = response.sequence;
    native.value = response.value;
    native.transferred = response.transferred;
    return static_cast<Error>(metoo_response_encode(&native, output.data(), output.size()));
}

Error DecodeResponse(const ResponseBytes& input, Response& response) noexcept {
    metoo_response_t native{};
    const metoo_status_t status = metoo_response_decode(input.data(), input.size(), &native);
    if (status != METOO_STATUS_OK) return static_cast<Error>(status);

    Response parsed;
    parsed.status = static_cast<Error>(native.status);
    parsed.sequence = native.sequence;
    parsed.value = native.value;
    parsed.transferred = native.transferred;
    response = parsed;
    return Error::Ok;
}

} // namespace metoo
