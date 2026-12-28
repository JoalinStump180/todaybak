#include <cstdint>
#include <type_traits>

#include "metoo/error.hpp"
#include "metoo/front_panel.hpp"
#include "metoo/libusb_io.hpp"
#include "metoo/protocol.h"
#include "metoo/transport.hpp"

static_assert(static_cast<std::uint8_t>(metoo::Error::Ok) == METOO_STATUS_OK,
              "Host and protocol success values must match");
static_assert(!std::is_copy_constructible<metoo::FrontPanel>::value,
              "A device owner must not be copyable");
static_assert(std::is_move_constructible<metoo::FrontPanel>::value,
              "A device owner should be movable");
static_assert(!std::is_copy_constructible<metoo::LibUsbIo>::value,
              "A libusb context/device owner must not be copyable");

int main() {
    metoo::Command command;
    command.op = METOO_OP_WRITE_TO_PIPE_IN;
    command.endpoint = METOO_EP_PIPE_IN_BASE;
    command.length = 16;
    return command.length == 16 && metoo::Succeeded(metoo::Error::Ok) ? 0 : 1;
}
