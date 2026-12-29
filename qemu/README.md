# qemu/

Test harness for the RAM-to-RAM boot before touching the device.

The target-kernel proof of concept (Linux 7.0 for i386, booting in
`qemu-system-i386` with 32-bit OVMF, both as an EFI stub and via kexec from a
Linux 7 host) was done in the Routivern project. The scripts to reproduce it
here, and to test the module against a 3.12 host kernel, are added with step 6
of ../docs/plan.md.
