/**
 * @file app_firmware.h
 * @brief Management-plane app API for the USB CDC Nucleo prototype.
 */
#ifndef APP_FIRMWARE_H
#define APP_FIRMWARE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Call once after MX_GPIO_Init / MX_SPI2_Init / MX_USB_DEVICE_Init.
 * Sends boot banner over CDC when the host has opened the COM port
 * (retries a few times; LD2 still pulses either way).
 */
void App_Init(void);

/** Super-loop body: LED, host RX commands, ~200 ms SPI + telemetry. */
void App_LoopOnce(void);

/** JSON command handler (also used by host_link default). */
void App_ProcessJsonCommand(const char *json);

#ifdef __cplusplus
}
#endif

#endif /* APP_FIRMWARE_H */
