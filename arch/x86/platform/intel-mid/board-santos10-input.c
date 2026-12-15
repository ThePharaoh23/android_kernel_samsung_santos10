/* arch/x86/platform/intel-mid/board-santos10-input.c
 *
 * Copyright (C) 2013 Samsung Electronics Co, Ltd.
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#include <linux/kernel.h>
#include <linux/input.h>
#include <linux/gpio.h>
#include <linux/gpio_event.h>
#include <linux/delay.h>
#include <linux/platform_device.h>
#include <linux/platform_data/sec_ts.h>
#include <linux/hrtimer.h>
#include <linux/ktime.h>
#include <linux/spinlock.h>

#include <linux/input/atmel_mxt1188s.h>

#include "sec_libs/sec_common.h"
#include "sec_libs/sec_debug.h"
#include "board-santos10.h"

enum {
	GPIO_EXT_WAKE = 0,
};

static struct gpio keys_map_high_gpios[] __initdata = {
	[GPIO_EXT_WAKE] = {
		.label	= "EXT_WAKEUP",
	},
};

static struct gpio_event_direct_entry santos10_keypad_keys_map_high[] = {
	[GPIO_EXT_WAKE] = {
		.code	= KEY_POWER,
	},
};

static struct gpio_event_input_info santos10_keypad_keys_info_high = {
	.info.func		= gpio_event_input_func,
	.info.no_suspend	= true,
	.type			= EV_KEY,
	.keymap			= santos10_keypad_keys_map_high,
	.keymap_size		= ARRAY_SIZE(santos10_keypad_keys_map_high),
	.flags			= GPIOEDF_ACTIVE_HIGH,
	.debounce_time.tv64	= 3 * NSEC_PER_MSEC,
};

enum {
	GPIO_HOME_KEY = 0,
	GPIO_VOL_UP,
	GPIO_VOL_DN,
	GPIO_HALL_INT_N,
};

static struct gpio keys_map_low_gpios[] = {
	[GPIO_HOME_KEY] = {
		.label	= "HOME_KEY",
	},
	[GPIO_VOL_UP] = {
		.label	= "VOL_UP",
	},
	[GPIO_VOL_DN] = {
		.label	= "VOL_DN",
	},
};

static struct gpio_event_direct_entry santos10_keypad_keys_map_low[] = {
	[GPIO_HOME_KEY] = {
		.code	= KEY_HOMEPAGE,
	},
	[GPIO_VOL_UP] = {
		.code	= KEY_VOLUMEUP,
	},
	[GPIO_VOL_DN] = {
		.code	= KEY_VOLUMEDOWN,
	},
};

static struct gpio_event_input_info santos10_keypad_keys_info_low = {
	.info.func		= gpio_event_input_func,
	.info.no_suspend	= true,
	.type			= EV_KEY,
	.keymap			= santos10_keypad_keys_map_low,
	.keymap_size		= ARRAY_SIZE(santos10_keypad_keys_map_low),
	.debounce_time.tv64	= 3 * NSEC_PER_MSEC,
};

enum {
	GPIO_SW_FLIP = 0,
};

static struct gpio switches_map_high_gpios[] __initdata = {
	[GPIO_SW_FLIP] = {
		.label	= "HALL_INT_N",
	},
};

static struct gpio_event_direct_entry santos10_keypad_switches_map_low[] = {
	[GPIO_SW_FLIP] = {
		.code	= SW_LID,
	},
};

static struct gpio_event_input_info santos10_keypad_siwtches_info_high = {
	.info.func		= gpio_event_input_func,
	.info.no_suspend	= true,
	.type			= EV_SW,
	.keymap			= santos10_keypad_switches_map_low,
	.keymap_size		= ARRAY_SIZE(santos10_keypad_switches_map_low),
	.debounce_time.tv64	= 10 * NSEC_PER_MSEC,
};

static struct gpio_event_info *santos10_keypad_info[] = {
/* FIXME: power key driver of PMIC will be used.
 * we don't need to register this */
#if 0
	&sangos10_keypad_keys_info_high.info,
#endif
	&santos10_keypad_keys_info_low.info,
	&santos10_keypad_siwtches_info_high.info
};

static struct gpio_event_platform_data santos10_keypad_data = {
	.name		= "sec_key",
	.info		= santos10_keypad_info,
	.info_count	= ARRAY_SIZE(santos10_keypad_info),
};

