#include "fake_cypress.h"

#include <string.h>

static FakeCypress g_fake;
static uint8_t g_thread_stack[0x1000];

void fake_cypress_reset(void) {
    memset(&g_fake, 0, sizeof(g_fake));
    g_fake.speed = CY_U3P_SUPER_SPEED;
    g_fake.fail_descriptor_at = SIZE_MAX;
    g_fake.fail_endpoint_at = SIZE_MAX;
}

FakeCypress* fake_cypress_state(void) {
    return &g_fake;
}

void fake_cypress_set_ep0_out(const uint8_t* data, size_t size) {
    if (size > sizeof(g_fake.ep0_out) || (size != 0 && data == NULL)) return;
    if (size != 0) memcpy(g_fake.ep0_out, data, size);
    g_fake.ep0_out_size = size;
    g_fake.reported_read_count = (uint16_t)size;
}

CyU3PReturnStatus_t CyU3PUsbStart(void) {
    return g_fake.usb_start_status;
}

CyU3PReturnStatus_t CyU3PUsbStop(void) {
    ++g_fake.usb_stop_calls;
    g_fake.connected = CyFalse;
    return CY_U3P_SUCCESS;
}

void CyU3PUsbRegisterSetupCallback(CyU3PUSBSetupCb_t callback, CyBool_t fast_enum) {
    g_fake.setup_callback = callback;
    g_fake.fast_enum = fast_enum;
}

void CyU3PUsbRegisterEventCallback(CyU3PUSBEventCb_t callback) {
    g_fake.event_callback = callback;
}

void CyU3PUsbRegisterEpEvtCallback(CyU3PUsbEpEvtCb_t callback,
                                   uint32_t event_mask,
                                   uint16_t out_endpoint_mask,
                                   uint16_t in_endpoint_mask) {
    g_fake.endpoint_event_callback = callback;
    g_fake.endpoint_event_mask = event_mask;
    g_fake.out_endpoint_event_mask = out_endpoint_mask;
    g_fake.in_endpoint_event_mask = in_endpoint_mask;
}

CyU3PReturnStatus_t CyU3PUsbSetDesc(CyU3PUSBSetDescType_t type,
                                    uint8_t index,
                                    uint8_t* descriptor) {
    size_t slot;
    if (g_fake.descriptor_count == g_fake.fail_descriptor_at) {
        return g_fake.descriptor_status;
    }
    if (descriptor == NULL) return CY_U3P_ERROR_BAD_ARGUMENT;

    slot = g_fake.descriptor_count;
    for (size_t index2 = 0; index2 < g_fake.descriptor_count; ++index2) {
        if (g_fake.descriptors[index2].type == type &&
            g_fake.descriptors[index2].index == index) {
            slot = index2;
            break;
        }
    }
    if (slot == g_fake.descriptor_count) {
        if (slot >= FAKE_CYPRESS_MAX_DESCRIPTORS) return CY_U3P_ERROR_BAD_ARGUMENT;
        ++g_fake.descriptor_count;
    }
    g_fake.descriptors[slot].type = type;
    g_fake.descriptors[slot].index = index;
    g_fake.descriptors[slot].data = descriptor;
    return CY_U3P_SUCCESS;
}

CyU3PReturnStatus_t CyU3PConnectState(CyBool_t enable, CyBool_t super_speed) {
    (void)super_speed;
    ++g_fake.connect_calls;
    if (g_fake.connect_status != CY_U3P_SUCCESS) return g_fake.connect_status;
    g_fake.connected = enable;
    return CY_U3P_SUCCESS;
}

CyU3PUSBSpeed_t CyU3PUsbGetSpeed(void) {
    return g_fake.speed;
}

CyU3PReturnStatus_t CyU3PSetEpConfig(uint8_t endpoint, CyU3PEpConfig_t* config) {
    const size_t call = g_fake.set_endpoint_calls++;
    if (call == g_fake.fail_endpoint_at) return g_fake.endpoint_status;
    if (config == NULL) return CY_U3P_ERROR_BAD_ARGUMENT;
    g_fake.endpoint_configs[endpoint] = *config;
    return CY_U3P_SUCCESS;
}

