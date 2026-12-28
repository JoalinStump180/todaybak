#ifndef METOO_TEST_CY_U3DMA_H_INCLUDED
#define METOO_TEST_CY_U3DMA_H_INCLUDED

#include <stddef.h>
#include <stdint.h>

#include "cyu3error.h"
#include "cyu3os.h"
#include "cyu3types.h"

#define CY_U3P_PIB_SOCKET_0             0x0100u
#define CY_U3P_PIB_SOCKET_1             0x0101u
#define CY_U3P_PIB_SOCKET_2             0x0102u
#define CY_U3P_PIB_SOCKET_3             0x0103u
#define CY_U3P_CPU_SOCKET_CONS          0x3F00u
#define CY_U3P_CPU_SOCKET_PROD          0x3F01u
#define CY_U3P_UIB_SOCKET_CONS_1        0x0301u
#define CY_U3P_UIB_SOCKET_PROD_1        0x0401u
#define CY_U3P_DMA_BUFFER_EOP                0x0002u
#define CY_U3P_DMA_BUFFER_ERROR              0x0004u
#define CY_U3P_DMA_BUFFER_OCCUPIED           0x0008u
#define CY_U3P_DMA_BUFFER_STATUS_WRITE_MASK  0x000Eu

typedef uint16_t CyU3PDmaSocketId_t;

typedef enum CyU3PDmaType_t {
    CY_U3P_DMA_TYPE_MANUAL = 1,
    CY_U3P_DMA_TYPE_MANUAL_IN = 2,
    CY_U3P_DMA_TYPE_MANUAL_OUT = 3
} CyU3PDmaType_t;

typedef enum CyU3PDmaMode_t {
    CY_U3P_DMA_MODE_BYTE = 0,
    CY_U3P_DMA_MODE_BUFFER = 1
} CyU3PDmaMode_t;

typedef struct CyU3PDmaBuffer_t {
    uint8_t* buffer;
    uint16_t count;
    uint16_t size;
    uint16_t status;
} CyU3PDmaBuffer_t;

typedef enum CyU3PDmaCbType_t {
    CY_U3P_DMA_CB_XFER_CPLT = (1 << 0),
    CY_U3P_DMA_CB_SEND_CPLT = (1 << 1),
    CY_U3P_DMA_CB_RECV_CPLT = (1 << 2),
    CY_U3P_DMA_CB_PROD_EVENT = (1 << 3),
    CY_U3P_DMA_CB_CONS_EVENT = (1 << 4),
    CY_U3P_DMA_CB_ABORTED = (1 << 5),
    CY_U3P_DMA_CB_ERROR = (1 << 6)
} CyU3PDmaCbType_t;

typedef union CyU3PDmaCBInput_t {
    CyU3PDmaBuffer_t buffer_p;
} CyU3PDmaCBInput_t;

typedef struct CyU3PDmaChannel CyU3PDmaChannel;
typedef void (*CyU3PDmaCallback_t)(CyU3PDmaChannel* channel,
                                   CyU3PDmaCbType_t type,
                                   CyU3PDmaCBInput_t* input);

typedef struct CyU3PDmaChannelConfig_t {
    uint16_t size;
    uint16_t count;
    CyU3PDmaSocketId_t prodSckId;
    CyU3PDmaSocketId_t consSckId;
    uint16_t prodAvailCount;
    uint16_t prodHeader;
    uint16_t prodFooter;
    uint16_t consHeader;
    CyU3PDmaMode_t dmaMode;
    uint32_t notification;
    CyU3PDmaCallback_t cb;
} CyU3PDmaChannelConfig_t;

#define FAKE_DMA_BUFFER_CAPACITY 2048u

typedef struct CyU3PDmaChannel {
    uint32_t id;
    CyU3PDmaType_t type;
    CyU3PDmaChannelConfig_t config;
    int created;
    int active;
    int next_ready;
    int get_pending;
    CyU3PDmaBuffer_t next;
    uint8_t storage[FAKE_DMA_BUFFER_CAPACITY];
    uint8_t committed[FAKE_DMA_BUFFER_CAPACITY];
    uint16_t committed_count;
    uint16_t committed_status;
    uint16_t committed_total;
    uint32_t last_xfer_count;
    size_t create_calls;
    size_t set_xfer_calls;
    size_t get_calls;
    size_t commit_calls;
    size_t discard_calls;
    size_t reset_calls;
    size_t destroy_calls;
    uint32_t last_wait_option;
    CyU3PReturnStatus_t get_error;
    CyU3PReturnStatus_t commit_error;
    CyU3PReturnStatus_t discard_error;
    CyU3PReturnStatus_t reset_error;
    CyU3PReturnStatus_t set_xfer_error;
} CyU3PDmaChannel;

CyU3PReturnStatus_t CyU3PDmaChannelCreate(
    CyU3PDmaChannel* handle, CyU3PDmaType_t type,
    CyU3PDmaChannelConfig_t* config);
CyU3PReturnStatus_t CyU3PDmaChannelDestroy(CyU3PDmaChannel* handle);
CyU3PReturnStatus_t CyU3PDmaChannelSetXfer(
    CyU3PDmaChannel* handle, uint32_t count);
CyU3PReturnStatus_t CyU3PDmaChannelReset(CyU3PDmaChannel* handle);
CyU3PReturnStatus_t CyU3PDmaChannelGetBuffer(
    CyU3PDmaChannel* handle, CyU3PDmaBuffer_t* buffer, uint32_t wait_option);
CyU3PReturnStatus_t CyU3PDmaChannelCommitBuffer(
    CyU3PDmaChannel* handle, uint16_t count, uint16_t status);
CyU3PReturnStatus_t CyU3PDmaChannelDiscardBuffer(CyU3PDmaChannel* handle);

void fake_cypress_dma_reset(void);
void fake_cypress_dma_offer(CyU3PDmaChannel* channel,
                            const uint8_t* data, uint16_t count,
                            uint16_t status);
void fake_cypress_dma_fail_create_at(size_t call_index,
                                     CyU3PReturnStatus_t status);
size_t fake_cypress_dma_create_calls(void);

#endif /* METOO_TEST_CY_U3DMA_H_INCLUDED */
