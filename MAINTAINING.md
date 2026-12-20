# Maintaining this driver

| File | Purpose |
|---|---|
| `an515_kbdlight.c` | The driver |
| `Makefile` | Builds it; adds `LLVM=1` if the kernel was built with clang |
| `dkms.conf` | Name and version for DKMS |

## Change and test

    make                                  # build an515_kbdlight.ko
    modinfo ./an515_kbdlight.ko           # check version and target kernel
    sudo modprobe -r an515_kbdlight       # unload the installed version
    sudo insmod ./an515_kbdlight.ko       # load the new build until restart
    journalctl -k -b | grep an515         # check for errors
    make clean                            # remove the build files

Optional style check, from a kernel source tree:

    scripts/checkpatch.pl --no-tree -f /path/to/an515_kbdlight.c

## Release a new version

Change the version in three places: `MODULE_VERSION` in `an515_kbdlight.c`,
`PACKAGE_VERSION` in `dkms.conf`, and the commands in `README.md`.

Then replace the installed version (OLD and NEW are version numbers):

    sudo modprobe -r an515_kbdlight
    sudo dkms remove an515-kbdlight/OLD --all
    sudo rm -r /usr/src/an515-kbdlight-OLD
    sudo dkms add .
    sudo dkms install an515-kbdlight/NEW
    sudo modprobe an515_kbdlight

DKMS builds from its own copy in `/usr/src`, so changes here have no effect on
the installed driver until this is done.

## If it stops working after a kernel update

    dkms status                     # installed for the running kernel?
    uname -r                        # the running kernel
    sudo dkms autoinstall           # try building again
    cat /var/lib/dkms/an515-kbdlight/VERSION/build/make.log

Usual causes are missing kernel headers (they must match the kernel version) or
a kernel function that changed. For the second, start with the first `error:`
line in the log.

## Check that it is running

    cat /sys/module/an515_kbdlight/version
    cat /sys/class/leds/acer::kbd_backlight/brightness

## Safety rules

- Keep the laptop model (DMI) check.
- Never write to any EC address other than 0x31. Other bytes in that memory are
  used for things such as temperatures and fans.
