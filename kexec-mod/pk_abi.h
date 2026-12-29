/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _PUMA7_KEXEC_ABI_H
#define _PUMA7_KEXEC_ABI_H
#include <linux/ioctl.h>
#include <linux/types.h>

/* Mirrors the kexec_load(2) arguments for a 32-bit kernel. */
struct pk_load {
	unsigned long entry;		/* final kernel entry point        */
	unsigned long nr_segments;	/* number of kexec_segment entries */
	unsigned long segments;		/* user ptr to struct kexec_segment[] */
	unsigned long flags;		/* KEXEC_ARCH_DEFAULT etc.         */
};

#define PK_IOC_MAGIC	'K'
#define PK_IOC_LOAD	_IOW(PK_IOC_MAGIC, 1, struct pk_load)
#define PK_IOC_GO	_IO(PK_IOC_MAGIC, 2)
#define PK_IOC_UNLOAD	_IO(PK_IOC_MAGIC, 3)
#endif
