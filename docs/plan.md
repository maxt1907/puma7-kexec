# Plan

Goal: load a loadable module into the running `3.12.59` kernel that performs a
`kexec` jump into a newer kernel staged in RAM.

## Steps

1. **Toolchain.** DONE. Host gcc 13 builds modules for the 3.12 tree with
   `-fcommon`; the AVM gcc 5.4 is only needed for a full kernel, not a module.
2. **Kernel tree.** DONE. `scripts/prepare.sh` builds a 3.12.59-labelled tree
   from the AVM atom config; `module/smoketest.ko` links against it. This tree
   is only the build environment for the module; it is never flashed.
3. **Module.** Port `machine_kexec_32.c` + `relocate_kernel_32.S` + the needed
   parts of `kernel/kexec.c` into an out-of-tree `.ko`. Provide a small
   interface (a `/proc` file or an ioctl) to pass the new kernel image and the
   command line. Resolve unexported symbols via `kallsyms_lookup_name()`.
4. **Memory.** Place the new kernel at a physical address that avoids the NP
   reservation (`0x0FC00000`), the `cma` area and the `vmalloc=382M` region.
5. **Quiesce.** Stop the second CPU, disable interrupts and the local APIC,
   then run the relocate stub with paging off, as upstream kexec does.
6. **Test in QEMU** with a 3.12 host kernel, then on the device over UART.

## Risks and unknowns

- 3.12.74 vs 3.12.59: struct layout differences could crash the jump. The
  Telekom source for the exact build would remove this risk.
- `CONFIG_KALLSYMS` on the device unconfirmed. If off, unexported symbols must
  be found another way (e.g. a System.map for the exact build).
- The network processor and its memory reservation are the most likely source
  of trouble during the handoff.
- Estimated chance of a working RAM-to-RAM boot: 20-35% with significant
  effort. Risk to the device is low: nothing is written, a power cycle
  recovers it.

## Non-goals

- No firmware, SPI, eMMC, bootloader or Boot Guard changes.
- No LAN, WLAN or LED drivers for the new kernel yet; first just reach a shell
  on UART. Driver bring-up happens in
  [speedport-pro-linux](https://github.com/maxt1907/speedport-pro-linux).
