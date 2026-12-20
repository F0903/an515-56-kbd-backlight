# Keyboard backlight driver for the Acer Nitro 5 AN515-56

A small Linux kernel module that adds software control of the keyboard
backlight on the Acer Nitro 5 AN515-56 with the **single-colour (red)**
keyboard. It shows up as `/sys/class/leds/acer::kbd_backlight` with levels 0
to 4, so desktops such as KDE Plasma can show a brightness slider.

It only loads on a laptop that reports itself as "Nitro AN515-56". It has been
tested on one machine (BIOS V1.10). Use it at your own risk: it writes directly
to the laptop's embedded controller (EC).

## Install (Arch Linux, with DKMS)

Install `dkms` and the headers for your kernel, then:

    sudo dkms add .
    sudo dkms install an515-kbdlight/1.2
    sudo modprobe an515_kbdlight

It then loads by itself at boot, and DKMS rebuilds it after kernel updates.

## Remove

    sudo modprobe -r an515_kbdlight
    sudo dkms remove an515-kbdlight/1.2 --all
    sudo rm -r /usr/src/an515-kbdlight-1.2

## How it works

The level is one byte in the EC, at offset 0x31 (`KBLK` in the DSDT), reached
through the memory window at 0xFE0B0800 that the DSDT declares. It was found by
comparing read-only snapshots of that window at each backlight level.

Acer's WMI function for the keyboard backlight (`SetGamingKBBacklight`) accepts
and stores values on this machine, but the light does not change. It also sets
an EC flag (`PSEE`). While that flag was set, the EC sent extra key codes for
the backlight keys, and the screen brightness could drop to 0. This driver does
not use that function.

## Known limits

- The keyboard's own backlight keys send no event, so the driver checks the
  level about twice a second. A slider can lag slightly behind the keys.
- The RGB version of the keyboard has not been tested.

## License

GPL-2.0
