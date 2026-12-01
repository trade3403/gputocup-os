#!/usr/bin/env bash
set -euo pipefail
out="$(realpath -m "${1:-out/os09}")"
mkdir -p "$out/root"/{proc,sys,dev,bin,usr/bin}
g++ -O2 -static -std=c++17 os09/agent.cpp -o "$out/root/usr/bin/os09-agent"
cp /bin/busybox "$out/root/bin/busybox"
for x in sh mount poweroff; do ln -sf busybox "$out/root/bin/$x"; done
cp os09/init "$out/root/init"
chmod 755 "$out/root/init"
(cd "$out/root"; find . -print0 | sort -z | cpio --null -o --format=newc | gzip -n > "$out/initramfs.gz")
cp "$(find /boot -maxdepth 1 -name 'vmlinuz-*' | sort -V | tail -1)" "$out/vmlinuz"
(cd "$out"; sha256sum vmlinuz initramfs.gz > SHA256SUMS)
