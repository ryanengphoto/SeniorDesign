# Build a SPIx4 .bin for Cmod S7 QSPI from the latest (or BIT=) bitstream.
# Usage (from FPGA/):
#   vivado -mode batch -source scripts/write_bin.tcl -nojournal -nolog
# Or: make bin
#
# Env:
#   BIT=path/to/foo.bit   override input bitstream
#   BIN=path/to/foo.bin   override output path (default: same stem as .bit)

set script_dir [file dirname [file normalize [info script]]]
set proj_dir   [file normalize [file join $script_dir ..]]

set bit ""
if {[info exists ::env(BIT)] && $::env(BIT) ne ""} {
  set bit $::env(BIT)
} else {
  set candidates [glob -nocomplain [file join $proj_dir senior_design.runs impl_1 *.bit]]
  if {[llength $candidates] == 0} {
    error "No bitstream under senior_design.runs/impl_1/. Run: make build"
  }
  set bit [lindex [lsort $candidates] 0]
}

if {![file exists $bit]} {
  error "Bitstream not found: $bit"
}

set bin ""
if {[info exists ::env(BIN)] && $::env(BIN) ne ""} {
  set bin $::env(BIN)
} else {
  set bin "[file rootname $bit].bin"
}

puts "Input  BIT: $bit"
puts "Output BIN: $bin"

# Digilent Cmod S7: 32 Mbit (4 MB) Macronix MX25L3233F, Master SPI x4.
# -size is megabytes. XDC already sets CONFIG_MODE SPIx4 / CONFIGRATE 33.
write_cfgmem -force \
  -format BIN \
  -size 4 \
  -interface SPIx4 \
  -loadbit "up 0x0 $bit" \
  -file $bin

if {![file exists $bin]} {
  error "write_cfgmem did not produce $bin"
}

puts "BIN ready: $bin ([file size $bin] bytes)"
exit 0
