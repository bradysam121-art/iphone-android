#!/bin/sh
set -e
cd "$(dirname "$0")/.."
sh tools/phone.sh 'mkdir -p /data/ip8touch'
sh tools/push.sh out/hx-touchd /data/ip8touch/hx-touchd
sh tools/push.sh apple/D20.mtprops /data/ip8touch/D20.mtprops
sh tools/push.sh apple/D21.mtprops /data/ip8touch/D21.mtprops
sh tools/phone.sh 'chmod 755 /data/ip8touch/hx-touchd; ls -l /data/ip8touch'
