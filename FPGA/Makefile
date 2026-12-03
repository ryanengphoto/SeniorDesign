# FPGA / Vivado — run from FPGA/ (make build) or repo root (make -C FPGA build).
# Requires Vivado on PATH, or override:
#   make build VIVADO="C:/Xilinx/Vivado/2018.2/bin/vivado.bat"
#
# On Windows (this lab PC), default to the 2018.2 bat if present so
# check-vivado / sim / sim-all work under GnuWin32 make without bash.

ifeq ($(OS),Windows_NT)
  ifeq ($(origin VIVADO),undefined)
    ifneq ($(wildcard C:/Xilinx/Vivado/2018.2/bin/vivado.bat),)
      VIVADO := C:/Xilinx/Vivado/2018.2/bin/vivado.bat
    endif
  endif
  # GnuWin32 make often sets SHELL=sh.exe even when sh is absent.
  SHELL := cmd.exe
  .SHELLFLAGS := /C
endif

VIVADO      ?= vivado
VIVADO_JOBS ?= 4
PROJECT     := senior_design.xpr
SCRIPTS     := scripts

# Optional sim knobs (passed into Tcl via env):
#   make sim SIM_TOP=tb_main_wrapper SIM_TIME=10us
#   make sim-all COV=1   # native XSim code coverage when Vivado supports it
SIM_TOP  ?=
SIM_TIME ?=
COV      ?= 0
# 1 = boot HID selfstim demo (default). 0 = live USB taps only (no dummy data).
ENABLE_SELFSTIM ?= 1

# Regression tops (must match scripts/sim_all.tcl)
SIM_ALL_TOPS := \
	tb_sniffer \
	tb_sie_ls \
	tb_enumeration_analysis \
	tb_usb_line_attach \
	tb_kill_e2e \
	tb_enum_e2e \
	tb_demo_threat \
	tb_hid_confirm \
	tb_spi_enum_e2e \
	tb_main_selfstim \
	tb_spi_manual_kill \
	tb_kill_manual_cross \
	tb_hid_timing \
	tb_hid_pending_approve \
	tb_suspicious_enum \
	tb_bit_stuff \
	tb_cov_isolation \
	tb_cov_sniffer

.PHONY: help build bin flash synth sim sim-all cov-verilator iso-verilator prog gui clean check-vivado check-verilator

.DEFAULT_GOAL := help

help:
	@echo "FPGA Vivado targets (FPGA/)"
	@echo ""
	@echo "  make build      Synth + implement + write bitstream"
	@echo "  make build ENABLE_SELFSTIM=0   Live-tap bit (no boot dummy HID)"
	@echo "  make bin        Write SPIx4 .bin from latest .bit (for QSPI flash)"
	@echo "  make flash      Program Cmod S7 QSPI (persistent; needs .bin + board)"
	@echo "  make prog       Program Cmod S7 SRAM with latest .bit (volatile)"
	@echo "  make synth      Synthesis only"
	@echo "  make sim        Behavioral sim (XSim); needs a testbench as sim top"
	@echo "  make sim-all       Run full sniffer TB regression (scripts/sim_all.tcl)"
	@echo "  make cov-verilator Line/branch/toggle coverage via Verilator (MSYS2)"
	@echo "  make iso-verilator Isolation feature TBs via Verilator (no coverage)"
	@echo "  make gui           Open $(PROJECT) in the Vivado GUI"
	@echo "  make clean         Remove generated Vivado dirs/logs (keeps sources + .xpr)"
	@echo ""
	@echo "Overrides:"
	@echo "  VIVADO=...          Path to vivado / vivado.bat if not on PATH"
	@echo "  VIVADO_JOBS=N       Parallel jobs for runs (default $(VIVADO_JOBS))"
	@echo "  BIT=path/to.bit     Override bitstream for make prog/bin/flash"
	@echo "  BIN=path/to.bin     Override flash image for make bin/flash"
	@echo "  FLASH_PART=...      Override QSPI cfgmem part (default mx25l3233f...)"
	@echo "  ENABLE_SELFSTIM=0|1 Board generic (default 1). 0 = no dummy selfstim"
	@echo "  SIM_TOP=module      Override sim_1 top module"
	@echo "  SIM_TIME=10us       Run for a fixed time instead of 'run all'"
	@echo "  COV=1               Try native XSim code coverage (needs Vivado ~2020.1+)"
	@echo "                      Always writes FPGA/cov/scenario_matrix.txt"
	@echo "  MSYS_BASH=...       bash for cov-verilator (default C:/msys64/usr/bin/bash.exe)"
	@echo ""
	@echo "sim-all tops: $(SIM_ALL_TOPS)"
	@echo "See testing.md / bringup.md for TB inventory and board steps."

# Portable existence check: prefer full path; else rely on PATH via -version.
check-vivado:
ifeq ($(OS),Windows_NT)
	@if not exist "$(subst /,\,$(VIVADO))" ( \
	  echo ERROR: Vivado not found at $(VIVADO). Pass VIVADO=... or add bin to PATH. & \
	  exit /b 1 \
	)
else
	@command -v "$(VIVADO)" >/dev/null 2>&1 || { \
	  echo "ERROR: '$(VIVADO)' not found on PATH." >&2; \
	  echo "Install Vivado and add its bin/ to PATH, or pass VIVADO=..." >&2; \
	  exit 1; \
	}
endif

build: check-vivado
ifeq ($(OS),Windows_NT)
	set VIVADO_JOBS=$(VIVADO_JOBS)&& set ENABLE_SELFSTIM=$(ENABLE_SELFSTIM)&& $(VIVADO) -mode batch -source $(SCRIPTS)/build.tcl -nojournal -nolog
