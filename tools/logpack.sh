#!/bin/sh
cd "$(dirname "$1")" || exit 1
N=$(basename "$1")
for t in "$N"/*.tgz; do
  [ -f "$t" ] || continue
  mkdir -p "${t%.tgz}"
  tar xzf "$t" -C "${t%.tgz}" 2>/dev/null
  rm -f "$t"
done
find "$N" -type d -empty -delete
H=$HOME U=$(id -un) M=$(hostname -s 2>/dev/null || uname -n) find "$N" -type f -name '*.txt' -exec perl -pi -e '
  s/\r//g; s/[\x04\x08]//g;
  s/\Q$ENV{H}\E/~/g;
  s/\b\Q$ENV{U}\E\b/user/g if length($ENV{U}) > 2;
  s/\Q$ENV{M}\E/mac/g if length($ENV{M}) > 2;
  s/(ECID[:= ]*)(0x)?[0-9a-fA-F]{6,}/${1}x/gi;
  s/SRNM:\[[^\]]*\]/SRNM:[x]/g;
  s/\b(?!02:00:00:00:00)(?:[0-9a-fA-F]{2}:){5}[0-9a-fA-F]{2}\b/xx:xx:xx:xx:xx:xx/g;
  s/(ssid[ =:]*)"[^"]*"/$1"x"/gi;
  s/(ssid[ =:]*)\x27[^\x27]*\x27/$1\x27x\x27/gi;
' {} +
rm -f "$N.zip"
zip -qr "$N.zip" "$N"
echo
echo "logs saved: logs/$N.zip"