void CyU3PUsbFlushEp(uint8_t endpoint) {
    (void)endpoint;
    ++g_fake.flush_count;
}

void CyU3PUsbResetEp(uint8_t endpoint) {
    (void)endpoint;
    ++g_fake.reset_endpoint_count;
}

void CyU3PUsbStall(uint8_t endpoint, CyBool_t stall, CyBool_t toggle_reset) {
    (void)endpoint;
    (void)stall;
    (void)toggle_reset;
}

CyU3PReturnStatus_t CyU3PUsbGetEP0Data(uint16_t count,
                                       uint8_t* buffer,
                                       uint16_t* read_count) {
    size_t available;
    ++g_fake.get_ep0_calls;
    if (read_count != NULL) *read_count = 0;
    if (g_fake.get_ep0_status != CY_U3P_SUCCESS) return g_fake.get_ep0_status;
    if ((count != 0 && buffer == NULL) || count > g_fake.ep0_out_size) {
        return CY_U3P_ERROR_BAD_ARGUMENT;
    }
    available = g_fake.ep0_out_size;
    if (count != 0) memcpy(buffer, g_fake.ep0_out, count);
    if (read_count != NULL) {
        *read_count = g_fake.reported_read_count <= available
                          ? g_fake.reported_read_count : (uint16_t)available;
    }
    return CY_U3P_SUCCESS;
}

CyU3PReturnStatus_t CyU3PUsbSendEP0Data(uint16_t count, uint8_t* buffer) {
    ++g_fake.send_ep0_calls;
    if (g_fake.send_ep0_status != CY_U3P_SUCCESS) return g_fake.send_ep0_status;
    if ((count != 0 && buffer == NULL) || count > sizeof(g_fake.ep0_in)) {
        return CY_U3P_ERROR_BAD_ARGUMENT;
    }
    if (count != 0) memcpy(g_fake.ep0_in, buffer, count);
    g_fake.ep0_in_size = count;
    return CY_U3P_SUCCESS;
}

CyU3PReturnStatus_t CyU3PDeviceInit(const CyU3PSysClockConfig_t* config) {
    (void)config;
    ++g_fake.device_init_calls;
    return CY_U3P_SUCCESS;
}

CyU3PReturnStatus_t CyU3PDeviceCacheControl(CyBool_t instruction,
                                            CyBool_t data,
                                            CyBool_t dma) {
    (void)instruction;
    (void)data;
    (void)dma;
    return CY_U3P_SUCCESS;
}

CyU3PReturnStatus_t CyU3PDeviceConfigureIOMatrix(
    const CyU3PIoMatrixConfig_t* config) {
    ++g_fake.io_matrix_calls;
    if (config == NULL) return CY_U3P_ERROR_BAD_ARGUMENT;
    g_fake.last_io_is_dq32 = config->isDQ32Bit;
    return CY_U3P_SUCCESS;
}

void* CyU3PMemAlloc(size_t size) {
    return size <= sizeof(g_thread_stack) ? g_thread_stack : NULL;
}

uint32_t CyU3PThreadCreate(CyU3PThread* thread,
                           const char* name,
                           CyU3PThreadEntry_t entry,
                           uint32_t input,
                           void* stack,
                           uint32_t stack_size,
                           uint32_t priority,
                           uint32_t preemption_threshold,
                           uint32_t time_slice,
                           uint32_t auto_start) {
    (void)thread;
    (void)name;
    (void)entry;
    (void)input;
    (void)stack;
    (void)stack_size;
    (void)priority;
    (void)preemption_threshold;
    (void)time_slice;
    (void)auto_start;
    ++g_fake.thread_create_calls;
    return CY_U3P_SUCCESS;
}

void CyU3PThreadSleep(uint32_t milliseconds) {
    (void)milliseconds;
}

uint32_t CyU3PGetTime(void) {
    return g_fake.now_ticks;
}

void CyU3PKernelEntry(void) {
    ++g_fake.kernel_entry_calls;
}
