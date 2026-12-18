#!/usr/bin/env bash
set -euo pipefail

# The ATmega328PB UART requires a separate USB-to-serial adapter.
if [[ $# -ne 1 ]]; then
  echo "Usage: ${0##*/} SERIAL_PORT" >&2
  exit 2
fi
exec arduino-cli monitor --port "$1" --config baudrate=9600
