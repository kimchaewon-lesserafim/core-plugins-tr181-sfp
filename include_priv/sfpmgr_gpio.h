/**
 *
 * @file sfpmgr_gpio.h
 *
 * @brief This file contains definitinos, data structures and function
 *
 * @copyright Copyright 2024 AT&T Intellectual Property. All rights reserved.
 *      AT&T and Globe logo are registered trademarks and service marks of
 *      AT&T Intellectual Property and/or AT&T affiliated companies.
 *      All other marks are the property of their respective owners.
 *
 *      Proprietary (Internal Use Only). Not for use or disclosure outside
 *      the AT&T companies except under written agreement.
 */

#ifndef _SFPMGR_GPIO_H_
#define _SFPMGR_GPIO_H_

#define SFP_GPIO_HIGH                           0
#define SFP_GPIO_LOW                            1
#define SFP_GPIO_ERR                            2
#define GPIO_SYSPATH_FMT "/sys/platform/gpios/%d"

int sfpmgr_gpio_get(int instance, int num_gpio);
int sfpmgr_gpio_set(int instance, int num_gpio, int state);
int sysfs_set_attr(const char* path_format, const char* newval, ...);
int sysfs_get_attr(const char* path_format, char* buf, size_t maxlen, ...);
#endif
