#include "cyu3dma.h"

#include <string.h>

typedef struct FakeDmaControl {
    size_t create_calls;
    size_t fail_create_at;
    CyU3PReturnStatus_t create_error;
} FakeDmaControl;

static FakeDmaControl g_fake_dma;

void fake_cypress_dma_reset(void) {
    memset(&g_fake_dma, 0, sizeof(g_fake_dma));
    g_fake_dma.fail_create_at = SIZE_MAX;
    g_fake_dma.create_error = CY_U3P_ERROR_FAILURE;
}

void fake_cypress_dma_offer(CyU3PDmaChannel* channel,
                            const uint8_t* data, uint16_t count,
                            uint16_t status) {
    if (channel == NULL || (count != 0u && data == NULL) ||
        !channel->created || count > FAKE_DMA_BUFFER_CAPACITY ||
        channel->config.size > FAKE_DMA_BUFFER_CAPACITY) return;
    if (count != 0u) memcpy(channel->storage, data, count);
    channel->next.buffer = channel->storage;
    channel->next.count = count;
    channel->next.size = channel->config.size;
    channel->next.status = status;
    channel->next_ready = 1;
    if ((channel->config.notification & CY_U3P_DMA_CB_PROD_EVENT) != 0u &&
        channel->config.cb != NULL) {
        CyU3PDmaCBInput_t input;
        input.buffer_p = channel->next;
        channel->config.cb(channel, CY_U3P_DMA_CB_PROD_EVENT, &input);
    }
}

void fake_cypress_dma_fail_create_at(size_t call_index,
                                     CyU3PReturnStatus_t status) {
    g_fake_dma.fail_create_at = call_index;
    g_fake_dma.create_error = status;
}

size_t fake_cypress_dma_create_calls(void) {
    return g_fake_dma.create_calls;
}

CyU3PReturnStatus_t CyU3PDmaChannelCreate(
    CyU3PDmaChannel* handle, CyU3PDmaType_t type,
    CyU3PDmaChannelConfig_t* config) {
    const size_t call = g_fake_dma.create_calls++;
    if (handle == NULL || config == NULL) return CY_U3P_ERROR_BAD_ARGUMENT;
    ++handle->create_calls;
    if (call == g_fake_dma.fail_create_at) return g_fake_dma.create_error;
    if (config->size > FAKE_DMA_BUFFER_CAPACITY || config->count == 0u)
        return CY_U3P_ERROR_BAD_ARGUMENT;
    memset(&handle->next, 0, sizeof(handle->next));
    handle->type = type;
    handle->config = *config;
    handle->id = (uint32_t)call + 1u;
    handle->created = 1;
    handle->active = 0;
    handle->next_ready = 0;
    handle->get_pending = 0;
    handle->committed_count = 0;
    handle->committed_status = 0;
    handle->committed_total = 0;
    return CY_U3P_SUCCESS;
}

CyU3PReturnStatus_t CyU3PDmaChannelDestroy(CyU3PDmaChannel* handle) {
    if (handle == NULL) return CY_U3P_ERROR_BAD_ARGUMENT;
    ++handle->destroy_calls;
    if (!handle->created) return CY_U3P_ERROR_FAILURE;
    handle->created = 0;
    handle->active = 0;
    handle->next_ready = 0;
    handle->get_pending = 0;
    return CY_U3P_SUCCESS;
}

CyU3PReturnStatus_t CyU3PDmaChannelSetXfer(
    CyU3PDmaChannel* handle, uint32_t count) {
    if (handle == NULL) return CY_U3P_ERROR_BAD_ARGUMENT;
    ++handle->set_xfer_calls;
    handle->last_xfer_count = count;
    if (!handle->created) return CY_U3P_ERROR_FAILURE;
    if (handle->set_xfer_error != CY_U3P_SUCCESS)
        return handle->set_xfer_error;
    handle->active = 1;
    return CY_U3P_SUCCESS;
}

CyU3PReturnStatus_t CyU3PDmaChannelReset(CyU3PDmaChannel* handle) {
    if (handle == NULL) return CY_U3P_ERROR_BAD_ARGUMENT;
    ++handle->reset_calls;
    if (!handle->created) return CY_U3P_ERROR_FAILURE;
    if (handle->reset_error != CY_U3P_SUCCESS)
        return handle->reset_error;
    handle->active = 0;
    handle->next_ready = 0;
    handle->get_pending = 0;
    return CY_U3P_SUCCESS;
}

CyU3PReturnStatus_t CyU3PDmaChannelGetBuffer(
    CyU3PDmaChannel* handle, CyU3PDmaBuffer_t* buffer, uint32_t wait_option) {
    if (handle == NULL || buffer == NULL) return CY_U3P_ERROR_BAD_ARGUMENT;
    ++handle->get_calls;
    handle->last_wait_option = wait_option;
    if (!handle->created || !handle->active) return CY_U3P_ERROR_FAILURE;
    if (handle->get_error != CY_U3P_SUCCESS) return handle->get_error;
    if (handle->get_pending) return CY_U3P_ERROR_FAILURE;
    if (!handle->next_ready && handle->type != CY_U3P_DMA_TYPE_MANUAL_OUT)
        return CY_U3P_ERROR_TIMEOUT;

    buffer->buffer = handle->storage;
    buffer->count = handle->next_ready ? handle->next.count : 0u;
    buffer->size = handle->next_ready && handle->next.size != 0u
        ? handle->next.size : handle->config.size;
    buffer->status = handle->next_ready ? handle->next.status : 0u;
    handle->get_pending = 1;
    return CY_U3P_SUCCESS;
}

CyU3PReturnStatus_t CyU3PDmaChannelCommitBuffer(
    CyU3PDmaChannel* handle, uint16_t count, uint16_t status) {
    uint16_t size;
    if (handle == NULL) return CY_U3P_ERROR_BAD_ARGUMENT;
    ++handle->commit_calls;
    if (!handle->created || !handle->active || !handle->get_pending)
        return CY_U3P_ERROR_FAILURE;
    size = handle->next_ready && handle->next.size != 0u
        ? handle->next.size : handle->config.size;
    if (count > size || (size_t)handle->committed_total + count >
                            sizeof(handle->committed))
        return CY_U3P_ERROR_BAD_ARGUMENT;
    if (handle->commit_error != CY_U3P_SUCCESS)
        return handle->commit_error;
    if (count != 0u)
        memcpy(handle->committed + handle->committed_total,
               handle->storage, count);
    handle->committed_total = (uint16_t)(handle->committed_total + count);
    handle->committed_count = count;
    handle->committed_status = status;
    handle->next_ready = 0;
    handle->get_pending = 0;
    return CY_U3P_SUCCESS;
}

CyU3PReturnStatus_t CyU3PDmaChannelDiscardBuffer(CyU3PDmaChannel* handle) {
    if (handle == NULL) return CY_U3P_ERROR_BAD_ARGUMENT;
    ++handle->discard_calls;
    if (!handle->created || !handle->active || !handle->get_pending)
        return CY_U3P_ERROR_FAILURE;
    if (handle->discard_error != CY_U3P_SUCCESS)
        return handle->discard_error;
    handle->next_ready = 0;
    handle->get_pending = 0;
    return CY_U3P_SUCCESS;
}
