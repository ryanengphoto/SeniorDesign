/**
 * @file host_link.c
 * @brief USB CDC host link (TX via CDC_Transmit_FS, RX ring from CDC callback).
 */
#include "host_link.h"

#include <string.h>

#include "usbd_cdc_if.h"
#include "stm32f4xx_hal.h"

/* App provides this (see app_firmware.c). */
void App_ProcessJsonCommand(const char *json);

static volatile uint8_t s_rx_ring[HOST_LINK_RX_RING_SIZE];
static volatile uint16_t s_rx_head = 0;
static volatile uint16_t s_rx_tail = 0;

static char s_json_buf[256];
static uint16_t s_json_len = 0;

static HostLink_JsonHandler_t s_json_handler = 0;

void HostLink_SetJsonHandler(HostLink_JsonHandler_t handler)
{
  s_json_handler = handler;
}

void HostLink_Init(void)
{
  s_rx_head = 0;
  s_rx_tail = 0;
  s_json_len = 0;
  memset(s_json_buf, 0, sizeof(s_json_buf));
}

void HostLink_RxPush(const uint8_t *data, uint32_t len)
{
  uint32_t i;

  if (data == 0)
  {
    return;
  }

  for (i = 0; i < len; i++)
  {
    uint16_t next = (uint16_t)((s_rx_head + 1U) % HOST_LINK_RX_RING_SIZE);
    if (next == s_rx_tail)
    {
      break; /* drop on overrun */
    }
    s_rx_ring[s_rx_head] = data[i];
    s_rx_head = next;
  }
}

static int HostLink_RxPop(uint8_t *out)
{
  uint16_t tail;
  uint16_t head;

  if (out == 0)
  {
    return 0;
  }

  tail = s_rx_tail;
  head = s_rx_head;
  if (tail == head)
  {
    return 0;
  }

  *out = s_rx_ring[tail];
  s_rx_tail = (uint16_t)((tail + 1U) % HOST_LINK_RX_RING_SIZE);
  return 1;
}

int HostLink_Write(const uint8_t *data, uint16_t len, uint32_t timeout_ms)
{
  uint32_t start;
  uint32_t spins = 0;
  uint8_t st;

  if ((data == 0) || (len == 0U))
  {
    return 0;
  }

  /* No terminal open — skip quietly so the app loop / LED keep running. */
  if (CDC_IsPortOpen() == 0U)
  {
    return 0;
  }

  start = HAL_GetTick();
  do
  {
    st = CDC_Transmit_FS((uint8_t *)data, len);
    if (st == USBD_OK)
    {
      return 1;
    }
    if (st == USBD_FAIL)
    {
      break;
    }
    /* USBD_BUSY: brief wait, but never rely only on HAL_GetTick (USB IRQ can starve it). */
    spins++;
  } while ((spins < 200000U) && ((HAL_GetTick() - start) <= timeout_ms));

  CDC_FlushTxState();
  return 0;
}

void HostLink_PollCommands(void)
{
  uint8_t c;

  while (HostLink_RxPop(&c))
  {
    if (c == '\r')
    {
      continue;
    }
    if (c == '\n')
    {
      if (s_json_len > 0U)
      {
        s_json_buf[s_json_len] = '\0';
        if (s_json_handler != 0)
        {
          s_json_handler(s_json_buf);
        }
        else
        {
          App_ProcessJsonCommand(s_json_buf);
        }
        s_json_len = 0;
      }
      continue;
    }
    if ((s_json_len + 1U) < sizeof(s_json_buf))
    {
      s_json_buf[s_json_len++] = (char)c;
    }
    else
    {
      s_json_len = 0; /* overflow → resync on next newline */
    }
  }
}
