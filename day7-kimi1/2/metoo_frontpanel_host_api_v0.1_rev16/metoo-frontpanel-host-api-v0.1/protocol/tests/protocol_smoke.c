#include "metoo/protocol.h"

int main(void) {
    if (METOO_OP_WRITE_TO_BT_PIPE_IN != 0xB) return 1;
    if (METOO_OP_READ_FROM_BT_PIPE_OUT != 0xC) return 2;
    if (METOO_CMD_DATA_OFFSET + 4u != METOO_COMMAND_BYTES) return 3;
    if (METOO_RSP_TRANSFERRED_OFFSET + 4u != METOO_RESPONSE_BYTES) return 4;
    if (METOO_PIPE_ALIGNMENT_BYTES != 4u) return 5;
    return 0;
}