static struct platform_device santos10_keypad_device = {
	.name	= GPIO_EVENT_DEV_NAME,
	.id	= 0,
	.dev = {
		.platform_data = &santos10_keypad_data,
	},
};

void __init sec_santos10_input_init_early(void)
{
	unsigned int i;

	for (i = 0; i < ARRAY_SIZE(keys_map_high_gpios); i++)
		santos10_keypad_keys_map_high[i].gpio =
			get_gpio_by_name(keys_map_high_gpios[i].label);

	for (i = 0; i < ARRAY_SIZE(keys_map_low_gpios); i++)
		santos10_keypad_keys_map_low[i].gpio =
			get_gpio_by_name(keys_map_low_gpios[i].label);

	for (i = 0; i < ARRAY_SIZE(switches_map_high_gpios); i++)
		santos10_keypad_switches_map_low[i].gpio =
			get_gpio_by_name(switches_map_high_gpios[i].label);

	if (sec_debug_get_level()) {
		santos10_keypad_keys_info_high.flags |= GPIOEDF_PRINT_KEYS;
		santos10_keypad_keys_info_low.flags |= GPIOEDF_PRINT_KEYS;
		santos10_keypad_siwtches_info_high.flags |= GPIOEDF_PRINT_KEYS;
	}

	platform_device_register(&santos10_keypad_device);
}

static ssize_t sec_key_pressed_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	unsigned int key_press_status = 0;
	unsigned int i;

	for (i = 0; i < ARRAY_SIZE(santos10_keypad_keys_map_high); i++) {
		if (unlikely
		    ((int)santos10_keypad_keys_map_high[i].gpio < 0))
			continue;
		key_press_status |=
		    ((!!gpio_get_value(santos10_keypad_keys_map_high[i].gpio)
		      << i));
	}

	for (i = 0; i < ARRAY_SIZE(santos10_keypad_keys_map_low); i++) {
		if (unlikely
		    ((int)santos10_keypad_keys_map_low[i].gpio < 0))
			continue;
		key_press_status |=
		    ((!gpio_get_value(santos10_keypad_keys_map_low[i].gpio)
		      << (i + ARRAY_SIZE(santos10_keypad_keys_map_high))));
	}

	return sprintf(buf, "%u\n", key_press_status);
}

static ssize_t hall_detect_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	int gpio = santos10_keypad_switches_map_low[GPIO_SW_FLIP].gpio;
	bool state;

	if (gpio < 0) {
		pr_err("Couldn't find hall IC gpio.\n");
		return 0;
	}

	state = !gpio_get_value(gpio);
	pr_info("hall ic: sysfs state: %s\n", state ? "CLOSE" : "OPEN");

	return sprintf(buf, state ? "CLOSE\n" : "OPEN\n");
}

static DEVICE_ATTR(sec_key_pressed, S_IRUGO, sec_key_pressed_show, NULL);
static DEVICE_ATTR(hall_detect, S_IRUGO, hall_detect_show, NULL);

static int __init santos10_create_sec_key_dev(void)
{
	struct device *sec_key;
	static dev_t key;

	sec_key = device_create(sec_class, NULL, key, NULL, "sec_key");
	if (unlikely(!sec_key)) {
		pr_err("(%s): failed to create sysfs (sec_key)!\n",
				__func__);
		return -ENOMEM;
	}

	if (device_create_file(sec_key, &dev_attr_sec_key_pressed) < 0) {
		pr_err("(%s): failed to create device file (sec_key)!\n",
				__func__);
		device_destroy(sec_class, key);
		return -ENOMEM;
	}

	if (device_create_file(sec_key, &dev_attr_hall_detect) < 0) {
		pr_err("(%s): failed to create device file (hall_detect)!\n",
				__func__);
		device_destroy(sec_class, key);
		return -ENOMEM;
	}

	return 0;
}

/* rootfs_initcall */
int __init sec_santos10_button_init(void)
{
	unsigned int i;
	int err;

	for (i = 0; i < ARRAY_SIZE(keys_map_high_gpios); i++) {
		if (santos10_keypad_keys_map_high[i].code != KEY_POWER)
			continue;
		keys_map_high_gpios[i].gpio =
			get_gpio_by_name(keys_map_high_gpios[i].label);
		if ((int)keys_map_high_gpios[i].gpio < 0)
			continue;
		err = gpio_request_one(keys_map_high_gpios[i].gpio,
				GPIOF_IN, keys_map_high_gpios[i].label);
		if (unlikely(err))
			pr_warning("(%s): can't request %s(%d)!\n", __func__,
				keys_map_high_gpios[i].label,
				keys_map_high_gpios[i].gpio);
	}

	santos10_create_sec_key_dev();

	return 0;
}

