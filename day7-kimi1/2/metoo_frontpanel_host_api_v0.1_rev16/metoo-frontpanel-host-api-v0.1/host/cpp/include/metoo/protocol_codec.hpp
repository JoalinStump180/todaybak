#ifndef METOO_PROTOCOL_CODEC_HPP_INCLUDED
#define METOO_PROTOCOL_CODEC_HPP_INCLUDED

#include <array>
#include <cstdint>

#include "metoo/error.hpp"
#include "metoo/transport.hpp"

namespace metoo {

using CommandBytes = std::array<std::uint8_t, METOO_COMMAND_BYTES>;
using ResponseBytes = std::array<std::uint8_t, METOO_RESPONSE_BYTES>;

/* Thin C++ wrappers around the shared C codec used by FX3 firmware. */
Error EncodeCommand(const Command& command, CommandBytes& output) noexcept;
Error DecodeCommand(const CommandBytes& input, Command& command) noexcept;
Error EncodeResponse(const Response& response, ResponseBytes& output) noexcept;
Error DecodeResponse(const ResponseBytes& input, Response& response) noexcept;

} // namespace metoo

#endif // METOO_PROTOCOL_CODEC_HPP_INCLUDED
