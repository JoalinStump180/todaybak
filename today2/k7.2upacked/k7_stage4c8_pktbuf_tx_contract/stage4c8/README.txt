Stage 4C.8 — PktBuf TX contract audit

Contents:
- stage4c8_pktbuf_tx_contract.md: source-grounded findings and implementation gate.
- xenet_Send_internal_reference.c: original legacy TX function excerpt for review.

No DmaSendPkt transfer implementation is enabled in this increment. The bridge remains fail-closed until DMA buffer provenance, AXI-Stream RTL, packet completion, and accounting are handled together.
