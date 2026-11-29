# FPGA RTL & Fabric Requirements Specification
**Project:** Hardware-Isolated USB Security Gateway  
**Target Device:** Xilinx Spartan-7 XC7S25-CSGA225 (Digilent Cmod S7-25)  
**Document Version:** 1.3  
**Target Toolchain:** AMD/Xilinx Vivado ML Standard (project historically 2017.4 → 2018.2; newer OK if compatible)  
**Primary Language:** SystemVerilog / Verilog-2001  

**Related docs (read with this file):**
- Product context / engineering specs: [`Docs/d_c_txt.md`](d_c_txt.md)
- Requirements: [`Docs/init_specs.md`](init_specs.md)
- Carrier PCB / pin roles: [`Docs/Board_slop.md`](Board_slop.md)
- MCU firmware (SPI master + UART GUI): [`Docs/firmwmare_slop.md`](firmwmare_slop.md)
- Fabric block diagram: [`Docs/BlockDiagrams/Rendered/fabric_bd.jpg`](BlockDiagrams/Rendered/fabric_bd.jpg)
- Agent workflow: [`FPGA/AGENTS.md`](../FPGA/AGENTS.md)

---

## 1. System Overview

The FPGA fabric is a **4-channel parallel USB packet sniffer and isolation controller**, not the USB hub itself. Downstream D+/D− are tapped into the FPGA **in parallel** with the hub IC so the inspection path does not extend the USB critical path (target added latency ≤ 1 ns; in-line FPGA placement is a stretch goal — see [`Docs/d_c_txt.md`](d_c_txt.md)).

On each clock, per-port sniffers inspect traffic, update **stateful status registers**, and can assert **kill** lines to the board analog switches / eFuses. The fabric is an **SPI slave**; the MCU is master and reads/writes the register file for telemetry and policy.

### RTL hierarchy (matches Vivado sources under `FPGA/senior_design.srcs/`)

| Module | Role |
| --- | --- |
| `main_wrapper` | Top: clocking, sniffer wrapper, register file, SPI slave |
| Packet sniffer wrapper | Instantiates **identical** `sniffer_block` × 4; aggregates threat/kill/status into the register file every cycle |
| `sniffer_block` | Per-port PHY/demod, framing, enum DPI, HID timing filter, policy mux, local kill request |
| `enumeration_analysis` | EP0 descriptor walk; HID/MSC counts; suspicious-enum pulses |
| `hid_timing_filter` | Post-approve key-down Δt + cooldown window |
| `isolation_controller` | Sticky kill + threat latch until MCU clear/approve |
| `register_file` | Stateful status + control visible to the MCU over SPI |
| SPI slave | Mode 0 slave; serves MCU read/write transactions |

**Default policy:** HID-allowed. On HID interface detect, fabric **auto-quarantines** (opens mux, threat `0x3` HID hold) until MCU/GUI **Approve** (`Pn_CONTROL[5]`). Storage-only is SPI opt-in (`Pn_CONTROL[2:0]=1`) and kills HID as `UNAUTHORIZED_HID` (`0x1`). Keystroke injection after approve trips `KEYSTROKE_BURST` (`0x2`) / cooldown (`0x3`).

### Primary operational domains
* **Clock management:** From the Cmod S7 12 MHz oscillator; **48 MHz** is the sniffer oversampling clock (USB FS 4×).
* **4× parallel sniff channels:** One `sniffer_block` per physical port.
* **Central register file:** Status flags, descriptors, policy; updated each cycle from sniffers.
* **SPI slave:** Management bus to the STM32 MCU.

### Fabric-relevant engineering bounds (from `d_c_txt.md`)

| Spec | Requirement |
| --- | --- |
| Sniffer clock | 48 MHz |
| FPGA area | > 8,000 LUTs available (use XC7S25 headroom; keep congestion low) |
| USB shutoff latency | ≤ 1 µs upper bound, ≤ 100 ns target |
| Critical-path added latency | ≤ 1 ns (parallel tap) |
| HID packets to host during quarantine | 0 (after kill) |
| Post-quarantine attack leakage | ≤ 1 packet |
| Device enumeration capture window | ≤ 5 ms intent for descriptor-side checks |

Agents changing RTL must keep threat codes and the SPI register map aligned with this document and `GUI/backend/src/protocol.py` when present.

---

## 2. Resource Budget & Utilization Targets

The architecture fits within the Spartan-7 XC7S25 envelope with low routing congestion. Spec floor is **> 8,000 LUTs** available on-device; estimated usage below stays well under that.