/* touch device */
enum {
	GPIO_TOUCH_EN = 0,
	GPIO_TOUCH_EN2,
	GPIO_TOUCH_RST,
	GPIO_TOUCH_nINT,
};

static struct gpio tsp_gpios[] = {
	[GPIO_TOUCH_EN] = {
		.flags = GPIOF_OUT_INIT_LOW,
		.label = "TSP_LDO_ON",
	},
	[GPIO_TOUCH_EN2] = {
		.flags = GPIOF_OUT_INIT_LOW,
		.label = "TSP_SW3_EN",
	},
	[GPIO_TOUCH_RST] = {
		.flags = GPIOF_OUT_INIT_LOW,
		.label = "TSP_RST",
	},
	[GPIO_TOUCH_nINT] = {
		.flags = GPIOF_IN,
		.label = "TSP_INT",
	},
};

static void santos10_syna_set_power(bool on)
{
	if (on) {
		pr_info("tsp: power on.\n");
		gpio_set_value(tsp_gpios[GPIO_TOUCH_EN].gpio, 1);
		mdelay(300);
	} else {
		pr_info("tsp: power off.\n");
		gpio_set_value(tsp_gpios[GPIO_TOUCH_EN].gpio, 0);
		mdelay(50);
	}
}

static void santos10_atmel_set_power(bool on)
{
	if (on) {
		gpio_set_value(tsp_gpios[GPIO_TOUCH_EN].gpio, 1);
		msleep(20);
		gpio_set_value(tsp_gpios[GPIO_TOUCH_EN2].gpio, 1);
		msleep(20);
		gpio_set_value(tsp_gpios[GPIO_TOUCH_RST].gpio, 1);
		msleep(150);
	} else {
		gpio_set_value(tsp_gpios[GPIO_TOUCH_EN2].gpio, 0);
		gpio_set_value(tsp_gpios[GPIO_TOUCH_EN].gpio, 0);
		gpio_set_value(tsp_gpios[GPIO_TOUCH_RST].gpio, 0);
		msleep(50);
	}
}

static int santos10_platform_init(void)
{
	return gpio_request_array(tsp_gpios, ARRAY_SIZE(tsp_gpios));
}

static int santos10_platform_deinit(void)
{
	gpio_free_array(tsp_gpios, ARRAY_SIZE(tsp_gpios));

	return 0;
}

#include <linux/input/synaptics.h>

static struct synaptics_fw_info santos10_tsp_fw_info = {
	.vendor			= "SY",
};

static struct sec_ts_platform_data santos10_synaptics_ts_pdata = {
	.fw_info		= &santos10_tsp_fw_info,
	.x_channel_no		= 1,	/* X channel line */
	.y_channel_no		= 1,	/* Y channel line */
	.x_pixel_size		= 1279,
	.y_pixel_size		= 799,
	.pivot			= false,
	.set_power		= santos10_syna_set_power,
	.platform_init		= santos10_platform_init,
	.platform_deinit	= santos10_platform_deinit,
};

void *santos10_synaptics_ts_platform_data(void *info)
{
	struct i2c_board_info *i2c_info = info;
	unsigned int i;

	for (i = 0; i < ARRAY_SIZE(tsp_gpios); i++)
		tsp_gpios[i].gpio = get_gpio_by_name(tsp_gpios[i].label);

	if (sec_board_id == sec_id_santos103g)
		santos10_synaptics_ts_pdata.model_name = "P5200";
	else if (sec_board_id == sec_id_santos10wifi)
		santos10_synaptics_ts_pdata.model_name = "P5210";
	else if (sec_board_id == sec_id_santos10lte)
		santos10_synaptics_ts_pdata.model_name = "P5220"; /* NEED A CHECK */
	else
		santos10_synaptics_ts_pdata.model_name = NULL;

	santos10_synaptics_ts_pdata.i2c_address = (u16)i2c_info->addr;
	santos10_synaptics_ts_pdata.gpio_en = tsp_gpios[GPIO_TOUCH_EN].gpio;
	santos10_synaptics_ts_pdata.gpio_irq = tsp_gpios[GPIO_TOUCH_nINT].gpio;
	santos10_synaptics_ts_pdata.fw_name = "synaptics/p5100.fw";

	return &santos10_synaptics_ts_pdata;
}

