# puma7-kexec userspace loader

The vendor kernel lacks the `kexec_load(2)` syscall, so stock kexec-tools fails
with `ENOSYS`. This is kexec-tools 2.0.28 with two tiny edits that redirect:

- `kexec_load()` -> ioctl `PK_IOC_LOAD` on `/dev/pumakexec`
- `reboot(LINUX_REBOOT_CMD_KEXEC)` (`kexec -e`) -> ioctl `PK_IOC_GO`

All of kexec-tools' x86 bzImage setup (boot_params, cmdline, setup header,
/proc/iomem placement) is reused unchanged. Build a static i386 binary with
`build-loader.sh`; it runs on the device's Linux 3.12 / i686 userland.

Usage on the device (module must be inserted first):
    insmod puma7kexec.ko
    kexec -l linux7.bzImage -t bzImage --append="console=ttyS0,115200n8 ..."
    kexec -e        # the RAM-to-RAM switch
