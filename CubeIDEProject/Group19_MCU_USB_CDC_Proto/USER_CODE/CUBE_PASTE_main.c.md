# Paste into CubeMX-generated `Core/Src/main.c`

Keep Cube’s generated `MX_*` init / clock / Error_Handler. Only add USER sections below.

## Includes (USER CODE BEGIN Includes)

```c
#include "app_firmware.h"
#include "usb_device.h"
```

(`usb_device.h` is usually already pulled if Cube put `MX_USB_DEVICE_Init` in main; add it if the compiler complains.)

## After peripheral init (USER CODE BEGIN 2)

Typical order after Cube codegen:

```c
  MX_GPIO_Init();
  MX_SPI2_Init();
  MX_USB_DEVICE_Init();
  /* USER CODE BEGIN 2 */
  App_Init();
  /* USER CODE END 2 */
```

**Do not** call `MX_USART1_UART_Init` in this project (USART1 should be disabled in `.ioc`).

## Super-loop (USER CODE BEGIN WHILE)

```c
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    App_LoopOnce();
  /* USER CODE END WHILE */

  /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
```

## `main.h` pins

Ensure Cube defined (names may match the UART demo):

- `LD2_Pin` / `LD2_GPIO_Port` → **PA5**
- `SPI_CS_Pin` / `SPI_CS_GPIO_Port` → **PB12** (GPIO output, idle high)

SPI2: **PB13** SCK, **PB14** MISO, **PB15** MOSI (same as `Group19_MCU_Demo`).
