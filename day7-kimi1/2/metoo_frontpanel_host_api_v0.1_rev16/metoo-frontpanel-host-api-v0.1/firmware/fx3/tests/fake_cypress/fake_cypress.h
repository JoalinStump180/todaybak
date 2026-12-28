#ifndef METOO_TEST_FAKE_CYPRESS_H_INCLUDED
#define METOO_TEST_FAKE_CYPRESS_H_INCLUDED

#include <stddef.h>
#include <stdint.h>

#include "cyu3os.h"
#include "cyu3system.h"
#include "cyu3usb.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FAKE_CYPRESS_MAX_DESCRIPTORS 16u
#define FAKE_CYPRESS_EP0_CAPACITY    64u

typedef struct FakeCypressDescriptor {
    CyU3PUSBSetDescType_t type;
    uint8_t index;
    const uint8_t* data;
} FakeCypressDescriptor;

typedef struct FakeCypress {
    CyU3PUSBSetupCb_t setup_callback;
    CyU3PUSBEventCb_t event_callback;
    CyU3PUsbEpEvtCb_t endpoint_event_callback;
    uint32_t endpoint_event_mask;
    uint16_t out_endpoint_event_mask;
    uint16_t in_endpoint_event_mask;
    CyBool_t fast_enum;
    FakeCypressDescriptor descriptors[FAKE_CYPRESS_MAX_DESCRIPTORS];
    size_t descriptor_count;
    CyU3PReturnStatus_t usb_start_status;
    CyU3PReturnStatus_t connect_status;
    size_t fail_descriptor_at;
    CyU3PReturnStatus_t descriptor_status;
    size_t fail_endpoint_at;
    CyU3PReturnStatus_t endpoint_status;
    size_t set_endpoint_calls;
    CyU3PUSBSpeed_t speed;
    CyU3PEpConfig_t endpoint_configs[256];
    size_t flush_count;
    size_t reset_endpoint_count;
    CyBool_t connected;
    size_t connect_calls;
    size_t usb_stop_calls;

    uint8_t ep0_out[FAKE_CYPRESS_EP0_CAPACITY];
    size_t ep0_out_size;
    uint16_t reported_read_count;
    CyU3PReturnStatus_t get_ep0_status;
    uint8_t ep0_in[FAKE_CYPRESS_EP0_CAPACITY];
    size_t ep0_in_size;
    CyU3PReturnStatus_t send_ep0_status;
    size_t get_ep0_calls;
    size_t send_ep0_calls;

    size_t device_init_calls;
    size_t io_matrix_calls;
    size_t thread_create_calls;
    size_t kernel_entry_calls;
    CyBool_t last_io_is_dq32;
    uint32_t now_ticks;
} FakeCypress;

void fake_cypress_reset(void);
FakeCypress* fake_cypress_state(void);
void fake_cypress_set_ep0_out(const uint8_t* data, size_t size);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* METOO_TEST_FAKE_CYPRESS_H_INCLUDED */