static struct touch_key santos10_touch_keys[] = {
	{
		.name = "dummy_home1",
		.code = KEY_DUMMY_HOME1,
		.mask = 0x01,
		.dummy = true,
	},
	{
		.name = "dummy_home2",
		.code = KEY_DUMMY_HOME2,
		.mask = 0x02,
		.dummy = true,
	},
	{
		.name = "dummy_menu",
		.code = KEY_DUMMY_MENU,
		.mask = 0x04,
		.dummy = true,
	},
	{
		.name = "dummy_back",
		.code = KEY_DUMMY_BACK,
		.mask = 0x08,
		.dummy = true,
	},
	{
		.name = "menu",
		.code = KEY_MENU,
		.mask = 0x10,
		.dummy = false,
	},
	{
		.name = "back",
		.code = KEY_BACK,
		.mask = 0x20,
		.dummy = false,
	},
};

/* touch key led */
enum {
	GPIO_TSK_EN = 0,
};

static struct gpio keyled_gpios[] = {
	[GPIO_TSK_EN] = {
		.flags = GPIOF_OUT_INIT_LOW,
		.label = "TOUCHKEY_LED_EN",
	}
};

#define KEYLED_PWM_PERIOD_US	5000

static DEFINE_SPINLOCK(keyled_lock);
static struct hrtimer keyled_timer;
static bool keyled_timer_initialized;
static int keyled_fade_in_ms = 125;
static int keyled_fade_out_ms = 250;
static int keyled_max_brightness = 100;
static bool keyled_is_on;
static int keyled_cur_level;
static int keyled_target_level;
static bool keyled_phase_high;
static int keyled_last_on_us;

static enum hrtimer_restart keyled_pwm_timer_fn(struct hrtimer *timer)
{
	unsigned long flags;
	enum hrtimer_restart ret = HRTIMER_RESTART;

	spin_lock_irqsave(&keyled_lock, flags);

	if (!keyled_phase_high) {
		int fade_ms = (keyled_target_level > keyled_cur_level) ?
			keyled_fade_in_ms : keyled_fade_out_ms;
		int step = (fade_ms > 0) ?
			max(1, KEYLED_PWM_PERIOD_US / fade_ms) : 1000;
		int duty, on_us;

		if (fade_ms <= 0) {
			keyled_cur_level = keyled_target_level;
		} else if (keyled_cur_level < keyled_target_level) {
			keyled_cur_level = min(keyled_target_level,
					keyled_cur_level + step);
		} else if (keyled_cur_level > keyled_target_level) {
			keyled_cur_level = max(keyled_target_level,
					keyled_cur_level - step);
		}

		if (keyled_cur_level == keyled_target_level &&
		    (keyled_target_level == 0 || keyled_target_level >= 1000)) {
			gpio_set_value(keyled_gpios[GPIO_TSK_EN].gpio,
				keyled_target_level > 0 ? 1 : 0);
			keyled_phase_high = false;
			ret = HRTIMER_NORESTART;
			goto out;
		}

		/* Quadratic perceptual gamma curve */
		duty = (keyled_cur_level * keyled_cur_level) / 1000;
		on_us = (duty * KEYLED_PWM_PERIOD_US) / 1000;
		if (on_us < 150)
			on_us = 150;
		else if (on_us > KEYLED_PWM_PERIOD_US - 150)
			on_us = KEYLED_PWM_PERIOD_US - 150;

		keyled_last_on_us = on_us;
		gpio_set_value(keyled_gpios[GPIO_TSK_EN].gpio, 1);
		keyled_phase_high = true;
		hrtimer_forward_now(timer, ns_to_ktime((u64)on_us * 1000ULL));
	} else {
		int off_us = KEYLED_PWM_PERIOD_US - keyled_last_on_us;

		gpio_set_value(keyled_gpios[GPIO_TSK_EN].gpio, 0);
		keyled_phase_high = false;
		hrtimer_forward_now(timer, ns_to_ktime((u64)off_us * 1000ULL));
	}

out:
	spin_unlock_irqrestore(&keyled_lock, flags);
	return ret;
}

