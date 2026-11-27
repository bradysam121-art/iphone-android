#!/bin/sh
IF=$(ifconfig | awk '/^[a-z]/{i=$1} /ether 02:00:00:00:00:02/{print i}' | tr -d :)
[ -n "$IF" ] || { echo "phone not connected"; exit 1; }
W=${W:-4}
( sleep 0.5; printf '%s\nexit\n' "$1"; sleep "$W" ) | nc -6 -w $((W + 2)) "fe80::1%$IF" 23 2>&1 | tr -d '\r'
