#!/bin/sh

set -eu

# Bring down the physical interface before attaching it to the bridge.
ip link set dev eth0 down
ip addr flush dev eth0

# Ensure /dev/net/tun exists
modprobe tun 2>/dev/null || true
modprobe bridge 2>/dev/null || true
mkdir -p /dev/net
[ -e /dev/net/tun ] || mknod /dev/net/tun c 10 200
chmod 0666 /dev/net/tun

# Create TAP devices
ip tuntap add dev tap0 mode tap 2>/dev/null || true
ip tuntap add dev tap1 mode tap 2>/dev/null || true

# Create bridge
ip link add name bao-br0 type bridge 2>/dev/null || true
ip addr replace 192.168.42.15/24 dev bao-br0

# Add interfaces to bridge
ip link set dev eth0 master bao-br0
ip link set dev tap0 master bao-br0
ip link set dev tap1 master bao-br0

# Bring up bridge and member interfaces
ip link set dev bao-br0 up
ip link set dev eth0 up
ip link set dev tap0 up
ip link set dev tap1 up
