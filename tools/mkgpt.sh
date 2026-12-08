#!/bin/sh
# The phone's partition table, written by tools/mkgpt.py: no sudo, no loop
# device. Usage as before: sh tools/mkgpt.sh SIZE
set -e
exec python3 "$(dirname "$0")/mkgpt.py" "$@"
