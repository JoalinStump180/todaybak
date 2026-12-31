"""cocotb test for metooFx3Transport (the adapter alone, without okCore).

Run from the project root:  python test_fx3_transport.py
"""
import sys
from pathlib import Path

import cocotb
from cocotb.clock import Clock
from cocotb.triggers import FallingEdge
from cocotb_tools.runner import get_runner

MAGIC = 0x01544D


async def reset(dut):
    cocotb.start_soon(Clock(dut.clk, 10, unit="ns").start())
    for name in ("cmd_ready_n", "rsp_ready_n", "pipe_in_ready_n", "pipe_out_ready_n"):
        getattr(dut, "gpif_" + name).value = 1
    for name in ("host_cmd_ready", "host_tx_ready", "host_rx_valid",
                 "host_rsp_valid", "host_rsp_error", "host_rx_data", "host_rsp_data"):
        getattr(dut, name).value = 0
    dut.gpif_data.value = "Z" * 32
    dut.reset.value = 1
    for _ in range(3):
        await FallingEdge(dut.clk)
    dut.reset.value = 0


def command(op, ep, seq, data=0, magic=MAGIC):
    """The six 32-bit words of one command."""
    return [(op << 24) | magic, (0x0018 << 16) | ep, seq, 0, 0, data]


async def send_command(dut, words):
    """Play the FX3 side of the command FIFO."""
    dut.gpif_cmd_ready_n.value = 0
    index = 0
    for _ in range(100):
        if dut.gpif_cs_n.value == 0 and dut.gpif_addr.value == 0:
            dut.gpif_data.value = words[index]
            if dut.gpif_rd_n.value == 1:        # capture phase
                index += 1
        await FallingEdge(dut.clk)
        if index == len(words):
            dut.gpif_cmd_ready_n.value = 1
            dut.gpif_data.value = "Z" * 32
            return
    raise AssertionError("adapter did not read the command")


async def read_response(dut):
    """Collect the four response words written by the adapter."""
    dut.gpif_rsp_ready_n.value = 0
    words = []
    for _ in range(100):
        await FallingEdge(dut.clk)
        if dut.gpif_wr_n.value == 0 and dut.gpif_addr.value == 1:
            words.append(dut.gpif_data.value.to_unsigned())
            if len(words) == 4:
                dut.gpif_rsp_ready_n.value = 1
                return words
    raise AssertionError("no complete response")


@cocotb.test()
async def bad_magic_is_rejected(dut):
    await reset(dut)
    await send_command(dut, command(op=0, ep=3, seq=7, magic=0xBAD000))
    status, seq, value, count = await read_response(dut)
    assert status >> 24 == 8, f"expected PROTOCOL_ERROR, got {status >> 24}"
    assert (seq, value, count) == (7, 0, 0)


@cocotb.test()
async def set_wire_in_reaches_core(dut):
    await reset(dut)
    await send_command(dut, command(op=0, ep=3, seq=42, data=0x12345678))

    for _ in range(20):
        if dut.host_cmd_valid.value == 1:
            break
        await FallingEdge(dut.clk)
    assert dut.host_cmd_valid.value == 1
    assert dut.host_cmd_ep.value.to_unsigned() == 3
    assert dut.host_cmd_data.value.to_unsigned() == 0x12345678

    dut.host_cmd_ready.value = 1
    await FallingEdge(dut.clk)
    dut.host_cmd_ready.value = 0
    dut.host_rsp_valid.value = 1          # pretend to be okCore

    status, seq, _, _ = await read_response(dut)
    assert status == MAGIC               # status byte 0 = OK
    assert seq == 42


def main():
    root = Path.cwd()
    runner = get_runner("icarus")
    runner.build(
        sources=[root / "fpga/transport/rtl/metooFx3Transport.v"],
        hdl_toplevel="metooFx3Transport",
        build_dir=root / "build_cocotb",
        timescale=("1ns", "1ps"),
        always=True,
    )
    runner.test(
        hdl_toplevel="metooFx3Transport",
        test_module=Path(__file__).stem,
        test_dir=Path(__file__).resolve().parent,
        build_dir=root / "build_cocotb",
    )


if __name__ == "__main__":
    sys.exit(main())
