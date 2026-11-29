# Paste into CubeMX-generated `USB_DEVICE/App/usbd_cdc_if.c`

Do **not** edit `Group19_MCU_Demo`. These patches belong only in the new USB CDC CubeIDE project.

## 1. Includes (USER CODE BEGIN INCLUDE)

```c
#include "host_link.h"
```

## 2. `CDC_Receive_FS` (USER CODE BEGIN 6)

Replace the empty body / keep the SetRxBuffer + ReceivePacket pattern Cube generates, but push bytes first:

```c
static int8_t CDC_Receive_FS(uint8_t* Buf, uint32_t *Len)
{
  /* USER CODE BEGIN 6 */
  if ((Buf != NULL) && (Len != NULL) && (*Len > 0U))
  {
    HostLink_RxPush(Buf, *Len);
  }
  USBD_CDC_SetRxBuffer(&hUsbDeviceFS, &Buf[0]);
  USBD_CDC_ReceivePacket(&hUsbDeviceFS);
  return (USBD_OK);
  /* USER CODE END 6 */
}
```

`CDC_Transmit_FS` can stay as Cube generated it — `host_link.c` already calls it.
