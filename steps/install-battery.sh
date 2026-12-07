#!/bin/sh
set -e
cd "$(dirname "$0")/.."
mkdir -p out/bat
python3 tools/ip8.py get 'cat /apex/com.google.cf.health/bin/hw/android.hardware.health-service.cuttlefish' out/bat/health-orig
python3 tools/binpatch.py apply out/bat/health-orig battery/health.txt out/bat/health
sh tools/phone.sh 'mkdir -p /data/ip8bat'
sh tools/push.sh out/bat/health /data/ip8bat/health
sh tools/phone.sh 'chmod 755 /data/ip8bat/health; ls -l /data/ip8bat'
echo "restart Android to show the real battery"