| Silicon Resource | Available on XC7S25 | Allocated per Port (x4) | Common Logic | Total Estimated | Target Utilization |
|---|---|---|---|---|---|
| **Logic Cells / LUTs** | 14,600 LUTs | ~600 LUTs (2,400 total) | ~800 LUTs | ~3,200 LUTs | **< 25%** |
| **Flip-Flops (FFs)** | 29,200 FFs | ~750 FFs (3,000 total) | ~900 FFs | ~3,900 FFs | **< 15%** |
| **Block RAM (BRAM)** | 45 Blocks (1,620 Kb) | 0 Blocks | 2–4 Blocks (FIFOs) | 4 Blocks | **< 10%** |
| **DSP Slices** | 80 Slices | 0 Slices | 0 Slices | 0 Slices | **0%** |
| **Clock Tiles (MMCM)** | 3 Tiles | — | 1 MMCM Tile | 1 Tile | **33%** |
| **User I/O Pins** | 32 (Cmod S7 headers) | 4 pins (16 total) | 7 pins | 23 Pins | **71.8%** |

---

## 3. Clocking & Domain Strategy

The design uses three internal clock domains derived from a single `MMCME2_BASE` primitive:

* **`CLK_100M` (100.0 MHz):** System core clock driving the SPI Slave, internal register file, and host communications.
* **`CLK_48M` (48.0 MHz):** Soft RX clock. Full-Speed uses 4× oversample; Low-Speed uses 32×. `usb_sie_rx.is_ls` (from `usb_line_attach`) selects bit timing and J/K polarity. Kills are muted until `speed_valid`.
* **`CLK_12M` (12.0 MHz):** Board reference / MMCM input (Cmod S7); not the LS bit clock.

### Clock Domain Crossing (CDC) Rules
* Status and threat flags crossing from 48 MHz to 100 MHz pass through 2-stage flip-flop synchronizers with `ASYNC_REG = "TRUE"` attributes.
* Multi-byte words (such as VID, PID, and Device Class) are written to shadow registers and latched via a single-bit toggle handshake before the 100 MHz domain reads them.
* Static configuration bits crossing from 100 MHz to 48 MHz use standard 2-stage synchronizers.

---

## 4. Module-Level Functional Specifications

### 4.1. USB Receiver & Line Demodulator (`usb_rx_phy.sv`)
* Samples single-ended D+ and D- lines at 48.0 MHz.
* Decodes Single-Ended Zero (SE0), J-State, and K-State to detect End-of-Packet (EOP) and Bus Reset conditions.
* Converts NRZI line encoding to standard binary.
* Strips stuffed zero bits following runs of six consecutive ones.
* `BIT_STUFF_ERROR` (`0x6`) is reserved. `usb_sie_rx` records stuff history but does not export a fault yet, so the sniffer does not latch `0x6`.

### 4.2. Packet Framing & CRC Validation (`usb_packet_checker.sv`)
* Locks onto the 8-bit USB SYNC field (`0x80`).
* Validates the 8-bit PID field by ensuring the upper 4 bits are the exact bitwise inverse of the lower 4 bits.
* Computes running CRC-5 checks on token address/endpoint fields using the polynomial $G(X) = X^5 + X^2 + 1$.
* Computes running CRC-16 checks on data packet payloads using the polynomial $G(X) = X^{16} + X^{15} + X^2 + 1$.

### 4.3. Enumeration analysis / DPI (`enumeration_analysis.sv`)
* Monitors Endpoint 0 control transfers and intercepts `GET_DESCRIPTOR` setup transactions.
* Parses Device Descriptors to extract `idVendor`, `idProduct`, and `bDeviceClass`.
* Walks **all** Interface Descriptors for `bInterfaceClass` / SubClass / Protocol; counts HID and MSC interfaces.
* Suspicious-enum kills (threat `0x4`, detail in `Pn_THREAT_DETAIL`):
  * `wTotalLength > 512` or host wLength > 512 → detail `0x1`
  * Composite HID + MSC → detail `0x2`
  * Rapid bus-reset / re-enumeration storm (≥3 resets in 100 ms) → detail `0x4`
  * More than one HID interface → detail `0x3` only (telemetry); **not** a kill — normal keyboards often expose boot + consumer HID
* Storage-only policy: **any** HID interface after config walk → `UNAUTHORIZED_HID` (`0x1`), even if HID is not the first interface (e.g. vendor-then-HID). HID+MSC still takes suspicious `0x4` (composite) with higher mux priority.
* HID-allowed policy: any HID → sticky HID hold (`0x3`) until operator Approve.
* Bus reset clears enum latches / `attached` (and therefore sticky `approved`) so a new device starts clean.
* `clear_fault` alone releases kill; HID-hold and suspicious-enum stickies **re-arm** until Approve (HID) or bus reset (suspicious).

