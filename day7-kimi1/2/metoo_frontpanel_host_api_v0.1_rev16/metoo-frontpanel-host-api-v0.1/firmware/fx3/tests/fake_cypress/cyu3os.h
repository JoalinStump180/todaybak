#ifndef METOO_TEST_CY_U3OS_H_INCLUDED
#define METOO_TEST_CY_U3OS_H_INCLUDED

#include <stddef.h>
#include <stdint.h>

#include "cyu3error.h"
#include "cyu3types.h"
#include "cyu3system.h"

#define CYU3P_NO_TIME_SLICE 0u
#define CYU3P_AUTO_START    1u
#define CYU3P_NO_WAIT       0u

typedef struct CyU3PThread {
    uint32_t unused;
} CyU3PThread;

typedef void (*CyU3PThreadEntry_t)(uint32_t input);

void* CyU3PMemAlloc(size_t size);
uint32_t CyU3PThreadCreate(CyU3PThread* thread,
                           const char* name,
                           CyU3PThreadEntry_t entry,
                           uint32_t input,
                           void* stack,
                           uint32_t stack_size,
                           uint32_t priority,
                           uint32_t preemption_threshold,
                           uint32_t time_slice,
                           uint32_t auto_start);
void CyU3PThreadSleep(uint32_t milliseconds);
uint32_t CyU3PGetTime(void);
void CyU3PKernelEntry(void);

#endif /* METOO_TEST_CY_U3OS_H_INCLUDED */
