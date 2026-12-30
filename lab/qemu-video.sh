#!/bin/sh
set -eu
exec "$PARK_QEMU" "$@" -global "sysbus-sm501.host-overlay=$PARK_FRAMES"