### 4.4. HID Keystroke Timing Filter (`hid_timing_filter.sv`)
* Armed after operator **Approve** on an HID-allowed port.
* Detects boot-keyboard **key-downs** (new nonzero keycodes in 8-byte IN reports on endp ≠ 0), not raw packet rate.
* Arms report capture on `pkt_start` when the latched `endp` (from the prior token’s `pkt_end`) is nonzero; confirms DATA PID at `pkt_end` (frontend updates `pid`/`endp` at packet end, not start).
* Flags `KEYSTROKE_BURST` (`0x2`) if consecutive key-downs arrive faster than the human bound (**50 chars/s** → $\Delta t < 20\text{ ms}$) for $>3$ reports.
* Enforces a 2.0-second post-enumeration cooldown: any key-down in-window → `COOLDOWN_BURST` (`0x3`) and **isolate** (parallel-tap fabric cannot drop packets in-line).
* Pre-approve HID traffic is blocked by the HID-hold quarantine (also coded `0x3`).

### 4.5. Fast-Path Isolation Controller (`isolation_controller.sv`)
* Routes threat trigger signals with minimal logic to the physical control pins (MUX enable / eFuse enable).
* Meets system shutoff targets: **≤ 100 ns** preferred, **≤ 1 µs** hard upper bound; board analog switch turn-off budget **≤ 120 ns** ([`Docs/d_c_txt.md`](d_c_txt.md)).
* Latches the isolation state in hardware until cleared by MCU `clear_fault` or **Approve** (Approve also sets sticky `approved` in the sniffer).

---

## 5. SPI Slave Register Map

The FPGA implements a 16-bit **SPI slave** (MCU master) operating up to 25 MHz (Mode 0: CPOL=0, CPHA=0, MSB first). Register contents are kept **stateful** as sniffers update them each cycle.

* **Write Frame:** Bit 15 = 1, Bits 14:8 = 7-bit Address, Bits 7:0 = 8-bit Data
* **Read Frame:** Bit 15 = 0, Bits 14:8 = 7-bit Address, Bits 7:0 = Dummy Byte (Data returned on next byte)

| Address (Hex) | Register Name | Access | Reset | Description / Bit Definitions |
|:---:|---|:---:|:---:|---|
| `0x00` | `SYS_STATUS` | RO | `0x00` | `[7:4]` Global Error Code, `[3:0]` Per-port kill sticky (ports 3..0) |
| `0x01` | `SYS_CONTROL` | RW | `0x00` | `[7]` Global Soft Reset, `[3:0]` Force Global MUX Enable Override |
| `0x02` | — | — | — | Reserved (unused; do not implement) |
| `0x10` | `P0_CONTROL` | RW | `0x00` | `[7]` Manual Kill (level), `[6]` Clear Fault (pulse), `[5]` Approve HID (pulse; does not itself clear a latched threat), `[2:0]` Policy Mode (`0`=storage-only HID→`0x1`, `1`=HID-after-confirm, `2`=HID allow) |
| `0x11` | `P0_STATUS` | RO | `0x00` | `[7]` Isolated, `[6]` Attached, `[5]` Configured (0), `[4]` HID pending confirm, `[3:0]` Threat Code |
| `0x12` | `P0_VID_HIGH` | RO | `0x00` | Parsed Vendor ID High Byte (`VID[15:8]`) |
| `0x13` | `P0_VID_LOW` | RO | `0x00` | Parsed Vendor ID Low Byte (`VID[7:0]`) |
| `0x14` | `P0_PID_HIGH` | RO | `0x00` | Parsed Product ID High Byte (`PID[15:8]`) |
| `0x15` | `P0_PID_LOW` | RO | `0x00` | Parsed Product ID Low Byte (`PID[7:0]`) |
| `0x16` | `P0_DEV_CLASS` | RO | `0x00` | Parsed `bDeviceClass` byte |
| `0x17` | `P0_INT_CLASS` | RO | `0x00` | Parsed `bInterfaceClass` byte |
| `0x18` | `P0_THREAT_DETAIL` | RO | `0x00` | `[3:0]` Detail when threat=`0x4`: `0` none, `1` overflow, `2` composite HID+MSC, `3` multi-HID, `4` re-enum storm |
| `0x20 – 0x28` | `P1_REGS` | — | — | Channel 1 mirror (`0x20–0x28`) |
| `0x30 – 0x38` | `P2_REGS` | — | — | Channel 2 mirror |
| `0x40 – 0x48` | `P3_REGS` | — | — | Channel 3 mirror |

**GUI/MCU contract:** host `confirm_hid` → MCU SPI write `Pn_CONTROL[5]` (`APPROVE_HID`). `clear_fault` alone releases a latched threat but does **not** approve; HID-confirm hold re-arms if HID is still present. Suspicious-enum detail is `Pn_THREAT_DETAIL` (`0x18` / `0x28` / `0x38` / `0x48`).

