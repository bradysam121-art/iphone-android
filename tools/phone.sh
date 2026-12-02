#!/bin/sh
python3 "$(dirname "$0")/ip8.py" run "$1" "${W:-4}"
