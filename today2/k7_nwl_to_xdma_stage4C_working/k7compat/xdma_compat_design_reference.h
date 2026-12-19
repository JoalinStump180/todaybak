/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _K7_XDMA_COMPAT_H_
#define _K7_XDMA_COMPAT_H_

/*
 * DESIGN HEADER ONLY — Stage 3. Not compiled or integrated.
 * In Stage 4, use the original xdma_user.h definitions as the canonical ABI
 * (or replace them atomically with these equivalent definitions). Do not
 * include two definitions of PktBuf/UserPtrs in the same translation unit.
 */
#include <linux/types.h>
#include <linux/pci.h>
#include <linux/ethtool.h>

struct k7dma_device;

#ifndef K7DMA_TYPES_FROM_LEGACY_HEADER
typedef struct {
	unsigned char *pktBuf;
	unsigned char *bufInfo;
	unsigned int size;
	unsigned int flags;
	unsigned long long userInfo;
	unsigned char *pageAddr;
	unsigned int pageOffset;
} PktBuf;

typedef struct {
	int LinkState;
	int DataMismatch;
	int Buffers;
	int MinPktSize;
	int MaxPktSize;
	unsigned int TestMode;
} UserState;

#ifdef X86_64
typedef struct {
	u64 privData;
	u64 versionReg;
	unsigned int mode;
	int (*UserInit)(u64 barbase, u64 privdata);
	int (*UserRemove)(void *handle, u64 privdata);
	int (*UserIntr)(void *handle, u64 privdata);
	int (*UserGetPkt)(void *handle, PktBuf *bufs, unsigned int size, int count, u64 privdata);
	int (*UserPutPkt)(void *handle, PktBuf *bufs, int count, u64 privdata);
	int (*UserSetState)(void *handle, UserState *state, u64 privdata);
	int (*UserGetState)(void *handle, UserState *state, u64 privdata);
#ifdef PM_SUPPORT
	int (*UserSuspend_Early)(void *handle, UserState *state, u64 privdata);
	int (*UserSuspend_Late)(void *handle, UserState *state, u64 privdata);
	int (*UserResume)(void *handle, UserState *state, u64 privdata);
#endif
} UserPtrs;
#else
typedef struct {
	unsigned int privData;
	unsigned int versionReg;
	unsigned int mode;
	int (*UserInit)(unsigned int barbase, unsigned int privdata);
	int (*UserRemove)(void *handle, unsigned int privdata);
	int (*UserIntr)(void *handle, unsigned int privdata);
	int (*UserGetPkt)(void *handle, PktBuf *bufs, unsigned int size, int count, unsigned int privdata);
	int (*UserPutPkt)(void *handle, PktBuf *bufs, int count, unsigned int privdata);
	int (*UserSetState)(void *handle, UserState *state, unsigned int privdata);
	int (*UserGetState)(void *handle, UserState *state, unsigned int privdata);
#ifdef PM_SUPPORT
	int (*UserSuspend_Early)(void *handle, UserState *state, unsigned int privdata);
	int (*UserSuspend_Late)(void *handle, UserState *state, unsigned int privdata);
	int (*UserResume)(void *handle, UserState *state, unsigned int privdata);
#endif
} UserPtrs;
#endif /* X86_64 */
#endif /* K7DMA_TYPES_FROM_LEGACY_HEADER */

#define K7_PKT_SOP       0x80000000U
#define K7_PKT_EOP       0x40000000U
#define K7_PKT_ERROR     0x10000000U
#define K7_PKT_UNUSED    0x00004000U
#define K7_PKT_ALL       0x00800000U

/* Legacy facade: retain exact signatures and caller-visible return semantics. */
void *DmaRegister(int engine, int bar, UserPtrs *uptr, int pktsize);
int DmaUnregister(void *handle);
int DmaSendPages_Tx(void *handle, PktBuf **pkts, int numpkts);
int DmaSendPages(void *handle, PktBuf **pkts, int numpkts);
int DmaSendPkt(void *handle, PktBuf *pkts, int numpkts);
void Dma_get_ringparam(void *handle, struct ethtool_ringparam *ering);
void *DmaBaseAddress(int bar);
int DmaMac_WriteReg(int offset, int data);
int DmaMac_ReadReg(int offset);
#ifdef FIFO_EMPTY_CHECK
void DmaFifoEmptyWait(int handleId, u32 type);
#endif

/* Optional device-scoped API for new code; avoids singleton BAR globals. */
int k7dma_device_bind(struct pci_dev *pdev, void *xdma_dev_handle,
		      unsigned int h2c_count, unsigned int c2h_count,
		      struct k7dma_device **out);
void k7dma_device_unbind(struct k7dma_device *dev);
int k7dma_readl(struct k7dma_device *dev, unsigned int bar,
		unsigned long offset, u32 *value);
int k7dma_writel(struct k7dma_device *dev, unsigned int bar,
		 unsigned long offset, u32 value);

#endif /* _K7_XDMA_COMPAT_H_ */
