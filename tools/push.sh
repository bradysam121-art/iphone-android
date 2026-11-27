#!/bin/sh
IF=$(ifconfig | awk '/^[a-z]/{i=$1} /ether 02:00:00:00:00:02/{print i}' | tr -d :)
[ -n "$IF" ] || { echo "phone not connected"; exit 1; }
( sleep 0.5; printf 'toybox nc -l -p 2323 > %s; echo PUSHED $(wc -c < %s)\nexit\n' "$2" "$2"; sleep 30 ) | nc -6 "fe80::1%$IF" 23 2>&1 | tr -d '\r' | grep PUSHED &
P=$!
sleep 2
nc -6 -w 3 "fe80::1%$IF" 2323 < "$1"
wait $P
