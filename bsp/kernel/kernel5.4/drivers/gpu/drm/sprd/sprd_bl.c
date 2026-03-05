// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (C) 2020 Unisoc Inc.
 */

#define pr_fmt(fmt) "sprd-backlight: " fmt

#include <linux/backlight.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/pwm.h>
#include <linux/gpio.h>
#include <soc/sprd/board.h>
#include "sprd_bl.h"
#include "sprd_dpu.h"

#define U_MAX_LEVEL	255
#define U_MIN_LEVEL	0
#if defined(CONFIG_BACKLIGHT_AW99703_IC)
extern int id_flag;
#endif

#ifdef ZCFG_KEY_HALL_ON_OFF_SCREEN_SUPPORT
bool gt_bl =0 ;
EXPORT_SYMBOL(gt_bl);
#endif

#if defined(ZCFG_ICNL9911_QUNCHUANG_BACKLIGHT_LEVEL)
bool lcd_is_icnl9911c_qunchuang = false;

void check_icnl9911c_id_from_cmdline(void)
{
	struct device_node *cmdline_node;
	const char *cmd_line;
	int ret;

	cmdline_node = of_find_node_by_path("/chosen");
	ret = of_property_read_string(cmdline_node, "bootargs", &cmd_line);
	if (ret < 0) {
		printk("Can't get the bootargs\n");
		return;
	}
	printk("check_icnl9911c_id_from_cmdline: cmd_line = %s\n", cmd_line);

	if (strstr(cmd_line, "lcd_id=ID991192"))
	{
		lcd_is_icnl9911c_qunchuang = false;
		printk("cmdline: enter icnl9911c_tianma\n");
	}
	else if (strstr(cmd_line, "lcd_id=ID991121"))
	{
		lcd_is_icnl9911c_qunchuang = true;
		printk("cmdline: enter incl9911c_qunchuang\n");
	}

}
#endif

void sprd_backlight_normalize_map(struct backlight_device *bd, u16 *level)
{
	struct sprd_backlight *bl = bl_get_data(bd);

	if (!bl->num) {
		*level = DIV_ROUND_CLOSEST_ULL((bl->max_level - bl->min_level) *
			(bd->props.brightness - U_MIN_LEVEL),
			U_MAX_LEVEL - U_MIN_LEVEL) + bl->min_level;
	} else
		*level = bl->levels[bd->props.brightness];
}

int sprd_cabc_backlight_update(struct backlight_device *bd)
{
	struct sprd_backlight *bl = bl_get_data(bd);
	struct pwm_state state;
	u64 duty_cycle;

	mutex_lock(&bd->update_lock);

	if (bd->props.power != FB_BLANK_UNBLANK ||
	    bd->props.fb_blank != FB_BLANK_UNBLANK ||
	    bd->props.state & BL_CORE_FBBLANK) {
		mutex_unlock(&bd->update_lock);
		return 0;
	}

	pr_debug("cabc brightness level: %u\n", bl->cabc_level);

	pwm_get_state(bl->pwm, &state);
	duty_cycle = bl->cabc_level * state.period;
	do_div(duty_cycle, bl->scale);
	state.duty_cycle = duty_cycle;
	pwm_apply_state(bl->pwm, &state);

	mutex_unlock(&bd->update_lock);

	return 0;
}

#if defined(CONFIG_BACKLIGHT_AW99703_IC)
extern int chargepump_set_backlight_level(unsigned int level);
extern int ktd3137_set_brightness_level(unsigned int level);		
#endif
static int sprd_pwm_backlight_update(struct backlight_device *bd)
{
	struct sprd_backlight *bl = bl_get_data(bd);
	struct pwm_state state;
	u64 duty_cycle;
	u16 level;

	sprd_backlight_normalize_map(bd, &level);
#if defined(ZCFG_ICNL9911_QUNCHUANG_BACKLIGHT_LEVEL)
	if (lcd_is_icnl9911c_qunchuang) {
		level = (level * ZCFG_ICNL9911_QUNCHUANG_BACKLIGHT_LEVEL)/100;
	} else {
#if defined(ZCFG_PWM_BACKLIGHTNESS_LEVEL)
		level = (level * ZCFG_PWM_BACKLIGHTNESS_LEVEL)/100;
#endif
	}
#else
#if defined(ZCFG_PWM_BACKLIGHTNESS_LEVEL)
		level = (level * ZCFG_PWM_BACKLIGHTNESS_LEVEL)/100;
#endif
#endif

	if (bd->props.power != FB_BLANK_UNBLANK ||
	    bd->props.fb_blank != FB_BLANK_UNBLANK ||
	    bd->props.state & BL_CORE_FBBLANK)
		level = 0;

	pwm_get_state(bl->pwm, &state);
#if defined(CONFIG_BACKLIGHT_AW99703_IC)
	if((id_flag == 2) && (level == 1820)){
		level =1700;
	}
#endif
	if (level > 0) {
#if defined(ZCFG_MK_BRIGHT_EN_USE_GPIO)
		if(bl->bl_en_gpio){
			gpio_direction_output(bl->bl_en_gpio,true);
			if(id_flag == 2)
			{
			msleep(1);
			}
		}
#endif
		if (bl->cabc_en)
			duty_cycle = DIV_ROUND_CLOSEST_ULL(bl->cabc_level *
				level, bl->cabc_refer_level);
		else
			duty_cycle = level;

		pr_debug("pwm brightness level: %llu\n", duty_cycle);

#ifdef ZCFG_KEY_HALL_ON_OFF_SCREEN_SUPPORT
		gt_bl=1;
#endif
		
#if defined(CONFIG_BACKLIGHT_AW99703_IC)
	if(id_flag == 2){
		ktd3137_set_brightness_level(duty_cycle);
	}else if(id_flag == 1){
		chargepump_set_backlight_level(duty_cycle);
	}	
#endif
		duty_cycle *= state.period;
		do_div(duty_cycle, bl->scale);
		state.duty_cycle = duty_cycle;
		state.enabled = true;
	} else {
		pr_debug("pwm brightness level: %u\n", level);

#ifdef ZCFG_KEY_HALL_ON_OFF_SCREEN_SUPPORT	
		gt_bl=0;
#endif	

#if defined(CONFIG_BACKLIGHT_AW99703_IC)
	if(id_flag == 2){
		ktd3137_set_brightness_level(level);
	}else if(id_flag == 1){
		chargepump_set_backlight_level(level);
	}
#endif
		state.duty_cycle = 0;
		state.enabled = false;
	}
	pwm_apply_state(bl->pwm, &state);

	return 0;
}

