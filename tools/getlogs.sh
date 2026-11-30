#!/bin/sh
cd "$(dirname "$0")/.." || exit 1
mkdir -p out
( sleep 1; printf 'mkdir -p /mnt/d; mount -t f2fs /dev/nvme0n1p4 /mnt/d || mount -t f2fs /dev/asp0n1p4 /mnt/d; cd /mnt/d; tar czf /tmp/l.tgz ip8 ip8.prev 2>/dev/null; cd /; umount /mnt/d; nc -l -p 2325 < /tmp/l.tgz\n'; sleep 60 ) | nc 172.16.42.1 23 >/dev/null 2>&1 &
P=$!
rm -f out/logs.tgz
i=0
while [ $i -lt 20 ]; do
  sleep 2
  nc -w 5 172.16.42.1 2325 > out/logs.tgz 2>/dev/null
  [ -s out/logs.tgz ] && break
  i=$((i + 1))
done
kill $P 2>/dev/null
if [ -s out/logs.tgz ]; then
  echo "saved out/logs.tgz"
else
  echo "no logs"
fi
