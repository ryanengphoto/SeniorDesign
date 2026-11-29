/**
 * @file host_link.h
 * @brief USB CDC-ACM host transport for the Nucleo USB CDC prototype.
 *
 * Drop this into a CubeMX-generated USB Device CDC project (see ../README.md).
 * Does not replace Group19_MCU_Demo (USART1 + CP2102).
 */
#ifndef HOST_LINK_H
#define HOST_LINK_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HOST_LINK_RX_RING_SIZE 512U

/** Clear RX ring / JSON assembler. Call once after USB init. */
void HostLink_Init(void);

/**
 * Push bytes from CDC_Receive_FS into the RX ring.
 * Safe to call from USB interrupt / CDC callback context.
 */
void HostLink_RxPush(const uint8_t *data, uint32_t len);

/** Non-blocking TX via CDC_Transmit_FS. Returns 1 on accept, 0 on fail/busy. */
int HostLink_Write(const uint8_t *data, uint16_t len, uint32_t timeout_ms);

/** Drain RX ring into newline-delimited JSON command handler. */
void HostLink_PollCommands(void);

/**
 * Optional: set by app so HostLink can parse commands without circular includes.
 * Default built-in calls App_ProcessJsonCommand if linked.
 */
typedef void (*HostLink_JsonHandler_t)(const char *json);
void HostLink_SetJsonHandler(HostLink_JsonHandler_t handler);

#ifdef __cplusplus
}
#endif

#endif /* HOST_LINK_H */
