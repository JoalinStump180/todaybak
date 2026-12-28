#include "metoo/error.hpp"

namespace metoo {

const char* ToString(Error error) noexcept {
    switch (error) {
        case Error::Ok: return "OK";
        case Error::InvalidCommand: return "Invalid command";
        case Error::InvalidArgument: return "Invalid argument";
        case Error::Busy: return "Busy";
        case Error::Unsupported: return "Unsupported";
        case Error::DeviceError: return "Device error";
        case Error::Timeout: return "Timeout";
        case Error::IoError: return "I/O error";
        case Error::ProtocolError: return "Protocol error";
        case Error::ShortTransfer: return "Short transfer";
        case Error::NotOpen: return "Device not open";
        case Error::InvalidState: return "Invalid state";
        case Error::Cancelled: return "Cancelled";
        case Error::NotImplemented: return "Not implemented";
        case Error::NoDevice: return "No matching device";
    }
    return "Unknown error";
}

} // namespace metoo
