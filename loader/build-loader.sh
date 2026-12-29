#!/bin/sh
# Build a static i386 kexec-tools whose kexec_load/reboot(KEXEC) are redirected
# to /dev/pumakexec (the puma7-kexec module). See the .patch in this directory
# for the exact two edits. Requires gcc-multilib (gcc -m32).
set -e
V=2.0.28
test -d kexec-tools-$V || apt-get source kexec-tools
cd kexec-tools-$V
# --- apply the two edits (idempotent) ---
grep -q 'puma7-kexec: route' kexec/kexec-syscall.h || {
  echo "Apply the edits from kexec-tools-$V-pumakexec.patch first." >&2; exit 1; }
[ -x configure ] || ./bootstrap
./configure --host=i686-linux-gnu CC='gcc -m32' CFLAGS='-O2 -fcommon' LDFLAGS='-static'
make -j"$(nproc)"
echo "built: $(pwd)/build/sbin/kexec"
