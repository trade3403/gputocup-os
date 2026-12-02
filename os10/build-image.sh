#!/usr/bin/env bash
set -euo pipefail
root="$PWD"
out="$root/out/os10-image"
mkdir -p "$out"
version=2025.02.1
curl --fail --location --retry 3 "https://buildroot.org/downloads/buildroot-$version.tar.xz" -o "$out/buildroot.tar.xz"
tar -xf "$out/buildroot.tar.xz" -C "$out"
br="$out/buildroot-$version"
mkdir -p "$out/overlay/usr/bin" "$out/overlay/etc/init.d"
cp "$root/os10/S99inventory" "$out/overlay/etc/init.d/"
chmod +x "$out/overlay/etc/init.d/S99inventory"
make -C "$br" O="$out/build" qemu_x86_64_defconfig
cfg="$out/build/.config"
# Private TLS runtime exceeds the default 60 MiB ext2 staging filesystem.
sed -i '/^BR2_TARGET_ROOTFS_EXT2_SIZE=/d' "$cfg"
printf 'BR2_TARGET_ROOTFS_EXT2_SIZE="160M"\n' >> "$cfg"
sed -i '/^BR2_ROOTFS_OVERLAY=/d' "$cfg"
cat >> "$cfg" <<EOF
BR2_ROOTFS_OVERLAY="$out/overlay"
EOF
fragment="$out/kernel-initramfs.config"
cat > "$fragment" <<EOF
CONFIG_BLK_DEV_INITRD=y
CONFIG_RD_GZIP=y
CONFIG_EFI=y
CONFIG_EFI_STUB=y
CONFIG_VIRTIO_NET=y
CONFIG_VIRTIO_PCI=y
EOF
sed -i '/^BR2_LINUX_KERNEL_CONFIG_FRAGMENT_FILES=/d' "$cfg"
printf 'BR2_LINUX_KERNEL_CONFIG_FRAGMENT_FILES="%s"\n' "$fragment" >> "$cfg"
make -C "$br" O="$out/build" olddefconfig
grep -qx 'BR2_TARGET_ROOTFS_EXT2_SIZE="160M"' "$cfg"
grep -E "^BR2_LINUX_KERNEL_.*VERSION|^BR2_KERNEL_HEADERS_|^BR2_TARGET_ROOTFS_EXT2_SIZE" "$cfg"
make -C "$br" O="$out/build" -j2
g++ -O2 -static -std=c++17 "$root/os09/agent.cpp" -o "$out/overlay/usr/bin/os09-agent"
g++ -O2 -std=c++17 -fopenmp "$root/experiments/os08/infer.cpp" -ldnnl -o "$out/overlay/usr/bin/os09-infer"
g++ -O2 -std=c++17 "$root/experiments/os08/fixture.cpp" -o "$out/fixture"
# Include the exact host runtime dependency closure in a private directory.
mkdir -p "$out/overlay/opt/os09/lib" "$out/overlay/opt/os10/lib"
g++ -O2 -std=c++17 -Wall -Wextra -Werror "$root/os10/agent.cpp" -lcurl -o "$out/overlay/usr/bin/os10-agent"
ldd "$out/overlay/usr/bin/os10-agent" | awk '/=> \/|^[[:space:]]*\// {for(i=1;i<=NF;i++)if($i~/^\//){print $i;break}}' | while read -r lib; do cp -L "$lib" "$out/overlay/opt/os10/lib/"; done
# Test-only credentials generated outside the source tree; never publish this ISO.
install -d -m 700 "$out/overlay/opt/os10/test"
for f in ca.pem client.pem client.key; do install -m 600 "$OS10_TEST_CERTS/$f" "$out/overlay/opt/os10/test/$f"; done
ldd "$out/overlay/usr/bin/os09-infer" | awk '/=> \/|^[[:space:]]*\// {for(i=1;i<=NF;i++)if($i~/^\//){print $i;break}}' | while read -r lib; do cp -L "$lib" "$out/overlay/opt/os09/lib/"; done
mkdir -p "$out/overlay/opt/os09"
(cd "$out/overlay/opt/os09"; "$out/fixture")
make -C "$br" O="$out/build" -j2
kernel_cfg="$out/build/build/linux-6.12.9/.config"
grep -qx "CONFIG_BLK_DEV_INITRD=y" "$kernel_cfg"
grep -qx "CONFIG_RD_GZIP=y" "$kernel_cfg"
grep -qx "CONFIG_EFI=y" "$kernel_cfg"
grep -qx "CONFIG_EFI_STUB=y" "$kernel_cfg"
mkdir -p "$out/iso/boot/grub"
cp "$out/build/images/bzImage" "$out/iso/boot/vmlinuz"
# Buildroot ext2 rootfs is embedded as an initramfs using a cpio archive.
mkdir -p "$out/rootfs"
sudo mount -o loop,ro "$out/build/images/rootfs.ext2" "$out/rootfs"
trap 'sudo umount "$out/rootfs"' EXIT
sudo bash -o pipefail -c 'cd "$1"; find . -print0 | cpio --null -o --format=newc | gzip -n > "$2"' sh "$out/rootfs" "$out/iso/boot/initrd.gz"
sudo umount "$out/rootfs"
trap - EXIT
gzip -t "$out/iso/boot/initrd.gz"
gzip -dc "$out/iso/boot/initrd.gz" | cpio -it > "$out/initrd-files.txt"
grep -Ex "(\./)?sbin/init" "$out/initrd-files.txt"
grep -Ex "(\./)?usr/bin/os10-agent" "$out/initrd-files.txt"
cat > "$out/iso/boot/grub/grub.cfg" <<'EOF'
set timeout=0
set default=0
menuentry "GPUtoCPU OS" {
 linux /boot/vmlinuz console=ttyS0 rdinit=/sbin/init panic=1
 initrd /boot/initrd.gz
}
EOF
grub-mkrescue -o "$out/gputocup-os.iso" "$out/iso"
(cd "$out"; sha256sum gputocup-os.iso > SHA256SUMS)
