# Nucleo USB CDC prototype (no CP2102)

**New** CubeIDE bring-up path: STM32 **USB OTG FS CDC-ACM** on **PA11/PA12** instead of USART1 → CP2102.

| Tree | Host link | Status |
| --- | --- | --- |
| `../Group19_MCU_Demo/` | USART1 + CP2102 | **Untouched** — keep using for current bench |
| `Group19_MCU_USB_CDC_Proto/` | USB Device CDC | **Integrated** — Cube-generated project + CDC stack + app in-tree |

JSON protocol is the same as the UART demo. Boot banner: `{"mcu":"usb_cdc_proto1"}`.

**Note:** CubeMX was generated with USB peripheral only (no Middleware CDC). The `USB_DEVICE/` + `Middlewares/ST/STM32_USB_Device_Library/` trees were added manually so you can Build/Run without regenerating. Prefer **not** re-running full Cube codegen over this folder unless you merge carefully.

NUCLEO-F411RE has **no** user USB socket for the F411. You wire a **USB female breakout** to Morpho **PA11/PA12**. That is **not** the FPGA tap breakout in `wiring.md` (D+/D− → Cmod).

---

## Hardware: USB breakout ↔ Nucleo

Power the Nucleo from the **ST-LINK** Mini-USB as usual. Plug a second cable from the PC into the **USB breakout**.

| USB breakout pad | Nucleo signal | Morpho header (NUCLEO-F411RE) | Notes |
| --- | --- | --- | --- |
| **D+** | **PA12** (USB_DP) | **CN10 pin 12** | Keep wire short |
| **D−** | **PA11** (USB_DM) | **CN10 pin 14** | Twisted with D+ if possible |
| **GND** | **GND** | **CN10 pin 20** (or any Nucleo GND) | Required |
| **VBUS / 5V** | — | **Do not connect** | PC powers the cable; Nucleo stays on ST-LINK |
| **ID** | — | leave open | Device mode only |

```
  PC ──USB──► Nucleo ST-LINK (power + SWD)          ← keep this
  PC ──USB──► [USB-A/C female breakout]
                    D+ ────────► PA12  CN10-12
                    D− ────────► PA11  CN10-14
                    GND ───────► GND   CN10-20
                    VBUS  ✗ leave disconnected from Nucleo

  (optional, same as UART demo)
  Nucleo SPI2 PB12–15 ──► Cmod PIO43 / 40 / 42 / 41
```

**CN10** is the Morpho strip on the **right** edge of the board (USB connector at top). Confirm against the Nucleo pinout card / UM1724 if your silkscreen numbering looks different.

**Do not** use the CP2102 for this prototype. **Do not** leave USART1 jumpers on PA9/PA10 if they share a noisy ground with the USB breakout.

USB FS wants short D+/D− jumpers (ideally ≤ ~10 cm). Long Dupont wires often fail enumeration.

SPI (unchanged from UART demo) if you want live FPGA telemetry:

| Nucleo | Morpho | Cmod |
| --- | --- | --- |
| PB13 SCK | CN10-30 | PIO40 |
| PB15 MOSI | CN10-26 | PIO41 |
| PB14 MISO | CN10-28 | PIO42 |
| PB12 CS | CN10-16 | PIO43 |
| GND | any | GND |

---

## CubeMX / CubeIDE setup (required)

Create a **new** project; do not regenerate over `Group19_MCU_Demo`.

1. **File → New → STM32 Project** → board **NUCLEO-F411RE** (or MCU STM32F411RETx).
2. Project name e.g. `Group19_MCU_USB_CDC` (store under `CubeIDEProject/` or elsewhere — leave `Group19_MCU_Demo` alone).
3. Open **.ioc** / CubeMX view.

### Clocks (critical)

USB needs **48 MHz**.

- Use HSI + PLL (or HSE if you prefer).
- Example that matches the UART demo SYSCLK but fixes USB:
  - HSI 16 MHz, PLLM=16, PLLN=336, PLLP=DIV4 → **SYSCLK 84 MHz**
  - **PLLQ = 7** → USB = 336/7 = **48 MHz**
