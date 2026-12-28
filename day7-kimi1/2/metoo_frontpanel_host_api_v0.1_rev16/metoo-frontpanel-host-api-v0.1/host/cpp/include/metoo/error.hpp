#ifndef METOO_ERROR_HPP_INCLUDED
#define METOO_ERROR_HPP_INCLUDED

#include <cstdint>

#include "metoo/protocol.h"

namespace metoo {

/* Numeric values intentionally match the shared C protocol status space. */
enum class Error : std::uint8_t {
    Ok               = METOO_STATUS_OK,
    InvalidCommand   = METOO_STATUS_INVALID_COMMAND,
    InvalidArgument  = METOO_STATUS_INVALID_ARGUMENT,
    Busy             = METOO_STATUS_BUSY,
    Unsupported      = METOO_STATUS_UNSUPPORTED,
    DeviceError      = METOO_STATUS_DEVICE_ERROR,
    Timeout          = METOO_STATUS_TIMEOUT,
    IoError          = METOO_STATUS_IO_ERROR,
    ProtocolError    = METOO_STATUS_PROTOCOL_ERROR,
    ShortTransfer    = METOO_STATUS_SHORT_TRANSFER,
    NotOpen          = METOO_STATUS_NOT_OPEN,
    InvalidState     = METOO_STATUS_INVALID_STATE,
    Cancelled        = METOO_STATUS_CANCELLED,
    NotImplemented   = METOO_STATUS_NOT_IMPLEMENTED,
    NoDevice         = METOO_STATUS_NO_DEVICE
};

/* Implemented with the host library, not in this declaration-only stage. */
const char* ToString(Error error) noexcept;

[[nodiscard]] inline bool Succeeded(Error error) noexcept {
    return error == Error::Ok;
}

[[nodiscard]] inline bool Failed(Error error) noexcept {
    return !Succeeded(error);
}

} // namespace metoo

#endif // METOO_ERROR_HPP_INCLUDED
