obj-m := an515_kbdlight.o

KVER ?= $(shell uname -r)
KDIR ?= /lib/modules/$(KVER)/build
# Kernels built with clang, such as CachyOS's, need modules built with it too
LLVM_ARG := $(if $(shell grep -s '^CONFIG_CC_IS_CLANG=y' $(KDIR)/.config),LLVM=1)

all:
	$(MAKE) -C $(KDIR) M=$(CURDIR) $(LLVM_ARG) modules

clean:
	$(MAKE) -C $(KDIR) M=$(CURDIR) $(LLVM_ARG) clean
