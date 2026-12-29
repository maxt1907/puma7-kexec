# Findings

All device facts come from UART logs and a read-only copy of the original
firmware image, gathered in the Routivern project on 2026-12-26. Lines marked
*(assumption)* are not proven.

## Platform

- Application CPU: Intel Atom CE2734, 2 cores, 2 GHz, `i686`.
- SoC: Intel Puma 7 C0 (`intelce2700_gpio` in dmesg; the AVM GPL tree carries
  `arch/x86/platform/intel-ce2700/`, an exact match).
- Firmware: EFI v2.40 (EDK II), UART `ttyS0` 115200 8N1 at I/O `0x3f8`.
- Vendor kernel: `Linux 3.12.59 #1 SMP PREEMPT Fri Jun 28 2019`, `i686`.
- Memory: ~768 MB usable; boot needs `vmalloc=382M cma=78M` so the network
  processor memory at `0x0FC00000` (190 MiB) can be mapped.
- ACPI RSDP on the device: `0x3E2EE014`.

## Boot chain and why a new kernel is rejected

- The UEFI shell runs `\EFI\BOOT\startup.nsh` on partition 2, which calls
  `bootkernel -c %kernel_cmd_line% vmalloc=382M cma=78M`.
- `bootkernel`/TSB loads the kernel and root filesystem into RAM and reports
  `TSB: Loading kernel SUCCESS`.
- Partition 1/8 (`SIGBLOCK0`/`SIGBLOCK1`) hold four `$KFM` entries, each a
  SHA-256 plus a size, covering the application kernel, application rootfs,
  NP kernel and NP rootfs. `startup.nsh` has no entry.
- The firmware image contains **no X.509 certificate and no PKCS#7 signature**
  (checked the whole 70 MB image: no cert GUIDs, no `-----BEGIN`, no signedData
  OID). So verification is by **hash whitelist**, not by a signing key. There
  is therefore no key to obtain or forge.
- Launching an unsigned `linux7.efi` from USB in the UEFI shell returns
  `Error reported: Security Violation`.
- The whitelist is anchored in Intel Boot Guard, which is why replacing the
  boot path would mean SPI-flash level work. Out of scope here.

## kexec availability

- The vendor kernel was built **without `CONFIG_KEXEC`**: `kexec_load` returns
  `Function not implemented` (`ENOSYS`) on the device.
- Module loading works and is unsigned: the device loads vendor `.ko` files
  (`xhci-hcd.ko` etc.), and both the device config and the AVM config have
  `CONFIG_MODVERSIONS` and `CONFIG_MODULE_SIG` unset. A matching self-built
  module should load without a signature or CRC check.
- `CONFIG_KALLSYMS` on the device is not yet confirmed. It decides whether the
  module can resolve unexported symbols at runtime. *(open)*

## Source situation

- Telekom GPL sources for firmware `120133.2.0.010.1`: requested, not received.
- AVM GPL source `source-files-FRITZ.Box_6591_Cable.atom-07.13.tar.gz` contains
  `GPL-kernel.tar.gz` = Linux **3.12.74** (same series, 15 point releases newer
  than the device's `3.12.59`).
- That tree has the full kexec sources to port:
  `arch/x86/kernel/machine_kexec_32.c` (272 lines),
  `arch/x86/kernel/relocate_kernel_32.S` (277 lines),
  `kernel/kexec.c` (1720 lines), plus `arch/x86/platform/intel-ce2700/`.
- Toolchain in the same tarball: `GPL-gcc.tar.gz` = gcc 5.4.0.

## Target kernel proof of concept

- Built Linux 7.0 for `i386` (`CONFIG_HIGHMEM4G`, `CONFIG_X86_PAE`,
  `CONFIG_EFI_STUB`, 8250 UART console) with a 4 MB RAM shell, in the Routivern
  project.
- Boots in QEMU (`qemu-system-i386`, 32-bit OVMF) both as an EFI stub and via
  `kexec` from a Linux 7 host. Confirms the target kernel itself runs on this
  class of hardware; the Puma 7 firmware is the only blocker.

## Toolchain (2026-12-26)

- The host gcc 13 builds loadable modules for the 3.12 tree: `modules_prepare`
  and an out-of-tree module link cleanly with `ARCH=i386 CROSS_COMPILE= CC=gcc`
  and `HOSTCFLAGS/KCFLAGS=-fcommon` (gcc 10+ defaults to `-fno-common`, which
  breaks the old host tools). The AVM gcc 5.4 is therefore **not** needed for a
  module, only for a full kernel.
- `scripts/prepare.sh` reproduces the tree: unpack the AVM kernel, set
  `SUBLEVEL=59`, select `CONFIG_PREEMPT` to match the device, then
  `olddefconfig` + `modules_prepare`.
- `module/smoketest.ko` builds against it and resolves `kallsyms_lookup_name`,
  the mechanism the real module will use for unexported symbols.
- Module vermagic from the AVM atom config: `3.12.59 SMP preempt mod_unload
  ATOM`. It must match the device byte for byte or `insmod` refuses. The device
  gates are confirmed open: `modules_disabled = 0` and `/proc/kallsyms` is
  populated (90064 symbols, so `KALLSYMS=y`). The one value still to read on the
  device is a vendor module's own vermagic (e.g.
  `strings /lib/modules/3.12.59/xhci-hcd.ko | grep vermagic`) to lock the match.

