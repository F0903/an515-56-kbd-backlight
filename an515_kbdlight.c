// SPDX-License-Identifier: GPL-2.0
/*
 * Keyboard backlight LED device for the Acer Nitro AN515-56 with the
 * single-colour keyboard. The level (0-4) is the EC byte at 0x31 (KBLK in the
 * DSDT), reached through the memory window that the DSDT declares.
 */
#define pr_fmt(fmt) KBUILD_MODNAME ": " fmt

#include <linux/dmi.h>
#include <linux/io.h>
#include <linux/leds.h>
#include <linux/module.h>

#define EC_WINDOW	0xFE0B0800
#define EC_KBLK		0x31
#define KBLK_MAX	4

static void __iomem *kblk;

static enum led_brightness kbdlight_get(struct led_classdev *cdev)
{
	return min_t(u8, readb(kblk), KBLK_MAX);
}

static void kbdlight_set(struct led_classdev *cdev, enum led_brightness value)
{
	writeb(min_t(unsigned int, value, KBLK_MAX), kblk);
}

static struct led_classdev kbdlight_led = {
	.name = "acer::kbd_backlight",
	.max_brightness = KBLK_MAX,
	.brightness_get = kbdlight_get,
	.brightness_set = kbdlight_set,
};

static const struct dmi_system_id kbdlight_dmi[] __initconst = {
	{
		.matches = {
			DMI_MATCH(DMI_SYS_VENDOR, "Acer"),
			DMI_EXACT_MATCH(DMI_PRODUCT_NAME, "Nitro AN515-56"),
		},
	},
	{ }
};
MODULE_DEVICE_TABLE(dmi, kbdlight_dmi);

static int __init kbdlight_init(void)
{
	u8 level;
	int ret;

	if (!dmi_check_system(kbdlight_dmi))
		return -ENODEV;

	kblk = ioremap(EC_WINDOW + EC_KBLK, 1);
	if (!kblk)
		return -ENOMEM;

	level = readb(kblk);
	if (level > KBLK_MAX) {
		pr_err("unexpected level 0x%02x\n", level);
		ret = -ENODEV;
		goto unmap;
	}

	ret = led_classdev_register(NULL, &kbdlight_led);
	if (ret)
		goto unmap;
	return 0;

unmap:
	iounmap(kblk);
	return ret;
}

static void __exit kbdlight_exit(void)
{
	/* Unregistering switches the LED off, so put the level back */
	u8 level = readb(kblk);

	led_classdev_unregister(&kbdlight_led);
	writeb(min_t(u8, level, KBLK_MAX), kblk);
	iounmap(kblk);
}

module_init(kbdlight_init);
module_exit(kbdlight_exit);
MODULE_DESCRIPTION("Acer Nitro AN515-56 keyboard backlight");
MODULE_LICENSE("GPL");
MODULE_VERSION("1.0");
