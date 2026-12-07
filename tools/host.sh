# The commands that depend on the computer the steps run on, in one place.
# Sourced by start.sh and the steps. Today every function runs the macOS
# command that the scripts used to call directly; nothing else changes.

# processors, for make -j
host_ncpu() {
  sysctl -n hw.ncpu
}

# the system and the processor, for the logs
host_describe() {
  sw_vers
  uname -m
}

# the USB devices, for the logs
host_usb_list() {
  ioreg -p IOUSB -w0
}

# true when a phone is waiting in DFU mode
host_has_dfu() {
  host_usb_list | grep -q "DFU Mode"
}

# host_record FILE COMMAND [ARG...]: runs the command and keeps a copy of
# everything on the terminal in FILE
host_record() {
  _f=$1
  shift
  script -q "$_f" "$@"
}

# drops extended attributes (quarantine) from the files under a directory
host_clear_attrs() {
  xattr -cr "$@" 2>/dev/null || true
}

# vm_run COMMAND [ARG...]: runs a command where the Linux build tools are,
# in the Lima VM named $VM
vm_run() {
  limactl shell "${VM:-iphone-android}" "$@"
}

vm_start() {
  limactl start "${VM:-iphone-android}"
}