static void keyled_apply_target_locked(void)
{
	int target = keyled_is_on ? (keyled_max_brightness * 10) : 0;
	int fade_ms = keyled_is_on ? keyled_fade_in_ms : keyled_fade_out_ms;

	keyled_target_level = target;

	if (!keyled_timer_initialized) {
		keyled_cur_level = target;
		keyled_phase_high = false;
		gpio_set_value(keyled_gpios[GPIO_TSK_EN].gpio,
			target > 0 ? 1 : 0);
		return;
	}

	if (fade_ms <= 0)
		keyled_cur_level = target;

	if (keyled_cur_level == target && (target == 0 || target >= 1000)) {
		hrtimer_try_to_cancel(&keyled_timer);
		keyled_phase_high = false;
		gpio_set_value(keyled_gpios[GPIO_TSK_EN].gpio,
			target > 0 ? 1 : 0);
	} else if (!hrtimer_active(&keyled_timer)) {
		keyled_phase_high = false;
		hrtimer_start(&keyled_timer, ns_to_ktime(100000ULL),
			HRTIMER_MODE_REL);
	}
}

static void santos10_keyled_set_power(bool on)
{
	unsigned long flags;

	spin_lock_irqsave(&keyled_lock, flags);
	keyled_is_on = on;
	keyled_apply_target_locked();
	spin_unlock_irqrestore(&keyled_lock, flags);
}

static struct sec_ts_platform_data santos10_mxt1188s_ts_pdata = {
	.fw_name		= "atmel/p5200.fw",
	.ext_fw_name		= "/mnt/sdcard/p5200.fw",
	.x_channel_no		= 27,	/* X channel line */
	.y_channel_no		= 43,	/* Y channel line */
				/* Y 44 line is attached to touch keys */
	.x_pixel_size		= 4095,
	.y_pixel_size		= 4095,
	.key			= santos10_touch_keys,
	.key_size		= ARRAY_SIZE(santos10_touch_keys),
	.set_power		= santos10_atmel_set_power,
	.platform_init		= santos10_platform_init,
	.platform_deinit	= santos10_platform_deinit,
	.keyled_set_power	= santos10_keyled_set_power,
};

void *santos10_mxt1188s_ts_platform_data(void *info)
{
	struct i2c_board_info *i2c_info = info;
	unsigned int i;

	for (i = 0; i < ARRAY_SIZE(tsp_gpios); i++)
		tsp_gpios[i].gpio = get_gpio_by_name(tsp_gpios[i].label);

	if (sec_board_id == sec_id_santos103g)
		santos10_mxt1188s_ts_pdata.model_name = "P5200";
	else if (sec_board_id == sec_id_santos10wifi)
		santos10_mxt1188s_ts_pdata.model_name = "P5210";
	else if (sec_board_id == sec_id_santos10lte)
		santos10_mxt1188s_ts_pdata.model_name = "P5220";
	else
		santos10_mxt1188s_ts_pdata.model_name = NULL;

	santos10_mxt1188s_ts_pdata.i2c_address = (u16)i2c_info->addr;
	santos10_mxt1188s_ts_pdata.gpio_en = tsp_gpios[GPIO_TOUCH_EN].gpio;
	santos10_mxt1188s_ts_pdata.gpio_irq = tsp_gpios[GPIO_TOUCH_nINT].gpio;
	santos10_mxt1188s_ts_pdata.log_on =
					sec_debug_get_level() ? true : false;

	return &santos10_mxt1188s_ts_pdata;
}

#if defined(CONFIG_TOUCHSCREEN_SEC_FACTORY_TEST)

enum {
	KEY_DUMMY_HOME2_OFFSET = 0,
	KEY_DUMMY_HOME1_OFFSET,
	KEY_DUMMY_MENU_OFFSET,
	KEY_DUMMY_BACK_OFFSET,
	KEY_MENU_OFFSET,
	KEY_BACK_OFFSET,
};

static ssize_t touchkey_dummy1_show(struct device *dev,
				struct device_attribute *attr, char *buf)
{
	int data;

	data = get_key_raw_data(dev, KEY_DUMMY_MENU_OFFSET);

	return sprintf(buf, "%d\n", data);
}