---

## 6. Threat Classification Codes

| Threat Code (`4'h_`) | Threat Name | Trigger Condition | Hardware Action |
|:---:|---|---|---|
| `0x0` | `NO_FAULT` | Normal operation. | Normal passthrough (MUX closed). |
| `0x1` | `UNAUTHORIZED_HID` | Any HID interface after config walk on storage-only policy (`Pn_CONTROL[2:0]=0`). | Open MUX, cut eFuse, update status. |
| — | *(HID pending)* | HID-after-confirm policy (`[2:0]=1`): hold from **attach** until interface class is known and is not HID, or until HID is `APPROVE_HID`'d. | Hold kill + `Pn_STATUS[4]`; **not** a threat code. Release via `APPROVE_HID` (`[5]`), disconnect, non-HID class complete, or **manual kill** (isolate ends the approve session; restore re-arms pending if HID still attached). `clear_fault` does not approve. |
| `0x2` | `KEYSTROKE_BURST` | Key-down interval $\Delta t < 20\text{ ms}$ for $>3$ reports after the timing filter is armed (approve, or HID-allow). | Open MUX (≤100 ns target), update status. |
| `0x3` | `COOLDOWN_BURST` | Key-down during the 2.0s post-enumeration cooldown (filter armed). Pre-approve hold is the pending row, not `0x3`. | Isolate, update status. |
| `0x4` | `DESCRIPTOR_OVERFLOW` | Suspicious enum family (overflow / composite HID+MSC / re-enum storm). See `Pn_THREAT_DETAIL`. Multi-HID alone is detail-only, not a kill. | Isolate port, update status. |
| `0x5` | `CRC_TOKEN_FAULT` | Token CRC-5 or data CRC-16 failure (muted until speed lock). | Isolate on the fault (latch). |
| `0x6` | `BIT_STUFF_ERROR` | Seven consecutive ones with no transition. | Code reserved. `usb_sie_rx` does not export a stuff-error strobe yet, so the sniffer does not latch `0x6`. |
| `0x7` | `MANUAL_HOST_KILL` | User command via GUI. | Open MUX, cut eFuse. |

---

## 7. Cmod S7 Physical Pin Constraints (`gateway_pins.xdc`)

```tcl
## 12 MHz Onboard Oscillator
set_property -dict { PACKAGE_PIN M9  IOSTANDARD LVCMOS33 } [get_ports { clk_12m }];
create_clock -add -name sys_clk_pin -period 83.333 -waveform {0 41.666} [get_ports { clk_12m }];

## SPI Slave Interface to STM32F411 MCU
set_property -dict { PACKAGE_PIN J1  IOSTANDARD LVCMOS33 } [get_ports { spi_sck }];
set_property -dict { PACKAGE_PIN J2  IOSTANDARD LVCMOS33 } [get_ports { spi_mosi }];
set_property -dict { PACKAGE_PIN K1  IOSTANDARD LVCMOS33 } [get_ports { spi_miso }];
set_property -dict { PACKAGE_PIN K2  IOSTANDARD LVCMOS33 } [get_ports { spi_cs_n }];
set_property -dict { PACKAGE_PIN L1  IOSTANDARD LVCMOS33 } [get_ports { fpga_irq_n }];

## Channel 0 (Port 1)
set_property -dict { PACKAGE_PIN M1  IOSTANDARD LVCMOS33 } [get_ports { p0_dp_tap }];
set_property -dict { PACKAGE_PIN M2  IOSTANDARD LVCMOS33 } [get_ports { p0_dm_tap }];
set_property -dict { PACKAGE_PIN N1  IOSTANDARD LVCMOS33 } [get_ports { p0_mux_en_n }];
set_property -dict { PACKAGE_PIN N2  IOSTANDARD LVCMOS33 } [get_ports { p0_efuse_en }];

## Channel 1 (Port 2)
set_property -dict { PACKAGE_PIN P1  IOSTANDARD LVCMOS33 } [get_ports { p1_dp_tap }];
set_property -dict { PACKAGE_PIN P2  IOSTANDARD LVCMOS33 } [get_ports { p1_dm_tap }];
set_property -dict { PACKAGE_PIN R1  IOSTANDARD LVCMOS33 } [get_ports { p1_mux_en_n }];
set_property -dict { PACKAGE_PIN R2  IOSTANDARD LVCMOS33 } [get_ports { p1_efuse_en }];

## Channel 2 (Port 3)
set_property -dict { PACKAGE_PIN A2  IOSTANDARD LVCMOS33 } [get_ports { p2_dp_tap }];
set_property -dict { PACKAGE_PIN B2  IOSTANDARD LVCMOS33 } [get_ports { p2_dm_tap }];
set_property -dict