#!/bin/sh
# Prepare a local kernel build tree so out-of-tree modules link against the
# device kernel (Linux 3.12.59, i686, SMP PREEMPT). Writes only under ./build,
# which is git-ignored. Nothing here is flashed to the device.
#
# Usage: scripts/prepare.sh PATH_TO_AVM_SOURCE_TARBALL
#
# Input: an AVM Puma 7 "atom" GPL source tarball, e.g.
#   source-files-FRITZ.Box_6591_Cable.atom-07.13.tar.gz
# It carries GPL/GPL-kernel.tar.gz = Linux 3.12.74 and the matching atom
# config (arch/.../avm/conf/linux-3.12.atomp7) with CONFIG_KEXEC=y.
#
# The host gcc builds the modules; the AVM gcc 5.4 is only needed for a full
# kernel, not for a loadable module.
set -eu
tarball=${1:?give the path to the AVM source tarball}
vendor_kernel=${2:-}   # optional: vendor bzImage.efi to extract the exact device .config from
here=$(cd "$(dirname "$0")/.." && pwd)
build=$here/build
mkdir -p "$build"

# 1. Unpack the kernel source from the outer tarball.
if [ ! -d "$build/linux" ]; then
    tar xzf "$tarball" -C "$build" GPL/GPL-kernel.tar.gz
    mkdir -p "$build/linux"
    tar xzf "$build/GPL/GPL-kernel.tar.gz" -C "$build" linux
fi
cd "$build/linux"

# 2. Label the tree as the device version so module vermagic matches 3.12.59.
sed -i 's/^SUBLEVEL = .*/SUBLEVEL = 59/' Makefile

# 3. Choose the kernel config. The exact device config (from the vendor kernel
#    via IKCONFIG) is strongly preferred: struct module layout depends on
#    options like CONFIG_JUMP_LABEL, and a mismatch makes the module loader
#    crash in the module notifier. Fall back to the AVM atom config only if no
#    vendor kernel image is given (then also match PREEMPT by hand).
if [ -n "$vendor_kernel" ]; then
    sh scripts/extract-ikconfig "$vendor_kernel" > "$build/dev.config" 2>/dev/null
    grep -q 'Kernel Configuration' "$build/dev.config" || { echo "could not extract IKCONFIG from $vendor_kernel" >&2; exit 1; }
    cp "$build/dev.config" .config
    echo "Using exact device config extracted from $vendor_kernel"
else
    conf=$(ls avm/conf/linux-3.12.atomp7 2>/dev/null | head -1)
    sed -i 's/^CONFIG_PREEMPT_VOLUNTARY=y/# CONFIG_PREEMPT_VOLUNTARY is not set/' "$conf"
    sed -i 's/^# CONFIG_PREEMPT is not set/CONFIG_PREEMPT=y/' "$conf"
    echo "WARNING: using AVM atom config (JUMP_LABEL differs from the device); pass the vendor kernel image as arg 2 for an exact match" >&2
fi

# 4. Generate config and the module build headers with the host toolchain.
#    -fcommon lets gcc 10+ build the old kernel host tools; the version string
#    carries no compiler info, so host gcc is fine for modules.
make ARCH=i386 CROSS_COMPILE= CC=gcc HOSTCC=gcc KCONFIG_CONFIG=.config HOSTCFLAGS="-fcommon -Wno-error" \
     KCFLAGS="-fcommon -Wno-error" olddefconfig >/dev/null
make ARCH=i386 CROSS_COMPILE= CC=gcc HOSTCC=gcc KCONFIG_CONFIG=.config HOSTCFLAGS="-fcommon -Wno-error" \
     KCFLAGS="-fcommon -Wno-error" -j"$(nproc)" modules_prepare >/dev/null

ver=$(awk -F' *= *' '/^VERSION/{v=$2}/^PATCHLEVEL/{p=$2}/^SUBLEVEL/{s=$2}END{print v"."p"."s}' Makefile)
echo "Kernel tree ready: $build/linux (Linux $ver, modules build with host gcc)"
