# module/

Out-of-tree modules for the experiment, built against the tree that
[../scripts/prepare.sh](../scripts/prepare.sh) prepares under `../build/linux`.

Build: `make -C module` (needs `scripts/prepare.sh <avm-tarball>` run first).

- `smoketest.c` - confirms the toolchain: an out-of-tree module links against
  the 3.12.59 tree and reaches `kallsyms_lookup_name`. Loads and unloads with no
  effect on the system.
- The real runtime kexec module is added next (step 3 of
  [../docs/plan.md](../docs/plan.md)): a port of `machine_kexec_32` +
  `relocate_kernel_32.S` with a `/proc` or ioctl interface, resolving unexported
  symbols via `kallsyms_lookup_name`.

The vendor kernel tree and toolchain are fetched locally and never committed
(see `.gitignore`).
