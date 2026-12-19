#!/usr/bin/env python3
"""Static lifecycle regression checks for Stage 4C.10."""
from pathlib import Path

ROOT = Path(__file__).resolve().parent / "package"
legacy = (ROOT / "XDMA/linux-kernel/xdma/k7compat/xdma_compat_legacy.c").read_text()
core = (ROOT / "XDMA/linux-kernel/xdma/k7compat/xdma_compat_core.c").read_text()
xg = (ROOT / "reference/legacy_k7_driver/xxgbeth0/xgadapter.c").read_text()

def require(condition, message):
    if not condition:
        raise SystemExit("FAIL: " + message)
    print("PASS:", message)

completion = core[core.index("static void k7dma_compat_completion_work"):
                  core.index("static void k7dma_compat_xdma_done")]
unregister = legacy[legacy.index("int DmaUnregister(void *handle)"):
                    legacy.index("EXPORT_SYMBOL(DmaUnregister);")]
send = legacy[legacy.index("int DmaSendPkt(void *handle"):
              legacy.index("EXPORT_SYMBOL(DmaSendPkt);")]
txpos = xg.find("int myTxPutPkt", 40000)
txstart = xg.rfind("#ifdef X86_64", 0, txpos)
txcb = xg[txstart:xg.index("int mySetState", txpos)]
cleanup = xg[xg.index("static void /*__exit*/ xtenet_cleanup(void)"):
              xg.index("module_init(xtenet_init);")]

require(completion.index("complete(cookie, result);") <
        completion.index("k7dma_compat_io_put("),
        "outstanding lease remains held through UserPutPkt callback")
require("req->xdma_status < 0" in completion and "result != req->expected_len" in completion,
        "XDMA errors and short/partial packet completions are reported as failures")
require("atomic_xchg(&req->callback_seen, 1)" in core,
        "duplicate XDMA completion notification is suppressed")
require("wait_event(h->active_wq, atomic_read(&h->active_calls) == 0)" in unregister,
        "unregister drains API calls already inside DmaSendPkt")
require("k7dma_compat_wait_idle" in unregister and
        unregister.index("k7dma_compat_wait_idle") <
        unregister.index("h->callbacks.UserRemove"),
        "unregister waits for accepted packet callbacks before client removal")
require("k7dma_legacy_enter(h)" in send and "k7dma_legacy_exit(h)" in send,
        "DmaSendPkt pins the registration handle across every submission path")
require("dev_kfree_skb_any(skb)" in txcb and "PKT_ERROR" in txcb,
        "TX completion frees each accepted skb and accounts completion errors")
require("if (state == READY)\n        unregister_netdev(ndev);" in cleanup and
        cleanup.index("unregister_netdev(ndev)") < cleanup.index("DmaUnregister("),
        "network stack is stopped before DMA registrations are drained")
require("PktBuf Pkt[MAX_SKB_FRAGS + 1]" in xg,
        "legacy descriptor array accommodates linear head plus maximum skb fragments")
send_internal = xg[xg.index("static int xenet_Send_internal(struct sk_buff *skb"):
                   xg.index("static void xenet_tx_timeout", xg.index("static int xenet_Send_internal(struct sk_buff *skb"))]
require("Do not stop the queue here" in send_internal and
        "lp->stats.tx_packets++" in send_internal,
        "synchronous submit failure retains skb and does not strand a stopped queue")
print("All Stage 4C.10 static lifecycle checks passed.")