static ssize_t touchkey_dummy3_show(struct device *dev,
				struct device_attribute *attr, char *buf)
{
	int data;

	data = get_key_raw_data(dev, KEY_DUMMY_HOME2_OFFSET);

	return sprintf(buf, "%d\n", data);
}

static ssize_t touchkey_dummy4_show(struct device *dev,
				struct device_attribute *attr, char *buf)
{
	int data;

	data = get_key_raw_data(dev, KEY_DUMMY_HOME1_OFFSET);

	return sprintf(buf, "%d\n", data);
}

static ssize_t touchkey_dummy6_show(struct device *dev,
				struct device_attribute *attr, char *buf)
{
	int data;

	data = get_key_raw_data(dev, KEY_DUMMY_BACK_OFFSET);

	return sprintf(buf, "%d\n", data);
}

static ssize_t touchkey_menu_show(struct device *dev,
				struct device_attribute *attr, char *buf)
{
	int data;

	data = get_key_raw_data(dev, KEY_MENU_OFFSET);

	return sprintf(buf, "%d\n", data);
}

static ssize_t touchkey_back_show(struct device *dev,
				struct device_attribute *attr, char *buf)
{
	int data;

	data = get_key_raw_data(dev, KEY_BACK_OFFSET);

	return sprintf(buf, "%d\n", data);
}

static DEVICE_ATTR(touchkey_dummy_btn1, S_IRUGO, touchkey_dummy1_show, NULL);
static DEVICE_ATTR(touchkey_dummy_btn3, S_IRUGO, touchkey_dummy3_show, NULL);
static DEVICE_ATTR(touchkey_dummy_btn4, S_IRUGO, touchkey_dummy4_show, NULL);
static DEVICE_ATTR(touchkey_dummy_btn6, S_IRUGO, touchkey_dummy6_show, NULL);
static DEVICE_ATTR(touchkey_menu, S_IRUGO, touchkey_menu_show, NULL);
static DEVICE_ATTR(touchkey_back, S_IRUGO, touchkey_back_show, NULL);
#endif

static int keyled_clamp_fade_ms(const char *buf, int *out_val)
{
	int val;

	if (kstrtoint(buf, 10, &val) < 0)
		return -EINVAL;
	if (val < 0)
		val = 0;
	else if (val > 1500)
		val = 1500;
	*out_val = val;
	return 0;
}

static ssize_t keyled_fade_in_ms_show(struct device *dev,
				struct device_attribute *attr, char *buf)
{
	unsigned long flags;
	int val;

	spin_lock_irqsave(&keyled_lock, flags);
	val = keyled_fade_in_ms;
	spin_unlock_irqrestore(&keyled_lock, flags);

	return sprintf(buf, "%d\n", val);
}

static ssize_t keyled_fade_in_ms_store(struct device *dev,
				struct device_attribute *attr,
				const char *buf, size_t count)
{
	unsigned long flags;
	int val;

	if (keyled_clamp_fade_ms(buf, &val) < 0)
		return -EINVAL;

	spin_lock_irqsave(&keyled_lock, flags);
	keyled_fade_in_ms = val;
	spin_unlock_irqrestore(&keyled_lock, flags);

	return count;
}

static ssize_t keyled_fade_out_ms_show(struct device *dev,
				struct device_attribute *attr, char *buf)
{
	unsigned long flags;
	int val;

	spin_lock_irqsave(&keyled_lock, flags);
	val = keyled_fade_out_ms;
	spin_unlock_irqrestore(&keyled_lock, flags);

	return sprintf(buf, "%d\n", val);
}

static ssize_t keyled_fade_out_ms_store(struct device *dev,
				struct device_attribute *attr,
				const char *buf, size_t count)
{
	unsigned long flags;
	int val;

	if (keyled_clamp_fade_ms(buf, &val) < 0)
		return -EINVAL;

	spin_lock_irqsave(&keyled_lock, flags);
	keyled_fade_out_ms = val;
	spin_unlock_irqrestore(&keyled_lock, flags);

	return count;
}

static ssize_t keyled_fade_ms_show(struct device *dev,
				struct device_attribute *attr, char *buf)
{
	return keyled_fade_out_ms_show(dev, attr, buf);
}

