# Citation fix worklist (`pre_final.pdf`)

IEEE style. CiteTools MCP (`format_citation`) works: URLs/DOI paste fine; many datasheet PDFs need a pasted title+org+URL (CiteTools cannot always read PDF metadata).

**Counts:** 123 `CITE` hits → ~72 unique markers. Most already have an Appendix A entry — swap the marker for `[n]`. A few need new appendix rows (start at **[74]**; also **fill empty [16]**).

---

## How to apply

1. Paste **New appendix entries** into Appendix A (fill `[16]`, then append `[74]+`).
2. In the body, replace each `CITE …` with the listed `[n]` (keep surrounding punctuation).
3. `CITE same` → same number as the previous cite on that page (`[17]`).
4. After Word/Google Docs update, re-export PDF and re-check for leftover `CITE`.

---

## Replace map (existing Appendix A)

| Printed p. | Current marker (short) | Use |
| --- | --- | --- |
| 15 | UCF seniordesign/projects.php | **[13]** |
| 15 | ibm.com FPGA | **[14]** |
| 17 | local `usb_20.pdf` path | **[32]** |
| 18 | AMD MicroBlaze | **[15]** |
| 19 | st.com STM32F411CE | **[16]** *(fill empty slot — see new entry below)* |
| 20 | GeeksforGeeks protocols | **[17]** |
| 20 | `CITE same` | **[17]** |
| 21 | SparkFun SPI | **[19]** |
| 21 | Analog UART article | **[20]** |
| 22 | ARM AXI overview | **[21]** |
| 25 | Tauri | **[23]** |
| 25 | Flutter | **[24]** |
| 25 | Electron vs Tauri (DoltHub) | **[25]** |
| 25 | Electron | **[26]** |
| 26 | STM32 VS Code extension | **[27]** |
| 27 | PlatformIO | **[28]** |
| 27 | PlatformIO STM32 | **[29]** |
| 28 | Bourns USB Killer | **[7]** *(or [31] duplicate Bourns kill page)* |
| 29+ | AN0046 | **[30]** |
| 29+ | USB 2.0 Spec | **[32]** |
| 29 | ADuM4160 | **[34]** |
| 29 | ADI CN0419 | **[35]** |
| 29–48 | Bourns USB Kill | **[7]** / **[31]** |
| 30–48 | Bourns TBU-CA | **[36]** |
| 36 | Digilent Basys 3 | **[37]** |
| 36 | Digilent Arty S7 | **[38]** |
| 37 | Digilent Cmod S7 | **[39]** |
| 37 | Digilent Cmod A7 | **[40]** |
| 38 | 1BitSquared iCEBreaker | **[41]** |
| 42 | TUSB2046I | **[9]** *(or [42])* |
| 43 | CY7C65632 | **[43]** |
| 44 | MICROCHIP (USB2514 hub) | **[44]** |
| 44 | Bourns CDSOD323-TxxLC | **[45]** |
| 45 | ESD122 | **[46]** |
| 45 | TPD2E2U06 | **[47]** |
| 46–76 | Bourns 2051 / `CITE Bourns` | **[48]** |
| 49–50 | Bourns MF-NSMF | **[49]** |
| 53 | Omron G6K | **[50]** |
| 53–54 | FSUSB42 | **[51]** |
| 54 | TS3USB221 | **[52]** |
| 54, 90 | Renesas ISL54220 / ISL54220 | **[53]** |
| 55 | Digi-Key 87583-3010RPALF | **[54]** |
| 55 | Same Sky UJ2-AH-4-TH | **[55]** |
| 57 | Kingbright WP154A4AVS/RGB-CA | **[56]** |
| 57 | SunLED XZMECBDDG45S | **[57]** |
| 57 | Würth 150141M173100 | **[58]** |
| 63 | Hak5 USB Rubber Ducky | **[60]** |
| 64 | ScienceDirect USB-based Attacks | **[61]** *(CiteTools confirmed DOI 10.1016/j.cose.2017.08.002)* |
| 65 | AMD UG472 clocking | **[62]** |
| 65 | STM32 RM0383 | **[63]** |
| 91–94 | TUSB2046 | **[9]** / **[42]** |
| 94 | PCBWay odd-layer PCBs | **[33]** |

---

## Needs new appendix rows (CiteTools-generated IEEE)

Paste these (suggested numbers). Verify authors/dates against the source once.

### Fill empty **[16]**
```
[16] STMicroelectronics, “STM32F411CE.” Accessed: Nov. 30, 2026. [Online]. Available: https://www.st.com/en/microcontrollers-microprocessors/stm32f411ce.html
```

