// SPDX-License-Identifier: GPL-2.0
/*
 * Keyboard backlight LED device for the Acer Nitro AN515-56 with the
 * single-colour keyboard. The level (0-4) is the EC byte at 0x31 (KBLK in the
 * DSDT), reached through the memory window that the DSDT declares.
 *
 * The keyboard's own backlight keys change that byte without telling the OS,
 * so it is polled and changes are reported through brightness_hw_changed.
 */
#define pr_fmt(fmt) KBUILD_MODNAME ": " fmt

#include <linux/dmi.h>
#include <linux/err.h>
#include <linux/io.h>
#include <linux/leds.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/spinlock.h>
#include <linux/workqueue.h>

#define EC_WINDOW	0xFE0B0800
#define EC_KBLK		0x31
#define KBLK_MAX	4
#define POLL_MS		500

static struct platform_device *pdev;
static void __iomem *kblk;
static u8 last_level;
static DEFINE_SPINLOCK(kblk_lock);	/* protects the EC byte and last_level */

static void kbdlight_poll(struct work_struct *work);
static DECLARE_DEFERRABLE_WORK(poll_work, kbdlight_poll);

static enum led_brightness kbdlight_get(struct led_classdev *cdev)
{
	return min_t(u8, readb(kblk), KBLK_MAX);
}

static void kbdlight_set(struct led_classdev *cdev, enum led_brightness value)
{
	u8 level = min_t(unsigned int, value, KBLK_MAX);
	unsigned long flags;

	spin_lock_irqsave(&kblk_lock, flags);
	writeb(level, kblk);
	last_level = level;
	spin_unlock_irqrestore(&kblk_lock, flags);
}

static struct led_classdev kbdlight_led = {
	.name = "acer::kbd_backlight",
	.max_brightness = KBLK_MAX,
	.flags = LED_BRIGHT_HW_CHANGED,
	.brightness_get = kbdlight_get,
	.brightness_set = kbdlight_set,
};

static void kbdlight_schedule(void)
{
	queue_delayed_work(system_freezable_power_efficient_wq, &poll_work,
			   msecs_to_jiffies(POLL_MS));
}

static void kbdlight_poll(struct work_struct *work)
{
	unsigned long flags;
	bool changed;
	u8 level;

	spin_lock_irqsave(&kblk_lock, flags);
	level = readb(kblk);
	changed = level <= KBLK_MAX && level != last_level;
	if (changed)
		last_level = level;
	spin_unlock_irqrestore(&kblk_lock, flags);

	if (changed)
		led_classdev_notify_brightness_hw_changed(&kbdlight_led, level);

	kbdlight_schedule();
}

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
	last_level = level;

	/* systemd only saves and restores the level if the LED has a parent */
	pdev = platform_device_register_simple("an515-kbdlight",
					       PLATFORM_DEVID_NONE, NULL, 0);
	if (IS_ERR(pdev)) {
		ret = PTR_ERR(pdev);
		goto unmap;
	}

	ret = led_classdev_register(&pdev->dev, &kbdlight_led);
	if (ret)
		goto unregister;

	kbdlight_schedule();
	return 0;

unregister:
	platform_device_unregister(pdev);
unmap:
	iounmap(kblk);
	return ret;
}

static void __exit kbdlight_exit(void)
{
	u8 level;

	cancel_delayed_work_sync(&poll_work);

	/* Unregistering switches the LED off, so put the level back */
	level = readb(kblk);
	led_classdev_unregister(&kbdlight_led);
	writeb(min_t(u8, level, KBLK_MAX), kblk);
	platform_device_unregister(pdev);
	iounmap(kblk);
}

module_init(kbdlight_init);
module_exit(kbdlight_exit);
MODULE_DESCRIPTION("Acer Nitro AN515-56 keyboard backlight");
MODULE_LICENSE("GPL");
MODULE_VERSION("1.2");
