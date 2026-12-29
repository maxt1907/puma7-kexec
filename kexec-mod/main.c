// SPDX-License-Identifier: GPL-2.0
/*
 * puma7-kexec: runtime kexec for vendor kernels built without CONFIG_KEXEC.
 *
 * The kimage build + segment loading (kexec_core.c) and the x86-32 jump engine
 * (machine_kexec_32.c + relocate_kernel_32.S) are ported from the GPL-2.0 Linux
 * 3.12 tree. A char device exposes two ioctls that mirror kexec_load(2) and the
 * default branch of kernel_kexec(): PK_IOC_LOAD stages the new kernel,
 * PK_IOC_GO performs the RAM-to-RAM switch. Symbols the vendor kernel does not
 * export are resolved from the live kernel via kallsyms_lookup_name().
 */
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/uaccess.h>
#include <linux/kallsyms.h>
#include <linux/kexec.h>
#include "pk_abi.h"

MODULE_LICENSE("GPL");
MODULE_AUTHOR("puma7-kexec");
MODULE_DESCRIPTION("Runtime kexec for CONFIG_KEXEC=n vendor kernels (Puma 7)");

/* from kexec_core.c */
extern int pk_kexec_load(unsigned long entry, unsigned long nr_segments,
			 struct kexec_segment __user *segments,
			 unsigned long flags);
extern int pk_kexec_go(void);
extern struct kimage *kexec_image;
extern void (*pk_machine_shutdown)(void);
extern void (*pk_migrate_to_reboot_cpu)(void);
extern void (*pk_kernel_restart_prepare)(char *cmd);

static long pk_ioctl(struct file *f, unsigned int cmd, unsigned long arg)
{
	switch (cmd) {
	case PK_IOC_LOAD: {
		struct pk_load l;

		if (copy_from_user(&l, (void __user *)arg, sizeof(l)))
			return -EFAULT;
		return pk_kexec_load(l.entry, l.nr_segments,
				     (struct kexec_segment __user *)l.segments,
				     l.flags);
	}
	case PK_IOC_UNLOAD:
		return pk_kexec_load(0, 0, NULL, KEXEC_ARCH_DEFAULT);
	case PK_IOC_GO:
		return pk_kexec_go();
	default:
		return -ENOTTY;
	}
}

static const struct file_operations pk_fops = {
	.owner		= THIS_MODULE,
	.unlocked_ioctl	= pk_ioctl,
};

static struct miscdevice pk_dev = {
	.minor	= MISC_DYNAMIC_MINOR,
	.name	= "pumakexec",
	.fops	= &pk_fops,
	.mode	= 0600,
};

/* Resolve a mandatory kernel function or fail module load. */
#define RESOLVE(dst, name) do {						\
	(dst) = (void *)kallsyms_lookup_name(name);			\
	if (!(dst)) {							\
		pr_err("puma7-kexec: symbol '%s' not found\n", name);	\
		return -ENOENT;						\
	}								\
	pr_info("puma7-kexec: %s @ %p\n", name, (dst));			\
} while (0)

static int __init pk_init(void)
{
	int ret;

	RESOLVE(pk_machine_shutdown, "machine_shutdown");
	RESOLVE(pk_migrate_to_reboot_cpu, "migrate_to_reboot_cpu");
	RESOLVE(pk_kernel_restart_prepare, "kernel_restart_prepare");

	ret = misc_register(&pk_dev);
	if (ret) {
		pr_err("puma7-kexec: misc_register failed: %d\n", ret);
		return ret;
	}
	pr_info("puma7-kexec: ready: char-major 10 (misc) minor %d -> /dev/pumakexec\n", pk_dev.minor);
	pr_info("puma7-kexec: if no /dev node: mknod /dev/pumakexec c 10 %d\n", pk_dev.minor);
	return 0;
}

static void __exit pk_exit(void)
{
	misc_deregister(&pk_dev);
	if (kexec_image)
		pr_warn("puma7-kexec: unloading with a staged image still set\n");
	pr_info("puma7-kexec: unloaded\n");
}

module_init(pk_init);
module_exit(pk_exit);
