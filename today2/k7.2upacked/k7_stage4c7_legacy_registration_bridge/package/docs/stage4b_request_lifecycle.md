# Stage 4B — asynchronous SG request lifecycle

## 1. Scope

This increment adds a low-level compatibility request API on top of the supplied XDMA driver's `xdma_xfer_submit_nowait()` and `xdma_xfer_completion()` functions. It is deliberately below the legacy `PktBuf` facade. It does not yet translate Ethernet skb fragments or raw-data pinned pages.

## 2. Channel allocation

| Legacy engine ID | Legacy role | XDMA direction | XDMA channel |
|---:|---|---|---:|
| 0 | TX0 | H2C | 0 |
| 1 | TX1 | H2C | 1 |
| 32 | RX0 | C2H | 0 |
| 33 | RX1 | C2H | 1 |

The mapping is a software compatibility convention. It still must be checked against the actual replacement FPGA design and channel configuration. `k7dma_compat_attach()` enables the compatibility device only when at least two H2C and two C2H channels are reported.

## 3. Request state sequence

1. Caller owns the SG table and backing buffers.
2. Caller claims the legacy engine and calls `k7dma_compat_submit_sg()`.
3. The compatibility layer pins the channel lease with `k7dma_compat_io_get()` and allocates a request context.
4. `xdma_xfer_submit_nowait()` maps the SG table if requested, creates the libxdma request, and queues descriptors.
5. On a synchronous submit error, the compatibility layer drops its outstanding reference, frees its context, returns the error, and does not call the completion callback.
6. On accepted submission, libxdma later calls `io_done` from engine service. In this supplied implementation engine service holds `engine->lock` at that point.
7. The callback records the status and queues `completion_work`; it does not call the legacy callback and does not reap the request while the engine lock is held.
8. The worker takes the corresponding XDMA engine spinlock and calls `xdma_xfer_completion()`. This is the operation that destroys transfer resources, reaps the request object, and performs libxdma-owned SG unmapping. The lock is required because this supplied libxdma completion helper updates descriptor accounting without acquiring the engine lock itself; its in-tree callback caller executes while that lock is already held.
9. The worker drops the outstanding channel reference, frees the compatibility request context, and invokes the caller's completion callback in workqueue/process context.
10. The caller may release its SG table and backing buffers only after its completion callback.

## 4. SG mapping ownership

- `dma_mapped=false`: libxdma maps the SG table and unmaps it during `xdma_xfer_completion()`. The caller must not separately unmap it.
- `dma_mapped=true`: the caller supplies a valid mapped SG table; libxdma does not unmap it. The caller remains responsible for its mapping after completion.
- In both cases, the SG table and backing memory must remain valid until the compatibility completion callback.
- The request guard uses `sgt->orig_nents` and the active engine's `desc_max` to conservatively reject requests that could exceed the two `tfer[]` slots in this libxdma version (`-E2BIG`). A later batching layer must split larger legacy packet/page groups while preserving packet atomicity.

## 5. XDMA source corrections in this increment

### 5.1 Callback reentrancy on submit failure

The supplied `xdma_xfer_submit_nowait()` called `io_done(-EBUSY)` from a `transfer_init()` failure path and then freed the same request before returning. A callback that called `xdma_xfer_completion()` could therefore race with the submit path's own cleanup. This increment changes that path to return `-EBUSY` synchronously without invoking `io_done`.

### 5.2 Completion error reporting

The supplied `engine_transfer_completion()` always passed status 0, including when the transfer state was `TRANSFER_STATE_FAILED`. It now passes `-EIO` for failed transfers. `xdma_xfer_completion()` now returns its negative error when no bytes completed, while retaining a positive partial byte count if some bytes completed before failure.

### 5.3 Queue failure cleanup

`transfer_queue()` linked a transfer before starting an idle engine. If `engine_start()` failed, the transfer could remain linked while the submit path freed its request. This increment removes that failed transfer from the queue, returns an error, destroys the reserved transfer descriptors, and decrements `desc_used` in the async submit failure path.

## 6. Important remaining teardown limitation

The existing bootstrap's `k7dma_compat_detach()` warns if a lease/request remains active but still frees the compatibility device. The new submit API increments outstanding counts, so a PCI remove or module teardown racing with an accepted request is not safe until a higher-level unregister/drain sequence is implemented. The existing `begin_unregister()` and `wait_idle()` helpers are building blocks, not a complete cancellation or hot-unplug solution. The supplied XDMA API does not expose a robust per-request cancel/reclaim operation in this source snapshot.

Before upper-layer integration, the next increment must define and implement: stop new client submissions; unregister each K7 engine owner; stop/abort hardware engines; reap or explicitly cancel every accepted request; wait for completion work; release all leases; only then close libxdma and free compatibility state.

## 7. Not yet mapped from the K7 ABI

The original K7 source has distinct submission paths:

- Ethernet TX uses `DmaSendPkt()` over skb linear/fragments and carries SOP/EOP plus packet-level `PKT_ALL` behavior.
- Raw-data TX uses `DmaSendPages_Tx()` with pinned pages and offsets.
- Raw-data RX uses `DmaSendPages()` into caller-provided pinned pages.
- Ethernet RX obtains replacement skbs through `UserGetPkt()` and returns completed or unused buffers through `UserPutPkt()`.

Those different ownership and packet-boundary semantics cannot be replaced by one generic SG submission call without a facade/batching layer. This remains the next implementation task.
