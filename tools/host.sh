# The commands that depend on the computer the steps run on, in one place.
# Sourced by start.sh and the steps. On a Mac every function runs the macOS
# command that the scripts used to call directly. On Linux the build steps
# run their tools on the computer itself, without a VM, and start.sh uses
# lsusb, util-linux script and sudo.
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
  if [ "$HOST" = linux ]; then
    grep -h '^PRETTY_NAME=' /etc/os-release 2>/dev/null
    uname -sr
  else
    sw_vers
  fi
  uname -m
}

# the USB devices, for the logs (on Linux only Apple's and the Android
# gadget's: 05ac and 1d6b:0104)
host_usb_list() {
  if [ "$HOST" = linux ]; then
    lsusb -d 05ac:
    lsusb -d 1d6b:0104
    return 0
  fi
  ioreg -p IOUSB -w0
}

# true when a phone is waiting in DFU mode (05ac:1227)
host_has_dfu() {
  if [ "$HOST" = linux ]; then
    lsusb -d 05ac:1227 >/dev/null 2>&1
    return
  fi
  host_usb_list | grep -q "DFU Mode"
}

# host_record FILE COMMAND [ARG...]: runs the command and keeps a copy of
# everything on the terminal in FILE
host_record() {
  _f=$1
  shift
  if [ "$HOST" = linux ]; then
    # util-linux script takes the command as one string
    _c=
    for _a in "$@"; do
      _c="$_c '$(printf '%s' "$_a" | sed "s/'/'\\\\''/g")'"
    done
    script -q -e -c "$_c" "$_f"
  else
    script -q "$_f" "$@"
  fi
}

# host_root COMMAND [ARG...]: runs a command that needs the phone's USB
# device. On a Mac as it is. On Linux as root: directly if this is root,
# otherwise through sudo, keeping PATH so that bin/ipsw is found
host_root() {
  if [ "$HOST" != linux ] || [ "$(id -u)" = 0 ]; then
    "$@"
    return
  fi
  if [ -z "$_root_said" ]; then
    echo "the next step needs root for the phone's USB device: sudo may ask for your password"
    _root_said=1
  fi
  sudo env "PATH=$PATH" "$@"
}

# host_unroot PATH...: gives what a host_root step created back to the user
host_unroot() {
  [ "$HOST" = linux ] && [ "$(id -u)" != 0 ] || return 0
  for _p in "$@"; do
    [ -e "$_p" ] && sudo chown -R "$(id -u):$(id -g)" "$_p"
  done
  return 0
}

# says once, on Linux, what to do when the phone's USB network is not up
# (a Mac brings it up by itself)
host_net_hint() {
  [ "$HOST" = linux ] || return 0
  _h=$(python3 tools/ip8.py hint 2>&1)
  if [ -n "$_h" ] && [ "$_h" != "$_last_hint" ]; then
    echo "$_h"
  fi
  _last_hint=$_h
  return 0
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
