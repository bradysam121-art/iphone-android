# The commands that depend on the computer the steps run on, in one place.
# Sourced by start.sh and the steps. On a Mac every function runs the macOS
# command that the scripts used to call directly. On Linux the build steps
# run their tools on the computer itself, without a VM. Starting a phone
# from Linux (start.sh) is not supported yet: the functions only start.sh
# uses still run the macOS commands.
case "$(uname -s 2>/dev/null)" in
  Linux) HOST=linux ;;
  *) HOST=mac ;;
esac

# processors, for make -j
host_ncpu() {
  if [ "$HOST" = linux ]; then nproc; else sysctl -n hw.ncpu; fi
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
  [ "$HOST" = linux ] && return 0
  xattr -cr "$@" 2>/dev/null || true
}

# vm_run COMMAND [ARG...]: runs a command where the Linux build tools are:
# in the Lima VM named $VM on a Mac; on Linux on this computer, with the
# kernel trees in $IA_BUILD (default ~/.cache/iphone-android) instead of
# the home directory
vm_run() {
  if [ "$HOST" = linux ]; then
    IA_BUILD=${IA_BUILD:-${XDG_CACHE_HOME:-$HOME/.cache}/iphone-android}
    mkdir -p "$IA_BUILD"
    IA_BUILD=$IA_BUILD "$@"
  else
    limactl shell "${VM:-iphone-android}" "$@"
  fi
}

vm_start() {
  [ "$HOST" = linux ] && return 0
  limactl start "${VM:-iphone-android}"
}
