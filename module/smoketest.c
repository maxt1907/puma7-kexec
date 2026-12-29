// SPDX-License-Identifier: GPL-2.0
/*
 * Build smoke test for the puma7-kexec toolchain. Confirms an out-of-tree
 * module links against the 3.12.59 tree and that kallsyms_lookup_name is
 * reachable (the mechanism the real kexec module uses for unexported symbols).
 * Does nothing to the system.
 */
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/kallsyms.h>

static int __init st_init(void)
{
	unsigned long a = kallsyms_lookup_name("machine_kexec");
	pr_info("puma7-kexec smoketest: loaded; machine_kexec @ %lx%s\n",
		a, a ? "" : " (absent: vendor kernel has CONFIG_KEXEC off)");
	return 0;
}
static void __exit st_exit(void) { pr_info("puma7-kexec smoketest: unloaded\n"); }
module_init(st_init);
module_exit(st_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("puma7-kexec build smoke test");