static const struct backlight_ops sprd_backlight_ops = {
	.update_status = sprd_pwm_backlight_update,
};

static int sprd_backlight_parse_dt(struct device *dev,
			struct sprd_backlight *bl)
{
	struct device_node *node = dev->of_node;
	struct property *prop;
	u32 value;
	int length;
	int ret;

	if (!node)
		return -ENODEV;

	/* determine the number of brightness levels */
	prop = of_find_property(node, "brightness-levels", &length);
	if (prop) {
		bl->num = length / sizeof(u32);

		/* read brightness levels from DT property */
		if (bl->num > 0) {
			size_t size = sizeof(*bl->levels) * bl->num;

			bl->levels = devm_kzalloc(dev, size, GFP_KERNEL);
			if (!bl->levels)
				return -ENOMEM;

			ret = of_property_read_u32_array(node,
							"brightness-levels",
							bl->levels, bl->num);
			if (ret < 0)
				return ret;
		}
	}

	ret = of_property_read_u32(node, "sprd,max-brightness-level", &value);
	if (!ret)
		bl->max_level = value;
	else
		bl->max_level = 255;

	ret = of_property_read_u32(node, "sprd,min-brightness-level", &value);
	if (!ret)
		bl->min_level = value;
	else
		bl->min_level = 0;

	ret = of_property_read_u32(node, "default-brightness-level", &value);
	if (!ret)
		bl->dft_level = value;
	else
		bl->dft_level = 25;

	ret = of_property_read_u32(node, "sprd,brightness-scale",
				   &value);
	if (!ret)
		bl->scale = value;
	else
		bl->scale = bl->max_level;
#if defined(ZCFG_MK_BRIGHT_EN_USE_GPIO)
	ret = of_property_read_u32(node, "sprd,bl-en_gpio", &value);
	if (!ret){
		bl->bl_en_gpio = value;
		gpio_request(bl->bl_en_gpio, NULL);
	}
	else
		bl->bl_en_gpio = 0;
#endif

	return 0;
}

static int sprd_backlight_probe(struct platform_device *pdev)
{
	struct backlight_device *bd;
	struct pwm_state state;
	struct sprd_backlight *bl;
	int div, ret;

	bl = devm_kzalloc(&pdev->dev,
			sizeof(struct sprd_backlight), GFP_KERNEL);
	if (!bl)
		return -ENOMEM;

	ret = sprd_backlight_parse_dt(&pdev->dev, bl);
	if (ret < 0) {
		dev_err(&pdev->dev, "failed to parse sprd backlight\n");
		return ret;
	}
	
#if defined(ZCFG_ICNL9911_QUNCHUANG_BACKLIGHT_LEVEL)
	check_icnl9911c_id_from_cmdline();
#endif

	bl->pwm = devm_pwm_get(&pdev->dev, NULL);
	if (IS_ERR(bl->pwm)) {
		ret = PTR_ERR(bl->pwm);
		if (ret != -EPROBE_DEFER)
			dev_err(&pdev->dev, "unable to request PWM\n");
		return ret;
	}

	pwm_init_state(bl->pwm, &state);

	ret = pwm_apply_state(bl->pwm, &state);
	if (ret) {
		dev_err(&pdev->dev, "failed to apply initial PWM state: %d\n",
			ret);
		return ret;
	}

	bd = devm_backlight_device_register(&pdev->dev,
			"sprd_backlight", &pdev->dev, bl,
			&sprd_backlight_ops, NULL);
	if (IS_ERR(bd)) {
		dev_err(&pdev->dev, "failed to register sprd backlight ops\n");
		return PTR_ERR(bd);
	}

	bd->props.max_brightness = 255;
	bd->props.state &= ~BL_CORE_FBBLANK;
	bd->props.power = FB_BLANK_UNBLANK;

	div = ((bl->max_level - bl->min_level) << 8) / 255;
	if (div > 0) {
		bd->props.brightness = (bl->dft_level << 8) / div;
	} else {
		dev_err(&pdev->dev, "failed to calc default brightness level\n");
		return -EINVAL;
	}

	backlight_update_status(bd);

	platform_set_drvdata(pdev, bd);

	return 0;
}

static const struct of_device_id sprd_backlight_of_match[] = {
	{ .compatible = "sprd,sharkl5pro-backlight" },
	{ .compatible = "sprd,sharkl6-backlight" },
	{ .compatible = "sprd,qogirn6pro-backlight"},
	{ }
};

struct platform_driver sprd_backlight_driver = {
	.driver		= {
		.name		= "sprd-backlight",
		.of_match_table	= sprd_backlight_of_match,
	},
	.probe		= sprd_backlight_probe,
};

MODULE_AUTHOR("Kevin Tang <kevin.tang@unisoc.com>");
MODULE_DESCRIPTION("SPRD Base Backlight Driver");
MODULE_LICENSE("GPL v2");
