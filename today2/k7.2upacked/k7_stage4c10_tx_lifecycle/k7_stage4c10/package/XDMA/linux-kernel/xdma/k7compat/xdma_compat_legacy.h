/* SPDX-License-Identifier: GPL-2.0 */
#ifndef K7_XDMA_COMPAT_LEGACY_H
#define K7_XDMA_COMPAT_LEGACY_H
#include <linux/types.h>

#define PKT_SOP       0x80000000U
#define PKT_EOP       0x40000000U
#define PKT_ERROR     0x10000000U
#define PKT_UNUSED    0x00004000U
#define PKT_ALL       0x00800000U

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

#ifdef CONFIG_64BIT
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
} UserPtrs;
#else
typedef struct {
	u32 privData;
	u32 versionReg;
	unsigned int mode;
	int (*UserInit)(u32 barbase, u32 privdata);
	int (*UserRemove)(void *handle, u32 privdata);
	int (*UserIntr)(void *handle, u32 privdata);
	int (*UserGetPkt)(void *handle, PktBuf *bufs, unsigned int size, int count, u32 privdata);
	int (*UserPutPkt)(void *handle, PktBuf *bufs, int count, u32 privdata);
	int (*UserSetState)(void *handle, UserState *state, u32 privdata);
	int (*UserGetState)(void *handle, UserState *state, u32 privdata);
} UserPtrs;
#endif

void *DmaRegister(int engine, int bar, UserPtrs *uptr, int pktsize);
int DmaUnregister(void *handle);
int DmaSendPkt(void *handle, PktBuf *pkts, int numpkts);
int DmaSendPages(void *handle, PktBuf **pkts, int numpkts);
int DmaSendPages_Tx(void *handle, PktBuf **pkts, int numpkts);
void *DmaBaseAddress(int bar);
#endif