static ssize_t keyled_fade_ms_store(struct device *dev,
				struct device_attribute *attr,
				const char *buf, size_t count)
{
	unsigned long flags;
	int val;

	if (keyled_clamp_fade_ms(buf, &val) < 0)
		return -EINVAL;

	spin_lock_irqsave(&keyled_lock, flags);
	keyled_fade_in_ms = val;
	keyled_fade_out_ms = val;
	spin_unlock_irqrestore(&keyled_lock, flags);

	return count;
}

static DEVICE_ATTR(fade_in_ms, S_IRUGO | S_IWUSR | S_IWGRP,
		keyled_fade_in_ms_show, keyled_fade_in_ms_store);
static DEVICE_ATTR(fade_out_ms, S_IRUGO | S_IWUSR | S_IWGRP,
		keyled_fade_out_ms_show, keyled_fade_out_ms_store);
static DEVICE_ATTR(fade_ms, S_IRUGO | S_IWUSR | S_IWGRP,
		keyled_fade_ms_show, keyled_fade_ms_store);

static ssize_t keyled_max_brightness_show(struct device *dev,
				struct device_attribute *attr, char *buf)
{
	unsigned long flags;
	int val;

	spin_lock_irqsave(&keyled_lock, flags);
	val = keyled_max_brightness;
	spin_unlock_irqrestore(&keyled_lock, flags);

	return sprintf(buf, "%d\n", val);
}

static ssize_t keyled_max_brightness_store(struct device *dev,
				struct device_attribute *attr,
				const char *buf, size_t count)
{
	unsigned long flags;
	int val;

	if (kstrtoint(buf, 10, &val) < 0)
		return -EINVAL;
	if (val < 0)
		val = 0;
	else if (val > 100)
		val = 100;

	spin_lock_irqsave(&keyled_lock, flags);
	keyled_max_brightness = val;
	if (keyled_is_on)
		keyled_apply_target_locked();
	spin_unlock_irqrestore(&keyled_lock, flags);

	return count;
}

static DEVICE_ATTR(max_brightness, S_IRUGO | S_IWUSR | S_IWGRP,
		keyled_max_brightness_show, keyled_max_brightness_store);

static struct attribute *touchkey_attributes[] = {
	&dev_attr_fade_in_ms.attr,
	&dev_attr_fade_out_ms.attr,
	&dev_attr_fade_ms.attr,
	&dev_attr_max_brightness.attr,
#if defined(CONFIG_TOUCHSCREEN_SEC_FACTORY_TEST)
	&dev_attr_touchkey_dummy_btn1.attr,
	&dev_attr_touchkey_dummy_btn3.attr,
	&dev_attr_touchkey_dummy_btn4.attr,
	&dev_attr_touchkey_dummy_btn6.attr,
	&dev_attr_touchkey_menu.attr,
	&dev_attr_touchkey_back.attr,
#endif
	NULL,
};

static struct attribute_group touchkey_attr_group = {
	.attrs = touchkey_attributes,
};

static int __init santos10_create_keyled_dev(void)
{
	static dev_t keyled;

	santos10_mxt1188s_ts_pdata.key_dev =
		device_create(sec_class, NULL, keyled, NULL, "sec_touchkey");

	if (unlikely(!santos10_mxt1188s_ts_pdata.key_dev)) {
		pr_err("%s: failed to create sysfs (sec_touchkey)!\n",
								__func__);
		return -ENOMEM;
	}

	if (sysfs_create_group(&santos10_mxt1188s_ts_pdata.key_dev->kobj,
							&touchkey_attr_group)) {
		pr_err("%s: Failed to create sysfs (touchkey_attr_group)!\n",
								__func__);
		device_destroy(sec_class, keyled);
		return -ENOMEM;
	}

	return 0;
}

/* late initcall */
int __init sec_santos10_keyled_init(void)
{
	unsigned int i;
	int err;

	for (i = 0; i < ARRAY_SIZE(keyled_gpios); i++)
		keyled_gpios[i].gpio = get_gpio_by_name(keyled_gpios[i].label);

	err = gpio_request_array(keyled_gpios, ARRAY_SIZE(keyled_gpios));
	if (unlikely(err))
		return -ENODEV;

	hrtimer_init(&keyled_timer, CLOCK_MONOTONIC, HRTIMER_MODE_REL);
	keyled_timer.function = keyled_pwm_timer_fn;
	keyled_timer_initialized = true;

	santos10_create_keyled_dev();

	return 0;
}