- In Clock Configuration, confirm **48 MHz** on the USB / PLLQ path (Cube shows a red error if wrong).

The old UART demo used PLLQ=4 (84 MHz on that net) — that is **invalid** for USB Device.

### Peripherals

| IP | Setting |
| --- | --- |
| **USB_OTG_FS** | Mode = **Device_Only**. Pins **PA11** / **PA12**. Leave VBUS sensing **disabled** (no PA9 VBUS). |
| **USB_DEVICE** Middleware | Class = **Communication Device Class (Virtual Port Com)** |
| **SPI2** | Full-Duplex Master, Mode 0 (CPOL low, CPHA 1-edge), soft NSS, 8-bit. Pins PB13/14/15. Prescaler ~32 for ~1 MHz bring-up. |
| **GPIO** | **PB12** output, default **high** (SPI CS). Label `SPI_CS`. **PA5** output = LD2. |
| **USART1** | **Disabled** (not used). |
| **SYS** | Serial Wire, TIM for timebase as Cube defaults. |
| **NVIC** | Leave USB OTG FS interrupts enabled (Cube default for Device). |

### Generate code

- Project Manager → Toolchain = STM32CubeIDE → **GENERATE CODE**.

### Add this repo’s USER_CODE

Copy these files into the new project’s `Core/Src` / `Core/Inc` (or add a `USER_CODE` source folder in Project Properties → C/C++ General → Paths and Symbols / Source Location):

| File | Destination |
| --- | --- |
| `USER_CODE/host_link.c` | compile in project |
| `USER_CODE/host_link.h` | include path |
| `USER_CODE/app_firmware.c` | compile in project |
| `USER_CODE/app_firmware.h` | include path |

Then apply:

- `USER_CODE/CUBE_PASTE_usbd_cdc_if.c.md` → `USB_DEVICE/App/usbd_cdc_if.c`
- `USER_CODE/CUBE_PASTE_main.c.md` → `Core/Src/main.c`

Ensure `main.h` has `LD2_*` and `SPI_CS_*` as in the paste notes.

### Optional CDC-only smoke (no FPGA)

Add preprocessor define `APP_MOCK_NO_SPI=1` (Project → Properties → C/C++ Build → Settings → MCU GCC Compiler → Preprocessor). Telemetry stays all `DISCONNECTED` / zeros; LD2 still blinks; boot JSON still appears.

---

## Flash & test

1. Wire USB breakout D+/D−/GND as above; plug ST-LINK USB and breakout USB into the PC.
2. Build + Run/Debug from CubeIDE (ST-LINK).
3. LD2 should pulse ~every 200 ms (alive).
4. Windows Device Manager → Ports: new **USB Serial Device** / ST CDC COM (not the ST-LINK VCP, not CP2102).
5. Open that COM (baud ignored for CDC; 115200 is fine):

```powershell
py -3 -m serial.tools.miniterm COMx 115200
```

Expect:

```text
{"mcu":"usb_cdc_proto1"}
{"timestamp_ms":...,"ports":[...]}
```

repeating ~5 Hz.

6. With SPI wired and live bitstream (`make -C FPGA build ENABLE_SELFSTIM=0` + `prog`), port cards should match the UART demo.
7. GUI: pick the **CDC** COM port (same JSON). Leave CP2102 unplugged.

### If it does not enumerate

- Check D+/D− not swapped; GND common; VBUS **not** tied to Nucleo 5V.
- Shorten D+/D− jumpers.
- Confirm Clock Configuration shows **48 MHz** USB.
- Confirm `MX_USB_DEVICE_Init()` runs before `App_Init()`.
- Try another USB port / cable; avoid unpowered hubs.

### Switching back to UART demo

Flash `Group19_MCU_Demo` again over ST-LINK, reconnect CP2102 to PA9/PA10, disconnect the USB breakout from PA11/PA12 (or leave it unplugged from the PC).