else
	VIVADO_JOBS=$(VIVADO_JOBS) ENABLE_SELFSTIM=$(ENABLE_SELFSTIM) $(VIVADO) -mode batch -source $(SCRIPTS)/build.tcl -nojournal -nolog
endif

# Program Digilent Cmod S7 over USB JTAG (requires board plugged in + prior make build).
prog: check-vivado
ifeq ($(OS),Windows_NT)
	set BIT=$(BIT)&& $(VIVADO) -mode batch -source $(SCRIPTS)/prog.tcl -nojournal -nolog
else
	BIT="$(BIT)" $(VIVADO) -mode batch -source $(SCRIPTS)/prog.tcl -nojournal -nolog
endif

# Convert latest (or BIT=) .bit → SPIx4 .bin for onboard QSPI (no board needed).
bin: check-vivado
ifeq ($(OS),Windows_NT)
	set BIT=$(BIT)&& set BIN=$(BIN)&& $(VIVADO) -mode batch -source $(SCRIPTS)/write_bin.tcl -nojournal -nolog
else
	BIT="$(BIT)" BIN="$(BIN)" $(VIVADO) -mode batch -source $(SCRIPTS)/write_bin.tcl -nojournal -nolog
endif

# Indirect-program Cmod S7 Macronix MX25L3233F QSPI so config survives power-cycle.
flash: check-vivado
ifeq ($(OS),Windows_NT)
	set BIT=$(BIT)&& set BIN=$(BIN)&& set FLASH_PART=$(FLASH_PART)&& $(VIVADO) -mode batch -source $(SCRIPTS)/flash.tcl -nojournal -nolog
else
	BIT="$(BIT)" BIN="$(BIN)" FLASH_PART="$(FLASH_PART)" $(VIVADO) -mode batch -source $(SCRIPTS)/flash.tcl -nojournal -nolog
endif

synth: check-vivado
ifeq ($(OS),Windows_NT)
	set VIVADO_JOBS=$(VIVADO_JOBS)&& $(VIVADO) -mode batch -source $(SCRIPTS)/synth.tcl -nojournal -nolog
else
	VIVADO_JOBS=$(VIVADO_JOBS) $(VIVADO) -mode batch -source $(SCRIPTS)/synth.tcl -nojournal -nolog
endif

sim: check-vivado
ifeq ($(OS),Windows_NT)
	set SIM_TOP=$(SIM_TOP)&& set SIM_TIME=$(SIM_TIME)&& $(VIVADO) -mode batch -source $(SCRIPTS)/sim.tcl -nojournal -nolog
else
	SIM_TOP="$(SIM_TOP)" SIM_TIME="$(SIM_TIME)" \
	  $(VIVADO) -mode batch -source $(SCRIPTS)/sim.tcl -nojournal -nolog
endif

# Full regression: one Vivado process, all SIM_ALL_TOPS via scripts/sim_all.tcl
sim-all: check-vivado
ifeq ($(OS),Windows_NT)
	set SIM_TIME=$(SIM_TIME)&& set COV=$(COV)&& $(VIVADO) -mode batch -source $(SCRIPTS)/sim_all.tcl -nojournal -nolog
else
	SIM_TIME="$(SIM_TIME)" COV="$(COV)" \
	  $(VIVADO) -mode batch -source $(SCRIPTS)/sim_all.tcl -nojournal -nolog
endif

# Verilator code coverage (MSYS2 ucrt64). Acceptance gate remains make sim-all.
MSYS_BASH ?= C:/msys64/usr/bin/bash.exe

check-verilator:
ifeq ($(OS),Windows_NT)
	@if not exist "$(subst /,\,$(MSYS_BASH))" ( \
	  echo ERROR: MSYS bash not found at $(MSYS_BASH). Install MSYS2 or pass MSYS_BASH=... & \
	  exit /b 1 \
	)
else
	@command -v verilator >/dev/null 2>&1 || { \
	  echo "ERROR: verilator not on PATH. Install or use MSYS2 ucrt64." >&2; \
	  exit 1; \
	}
endif

cov-verilator: check-verilator
ifeq ($(OS),Windows_NT)
	$(MSYS_BASH) -lc "cd $$(cygpath -u '$(CURDIR)') && bash scripts/run_verilator_cov.sh"
else
	bash scripts/run_verilator_cov.sh
endif

# Isolation feature regression under Verilator (hid hold/timing, suspicious enum, iso latch).
iso-verilator: check-verilator
ifeq ($(OS),Windows_NT)
	$(MSYS_BASH) -lc "cd $$(cygpath -u '$(CURDIR)') && bash scripts/run_verilator_iso.sh"
else
	bash scripts/run_verilator_iso.sh
endif

gui: check-vivado
	$(VIVADO) $(PROJECT)

clean:
ifeq ($(OS),Windows_NT)
	-rmdir /s /q senior_design.cache 2>NUL
	-rmdir /s /q senior_design.runs 2>NUL
	-rmdir /s /q senior_design.sim 2>NUL
	-rmdir /s /q senior_design.hw 2>NUL
	-rmdir /s /q senior_design.ip_user_files 2>NUL
	-rmdir /s /q senior_design.gen 2>NUL
	-rmdir /s /q cov 2>NUL
	-rmdir /s /q verilator\obj_dir 2>NUL
	-rmdir /s /q .Xil 2>NUL
	-del /q *.jou *.log *.str vivado_*.backup.jou vivado_*.backup.log 2>NUL
else
	rm -rf senior_design.cache senior_design.runs senior_design.sim \
	  senior_design.hw senior_design.ip_user_files senior_design.gen \
	  cov verilator/obj_dir .Xil
	rm -f *.jou *.log *.str vivado_*.backup.jou vivado_*.backup.log
endif
