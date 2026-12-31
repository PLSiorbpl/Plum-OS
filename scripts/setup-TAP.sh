#!/bin/bash
set -e

# Recreate tap0 if it exists but isn't owned by us (QEMU can't attach otherwise)
if ip link show tap0 &>/dev/null && [ "$(cat /sys/class/net/tap0/owner)" != "$(id -u)" ]; then
    sudo ip link delete tap0
fi

if ! ip link show tap0 &>/dev/null; then
    sudo ip tuntap add dev tap0 mode tap user "$USER"
fi

if ! ip -4 addr show dev tap0 | grep -q '10.0.0.1/24'; then
    sudo ip addr add 10.0.0.1/24 dev tap0
fi

sudo ip link set tap0 up
