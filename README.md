# puma7-kexec

Runtime `kexec` kernel module for the Intel Puma 7 (Telekom Speedport Pro,
vendor kernel `3.12.59`) that boots a newer kernel from RAM. **Experimental,
but working: a mainline kernel has booted to a shell on the device.**

## Why this exists

On the Speedport Pro the firmware only starts images whose SHA-256 is in a
hash whitelist (`SIGBLOCK`), anchored in Intel Boot Guard. An unsigned kernel
is rejected with `Security Violation`, and the vendor kernel was built without
`CONFIG_KEXEC`, so the `kexec_load` syscall returns `ENOSYS`.

This project adds `kexec` back **at runtime, as a loadable module**, so the
running `3.12.59` kernel can jump into a newer kernel already present in RAM.
Nothing in the firmware is touched: Boot Guard only verifies the first boot,
not a kernel-to-kernel handoff. A power cycle restores the normal system.

See [docs/findings.md](docs/findings.md) for the full evidence and
[docs/plan.md](docs/plan.md) for the approach.

## Status

**Proof of concept achieved (2026-12-26).** A self-built mainline kernel booted
to a shell on the device via runtime kexec from the vendor `3.12.59` kernel:

    Linux (none) 7.0.0-routivern-test #1 SMP PREEMPT ... i686 GNU/Linux

| Part | State |
| --- | --- |
| Target kernel (i386) builds and boots in QEMU | done |
| Firmware rejects unsigned EFI; vendor kernel lacks `kexec` | verified from device logs and the firmware image |
| Runtime kexec module (`kexec-mod/`) | done — loads on the device, resolves symbols via kallsyms |
| Userspace loader (`loader/`, redirected kexec-tools) | done |
| Tested on the device | **yes — booted a mainline kernel to a shell over UART** |

## How it works

Three pieces:

1. **`kexec-mod/puma7kexec.ko`** — the x86-32 PAE jump engine
   (`machine_kexec` + `relocate_kernel`) and a trimmed kimage/segment core,
   ported from the GPL-2.0 Linux 3.12 tree into a loadable module. Symbols the
   vendor kernel does not export are resolved at load time via
   `kallsyms_lookup_name()`. A char device `/dev/pumakexec` exposes load/go
   ioctls that mirror `kexec_load(2)` and the default branch of
   `kernel_kexec()`.
2. **`loader/`** — kexec-tools 2.0.28 (static i686) with its `kexec_load`
   syscall and `reboot(KEXEC)` redirected to the module's ioctls. All of its
   bzImage `boot_params` setup is reused unchanged.
3. A target bzImage (mainline, i386), console on `ttyS0`. The kernel build and
   its drivers live in
   [speedport-pro-linux](https://github.com/maxt1907/speedport-pro-linux).

On-device sequence (reversible until the final step):

    insmod puma7kexec.ko
    kexec -l <bzImage> -t bzImage --append="console=ttyS0,115200n8 ..."   # stage, no reboot
    kexec -e                                                              # the RAM-to-RAM switch

Build the module against a tree prepared by [`scripts/prepare.sh`](scripts/prepare.sh);
build the loader with [`loader/build-loader.sh`](loader/build-loader.sh). Two
build details matter: build the module against the exact device kernel config
(`struct module` layout) and with `-fno-common` (the vendor loader rejects
COMMON symbols). Both are handled by the build files here.

## Scope and safety

- **For your own device, for interoperability and research.** Not affiliated
  with or endorsed by Telekom, AVM or Intel.
- Writes nothing to eMMC, SPI flash or the bootloader. A failed attempt can at
  most hang the device; a power cycle recovers it.
- **No proprietary content.** This repository contains no vendor firmware,
  blobs, extracted firmware images or device-specific configuration — only
  GPL-2.0 source and documentation. Provide any required vendor firmware
  yourself, from your own device.
- **No warranty.** Running an unverified kernel switch is at your own risk. If
  your device is rented rather than owned, modifying it may be a matter for your
  contract with the provider.

## Relationship to Routivern

Separate repository for licensing (GPL-2.0, derived from the kernel's `kexec`
code) and lifecycle reasons. The router userspace lives in
[Routivern](https://github.com/maxt1907/Routivern). Both target the same
hardware.

## License

GPL-2.0, see [LICENSE](LICENSE). The module is derived from the Linux kernel's
`kexec` implementation and must stay GPL-2.0. Original kernel authors retain
their copyright; their file headers are preserved.
