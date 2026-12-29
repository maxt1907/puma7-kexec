# Out-of-tree build against the tree prepared by ../scripts/prepare.sh.
KDIR ?= $(CURDIR)/../build/linux
MAKEFLAGS_K := ARCH=i386 CROSS_COMPILE= CC=gcc HOSTCC=gcc KCONFIG_CONFIG=.config KCFLAGS="-fcommon -Wno-error"

modules:
	$(MAKE) -C $(KDIR) M=$(CURDIR) $(MAKEFLAGS_K) modules
clean:
	$(MAKE) -C $(KDIR) M=$(CURDIR) $(MAKEFLAGS_K) clean
