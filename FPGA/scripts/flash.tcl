# Program Cmod S7 onboard QSPI (Macronix MX25L3233F) for persistent config.
# Usage (from FPGA/):
#   vivado -mode batch -source scripts/flash.tcl -nojournal -nolog
# Or: make flash
#
# Requires a .bin (make bin) and Digilent JTAG. Close Vivado Hardware Manager
# GUI first so the cable is free.
#
# Env:
#   BIN=path/to/foo.bin           override flash image
#   BIT=path/to/foo.bit           used only to locate sibling .bin if BIN unset
#   FLASH_PART=mx25l3233f-spi-... override cfgmem part string

set script_dir [file dirname [file normalize [info script]]]
set proj_dir   [file normalize [file join $script_dir ..]]

set bin ""
if {[info exists ::env(BIN)] && $::env(BIN) ne ""} {
  set bin $::env(BIN)
} else {
  set bit ""
  if {[info exists ::env(BIT)] && $::env(BIT) ne ""} {
    set bit $::env(BIT)
  } else {
    set candidates [glob -nocomplain [file join $proj_dir senior_design.runs impl_1 *.bit]]
    if {[llength $candidates] > 0} {
      set bit [lindex [lsort $candidates] 0]
    }
  }
  if {$bit ne ""} {
    set bin "[file rootname $bit].bin"
  }
  if {$bin eq "" || ![file exists $bin]} {
    set bins [glob -nocomplain [file join $proj_dir senior_design.runs impl_1 *.bin]]
    if {[llength $bins] > 0} {
      set bin [lindex [lsort $bins] 0]
    }
  }
}

if {$bin eq "" || ![file exists $bin]} {
  error "No .bin found. Run: make bin   (or pass BIN=path/to/file.bin)"
}
puts "Flash image: $bin"

# Digilent Cmod S7 Rev B: Macronix MX25L3233F. Vivado part alias varies by release.
set flash_part "mx25l3233f-spi-x1_x2_x4"
if {[info exists ::env(FLASH_PART)] && $::env(FLASH_PART) ne ""} {
  set flash_part $::env(FLASH_PART)
}

catch {load_features labtools}
catch {load_features labtools_2}

if {[llength [info commands open_hw]] > 0} {
  open_hw
} elseif {[llength [info commands open_hw_manager]] > 0} {
  open_hw_manager
} else {
  error "Neither open_hw nor open_hw_manager is available (try: load_features labtools)."
}

if {[catch {connect_hw_server -allow_non_jtag} err]} {
  puts "connect_hw_server -allow_non_jtag unavailable ($err); retrying plain connect"
  connect_hw_server
}
open_hw_target

set devices [get_hw_devices]
if {[llength $devices] == 0} {
  error "No hw devices found. Close Hardware Manager in the GUI if it holds the cable."
}

set dev ""
foreach d $devices {
  set name [get_property NAME $d]
  puts "  found device: $name"
  if {[string match -nocase "*xc7s25*" $name] || [string match -nocase "*7s25*" $name]} {
    set dev $d
  }
}
if {$dev eq ""} {
  set dev [lindex $devices 0]
  puts "WARNING: no xc7s25 match; using first device: [get_property NAME $dev]"
}

current_hw_device $dev
refresh_hw_device -update_hw_probes false $dev

# Resolve cfgmem part: prefer exact, then Macronix 32Mbit aliases.
set part_candidates [list \
  $flash_part \
  mx25l3233f-spi-x1_x2_x4 \
  mx25l3273f-spi-x1_x2_x4 \
  mx25l3233f \
  mx25l3273f \
]
set resolved ""
foreach cand $part_candidates {
  set matches [get_cfgmem_parts $cand]
  if {[llength $matches] > 0} {
    set resolved [lindex $matches 0]
    break
  }
}
if {$resolved eq ""} {
  set matches [get_cfgmem_parts {*mx25l32*}]
  if {[llength $matches] > 0} {
    set resolved [lindex $matches 0]
  }
}
if {$resolved eq ""} {
  error "No Macronix MX25L32xx cfgmem part found. Pass FLASH_PART=... from get_cfgmem_parts."
}
puts "Cfgmem part: $resolved"

# Replace any existing cfgmem association on this device.
if {[llength [get_property PROGRAM.HW_CFGMEM $dev]] > 0} {
  catch {delete_hw_cfgmem [get_property PROGRAM.HW_CFGMEM $dev]}
}

# Digilent / UG908 style for Vivado 2018.2 (positional cfgmem part).
create_hw_cfgmem -hw_device $dev [lindex [get_cfgmem_parts $resolved] 0]
set cfgmem [get_property PROGRAM.HW_CFGMEM $dev]
if {$cfgmem eq ""} {
  error "create_hw_cfgmem did not attach PROGRAM.HW_CFGMEM on $dev"
}
puts "HW_CFGMEM: $cfgmem"

set_property PROGRAM.ADDRESS_RANGE {use_file} $cfgmem
set_property PROGRAM.FILES [list $bin] $cfgmem
catch {set_property PROGRAM.PRM_FILE {} $cfgmem}
set_property PROGRAM.UNUSED_PIN_TERMINATION {pull-none} $cfgmem
set_property PROGRAM.BLANK_CHECK 0 $cfgmem
set_property PROGRAM.ERASE 1 $cfgmem
set_property PROGRAM.CFG_PROGRAM 1 $cfgmem
set_property PROGRAM.VERIFY 1 $cfgmem
catch {set_property PROGRAM.CHECKSUM 0 $cfgmem}

# Indirect programming: load Vivado's flash-loader bit into the FPGA first.
# 2018.2 uses PROGRAM.HW_CFGMEM_BITFILE — do NOT set PROGRAM.* on hw_bitstream.
set loader [get_property PROGRAM.HW_CFGMEM_BITFILE $dev]
if {$loader eq ""} {
  error "PROGRAM.HW_CFGMEM_BITFILE empty after create_hw_cfgmem — wrong flash part?"
}
puts "Flash-loader bit: $loader"
create_hw_bitstream -hw_device $dev $loader

puts "Programming FPGA with flash-loader bitstream..."
program_hw_devices $dev
refresh_hw_device $dev

puts "Programming QSPI cfgmem (erase + program + verify)..."
program_hw_cfgmem -hw_cfgmem [get_property PROGRAM.HW_CFGMEM $dev]

puts "QSPI flash complete: $bin"
puts "Power-cycle the Cmod S7 (unplug/replug USB) to boot from flash."
catch {boot_hw_device $dev}

if {[llength [info commands close_hw]] > 0} {
  close_hw
} elseif {[llength [info commands close_hw_manager]] > 0} {
  close_hw_manager
}
exit 0