### Append
```
[74] Google Gemini, “Desktop GUI tooling discussion.” Accessed: Nov. 30, 2026. [Online]. Available: https://share.gemini.google/sMQYyO03jnVX

[75] Raspberry Pi Ltd, “RP2040 Datasheet,” Raspberry Pi Ltd, Datasheet, 2026. Accessed: Nov. 30, 2026. [Online]. Available: https://datasheets.raspberrypi.com/rp2040/rp2040-datasheet.pdf

[76] IPC, IPC-2221B Generic Standard on Printed Board Design. Bannockburn, IL, USA: IPC. [Online]. Available: https://www.ipc.org/TOC/IPC-2221B.pdf

[77] tinyfpga, “tinyfpga/TinyFPGA-Bootloader: An open source USB bootloader for FPGAs,” GitHub. Accessed: Nov. 30, 2026. [Online]. Available: https://github.com/tinyfpga/TinyFPGA-Bootloader

[78] USB Implementers Forum, “USB Vendor ID List,” May 2020. Accessed: Nov. 30, 2026. [Online]. Available: https://usb.org/sites/default/files/vendor_ids051920_0.pdf

[79] STMicroelectronics, “STM32F401CC.” Accessed: Nov. 30, 2026. [Online]. Available: https://www.st.com/en/microcontrollers-microprocessors/stm32f401cc.html

[80] STMicroelectronics, “STM32F103C8.” Accessed: Nov. 30, 2026. [Online]. Available: https://www.st.com/en/microcontrollers-microprocessors/stm32f103c8.html

[81] Espressif Systems, “ESP32-WROOM-32E / ESP32-WROOM-32UE Datasheet,” Espressif Systems, 2023. Accessed: Nov. 30, 2026. [Online]. Available: https://www.espressif.com/sites/default/files/documentation/esp32-wroom-32e_esp32-wroom-32ue_datasheet_en.pdf

[82] Taiwan Semiconductor, “TS1117B 1A Low Dropout Positive Voltage Regulator.” Accessed: Nov. 30, 2026. [Online]. Available: https://www.taiwansemi.com/products/datasheet/TS1117B_C15.pdf

[83] Texas Instruments, “TPS54531 5-A, 28-V Input, Step-Down SWIFT Converter,” Texas Instruments Datasheet, Dec. 2015. [Online]. Available: https://www.ti.com/lit/ds/symlink/tps54531.pdf

[84] Amphenol FCI, “87520-0010BLF USB Type A Receptacle,” Digi-Key. Accessed: Nov. 30, 2026. [Online]. Available: https://www.digikey.com/en/products/detail/amphenol-cs-fci/87520-0010BLF/1176209

[85] Microchip Technology Inc., “MCP2221A,” Microchip Technology Inc. [Online]. Available: https://ww1.microchip.com/downloads/en/DeviceDoc/20005565C.pdf

[86] Silicon Laboratories, “CP2102N Data Sheet: USBXpress USB to UART Bridge IC,” Silicon Labs. Accessed: Nov. 30, 2026. [Online]. Available: https://www.silabs.com/documents/public/data-sheets/cp2102n-datasheet.pdf

[87] STMicroelectronics, “STM32F411xC/E Arm Cortex-M4 32b MCU+FPU datasheet,” STMicroelectronics. Accessed: Nov. 30, 2026. [Online]. Available: https://www.st.com/resource/en/datasheet/stm32f411re.pdf
```

### New-number replace map

| Printed p. | Marker | New # |
| --- | --- | --- |
| 24 | Gemini share `sMQYyO03jnVX` | **[74]** *(different from existing [22])* |
| 40 | RP2040 | **[75]** |
| 76 | IPC-2221 | **[76]** |
| 101 | TinyFPGA-Bootloader GitHub | **[77]** |
| 130 | usb.org vendor_ids PDF | **[78]** |
| 39 | F401CCU6 | **[79]** |
| 40 | F103C8T6 | **[80]** |
| 40 | WROOM-32E | **[81]** |
| 52 | TS1117B | **[82]** |
| 86, 94 | TPS54531 | **[83]** |
| 55 | Digi-Key 87520-0010BLF | **[84]** |
| 56 | Microchip 20005565C.pdf (MCP2221) | **[85]** |
| 56 | CP2102N datasheet | **[86]** |
| 39 | F411RET6 | **[16]** or **[87]** |
| 92–93 | STM32F411 (schematic narrative) | **[87]** *(or [63] if you mean the ref manual)* |

---

## Manual / unclear (you decide)

| Printed p. | Marker | Action |
| --- | --- | --- |
| 20 | bare `CITE` (FPGA verify difficulty) | Pick a source or delete; no URL in draft |
| 44, 76, 87, 95 | `CITE Senior Design Tips` | Class handout — ask Chan / cite lecture notes; CiteTools cannot invent it |

---

## CiteTools notes

- **Works well:** web pages, DOI articles (ScienceDirect → confirmed [61]).
- **Often needs pasted text:** manufacturer PDFs (TI/Espressif/etc.), Digi-Key pages that block bots, Gemini share links.
- **Style used:** `ieee` (matches Appendix A).
- Appendix already has duplicates (e.g. SPI/UART refs appear twice in the 60s). Optional cleanup later; not required to clear `CITE` markers.
