# Host differences in one place. Sourced by the steps and by start.sh.
case "$(uname -s)" in
  Darwin) HOST=mac ;;
  Linux) HOST=linux ;;
  *) HOST=other ;;
esac
host_ncpu() {
  if [ "$HOST" = mac ]; then sysctl -n hw.ncpu; else nproc; fi
}
host_has_dfu() {
  if [ "$HOST" = mac ]; then ioreg -p IOUSB -w0 | grep -q "DFU Mode"; else lsusb -d 05ac:1227 >/dev/null 2>&1; fi
}
host_describe() {
  if [ "$HOST" = mac ]; then sw_vers; else cat /etc/os-release 2>/dev/null; fi
  uname -m
}
# Runs a build script where the Linux tools are: in the Lima VM on a Mac,
# directly on Linux.
vm_run() {
  if [ "$HOST" = mac ]; then limactl shell "${VM:-iphone-android}" "$@"; else "$@"; fi
}
