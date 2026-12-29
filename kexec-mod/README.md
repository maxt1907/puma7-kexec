# puma7-kexec kernel module

Runtime kexec for Puma-7 vendor kernels built with `CONFIG_KEXEC=n`
(Speedport Pro, Linux 3.12.59). The module carries the kexec machinery itself
and resolves the few unexported symbols from the live kernel via
`kallsyms_lookup_name()` (the device has `CONFIG_KALLSYMS_ALL=y`).

## Files
- `relocate_kernel_32.S`, `machine_kexec_32.c` — the x86-32 PAE jump engine,
  copied verbatim from the GPL-2.0 Linux 3.12 tree (the vendor-matching AVM
  source). The unused `preserve_context`/IO-APIC and crash-vmcoreinfo paths are
  removed so the module depends only on core exported symbols.
- `kexec_core.c` — trimmed from `kernel/kexec.c`: kimage allocation, control
  pages and segment loading (default, non-crash path). Exposes `pk_kexec_load()`
  (mirrors the `kexec_load(2)` syscall) and `pk_kexec_go()` (the default branch
  of `kernel_kexec()`).
- `main.c` — char device `/dev/pumakexec` with ioctls `PK_IOC_LOAD`,
  `PK_IOC_GO`, `PK_IOC_UNLOAD` (see `pk_abi.h`). Resolves `machine_shutdown`,
  `migrate_to_reboot_cpu`, `kernel_restart_prepare` at load.

## Why `-DCONFIG_KEXEC`
`linux/kexec.h` and `asm/kexec.h` gate `struct kimage` and the `PA_*` /
`KEXEC_TYPE_*` defines behind `CONFIG_KEXEC`, which the device kernel built off.
The flag re-exposes them for *our* objects only; we provide the implementation.

## Build
```
make KDIR=../build/linux        # tree prepared by ../scripts/prepare.sh
```
Produces `puma7kexec.ko`, vermagic `3.12.59 SMP preempt mod_unload ATOM`.

## Status
Compiles and links against the device config; all external symbols are standard
core-kernel exports. Not yet validated by an actual jump — QEMU and device
testing pending.