## First on-device module load (2026-12-26)

- The vendor kernel's own `.config` was extracted from the firmware image with
  `scripts/extract-ikconfig` on `bzImage.efi` (IKCONFIG is enabled). This is the
  exact `Linux/x86 3.12.59` config and removes the guesswork.
- A smoke-test module built against the AVM config **loaded past vermagic** (so
  the version check is not a problem) but then crashed the module notifier:
  `NULL pointer dereference in trace_module_notify`, with
  `jump_label_module_notify` on the stack.
- Cause: the device has `CONFIG_JUMP_LABEL=y`, the AVM atom config had it off.
  `struct module` carries the jump-label fields only when that option is set, so
  building against the AVM config shifted every later field (tracepoints, ftrace
  events) and the loader read them at the wrong offset.
- Fix: build against the extracted device config. Other device-only options that
  differ from the AVM config and now match: `CONFIG_MATOM=y` (vermagic CPU token
  `ATOM`), `CONFIG_DEBUG_SET_MODULE_RONX=y`, `CONFIG_MODULE_FORCE_LOAD=y`.
- The crash did not brick the device: `insmod` was killed and the shell
  returned, confirming the low-risk, power-cycle-recoverable nature of the
  experiment.

## Root cause of the crash and the fix (2026-12-26)

- The AVM source ships a `GNUmakefile` wrapper that redirects `KCONFIG_CONFIG`
  to its own config path, so plain `make` ignored the `.config` we placed.
  Every build therefore used the AVM config regardless, which is why the module
  stayed byte-identical and kept crashing.
- Pinning `KCONFIG_CONFIG=.config` on every make invocation makes the build use
  the extracted device config. The decisive options that then flip on and change
  `struct module`'s layout to match the device: `CONFIG_TRACING`,
  `CONFIG_TRACEPOINTS`, `CONFIG_EVENT_TRACING` and `CONFIG_JUMP_LABEL`. With
  these off (AVM config) the module's `struct module` was shorter than the
  device kernel's, so the module notifier read `trace_events`/`jump_entries` at
  the wrong offset and hit NULL.
- Result: the module now builds against the exact device config (verified in
  `autoconf.h`) and its bytes change accordingly. `scripts/prepare.sh` and
  `module/Makefile` pin `KCONFIG_CONFIG=.config`. Re-test on the device pending.

## PROOF OF CONCEPT ACHIEVED (2026-12-26)

Linux 7.0.0-routivern-test boots on the Speedport Pro via runtime kexec from the
vendor 3.12.59 kernel, entirely bypassing the firmware hash whitelist / Boot
Guard. On-device sequence:

1. `insmod puma7kexec.ko` — module loaded, kallsyms resolved
   machine_shutdown @ c1066160, migrate_to_reboot_cpu @ c10a4ab0,
   kernel_restart_prepare @ c10a4a80; `/dev/pumakexec` created (misc minor 58).
2. `kexec -l linux7.bzImage -t bzImage --append="console=ttyS0,115200n8 ..."`
   — staged 3 segments, entry=0x3ebf8896, control_code_page=0x24296000.
3. `kexec -e` — jumped; new kernel came up on the same UART and reached a shell:
   `Linux (none) 7.0.0-routivern-test #1 SMP PREEMPT ... i686 GNU/Linux`.
   USB re-enumerated (Microchip hub controller) under the new kernel.

Nothing was written to flash; a power-cycle returns the device to stock 3.12.
The crash fixes along the way were: struct module layout (build with the exact
device .config via KCONFIG_CONFIG) and COMMON symbols (build with -fno-common).

### What this does and does not give us
- A modern kernel runs on the hardware, RAM-to-RAM, no signing/firmware changes.
- Peripherals needing vendor drivers/blobs (DOCSIS modem, WLAN, switch/LAN)
  are NOT functional under Linux 7 yet — those drivers are 3.12-only out-of-tree
  code. Next big block: port/replace the platform drivers, or run a minimal
  router userspace on what mainline already supports.

## 64-bit target kernels (2026-12-27)

- Verified in QEMU: a 32-bit Linux 7.3 kernel starts an x86_64 kernel through
  `kexec`, using the 32-bit bzImage entry point. The kernel switches to long mode
  itself, so the loader needs no 64-bit support.
- That test used the kernel's own `kexec` and stock kexec-tools, not
  `puma7kexec.ko`.
- Not verified: that the Atom CE2734 has 64-bit mode enabled (`lm` in
  `/proc/cpuinfo`), and the jump on the device.
