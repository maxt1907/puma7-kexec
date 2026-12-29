# Out-of-tree build against the prepared 3.12.59 device tree.
# NB: no -fcommon here — the vendor loader rejects COMMON symbols. The tree was
# already prepared (scripts/prepare.sh) with the host-gcc workarounds.
KDIR ?= ../build/linux
PWD  := $(shell pwd)

all:
	$(MAKE) -C $(KDIR) M=$(PWD) CROSS_COMPILE= CC=gcc HOSTCC=gcc modules

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean
