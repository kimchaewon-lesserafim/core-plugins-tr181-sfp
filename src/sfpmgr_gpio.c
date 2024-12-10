/**
 * @file sfpmgr_gpio.c
 *
 * @brief This file contains functions for provides GPIO control functions for managing SFP modules
 *
 * @copyright Copyright (c) 2024, AT&T Intellectual Property. All other rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without modification, are permitted
 * provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice, this list of conditions
 *    and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright notice, this list of
 *    conditions and the following disclaimer in the documentation and/or other materials provided
 *    with the distribution.
 * 3. All advertising materials mentioning features or use of this software must display the
 *    following acknowledgement:  This product includes software developed by the AT&T.
 * 4. Neither the name of AT&T nor the names of its contributors may be used to endorse or
 *    promote products derived from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY AT&T INTELLECTUAL PROPERTY ''AS IS'' AND ANY EXPRESS OR
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT
 * SHALL AT&T INTELLECTUAL PROPERTY BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;  LOSS OF USE, DATA, OR PROFITS;
 * OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN
 * ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH
 * DAMAGE.
 */

#include <assert.h>
#include "sfpmgr.h"
#include "sfpmgr_common.h"
#include "sfpmgr_method.h"
#include "sfpmgr_gpio.h"

#define GPIO_FILE_MAX_LENGTH 64
#define STATE_MAX_LENGTH     16

/**
 * @brief Sets the value of a sysfs attribute by writing to the corresponding
 *        file.
 *
 * This function writes the specified value to a sysfs attribute file. The file
 * path is formatted using a provided path format string and arguments, and the
 * value is written to the file. If the file cannot be opened or if an error
 * occurs while writing, an error message is logged. The function returns a
 * status code indicating success or failure.
 *
 * @param[in] path_format The format string used to construct the path of the
 *                        sysfs attribute file.
 * @param[in] newval      The value to be written to the sysfs attribute file.
 * @param[in] ...         Additional arguments used to format the path string.
 *
 * @return SFPMGR_INVALID if an error occurs (e.g., invalid arguments, file
 *         opening or writing error), or 0 on success.
 */
int sysfs_set_attr(const char* path_format, const char* newval, ...) {
    char path[PATH_MAX] = {0};
    va_list ap;
    FILE* fp;
    int i;
    int ret = 0;

    if((path_format == NULL) || (newval == NULL)) {
        SAH_TRACEZ_ERROR(ME, "Arguments are NULL");
        return SFPMGR_INVALID;
    }

    va_start(ap, newval);
    vsnprintf(path, sizeof(path), path_format, ap);
    va_end(ap);

    fp = fopen(path, "w");
    if(fp == NULL) {
        SAH_TRACEZ_ERROR(ME, "Error opening file");
        return SFPMGR_INVALID;
    } else {
        i = fputs(newval, fp);
        if(i == EOF) {
            SAH_TRACEZ_ERROR(ME, "Error writing to file");
            fclose(fp);
            return SFPMGR_INVALID;
        }
        fclose(fp);
    }

    return ret;
}

/**
 * @brief Reads the value of a sysfs attribute into a buffer.
 *
 * This function opens a sysfs file using a path generated from the given format
 * string and reads its contents into the provided buffer. The path to the file
 * is created using the `path_format` string and additional arguments. If the
 * file is successfully opened and read, the content is stored in the `buf`,
 * which is null-terminated. The function trims any trailing carriage returns
 * (CR) or line feed (LF) characters from the buffer.
 *
 * @param[in] path_format The format string used to construct the path of the
 *                        sysfs attribute file. It supports variable arguments
 *                        for dynamic path generation.
 * @param[out] buf        A pointer to the buffer where the content of the file
 *                        will be stored. It should be large enough to accommodate
 *                        the content and the null terminator.
 * @param[in] maxlen      The maximum number of bytes to read, including space
 *                        for the null terminator.
 * @param[in] ...         Additional arguments that are used to format the path
 *                        string.
 *
 * @return The number of bytes read into the buffer, or `SFPMGR_INVALID` in case
 *         of an error (e.g., invalid file path, failure to open file, or read
 *         error).
 */
int sysfs_get_attr(const char* path_format, char* buf, size_t maxlen, ...) {
    char path[PATH_MAX] = {0};
    va_list ap;
    FILE* fp;
    int ret = 0;

    assert(buf != NULL);

    if(path_format == NULL) {
        SAH_TRACEZ_ERROR(ME, "path_format is NULL");
        return SFPMGR_INVALID;
    }

    va_start(ap, maxlen);
    vsnprintf(path, sizeof(path), path_format, ap);
    va_end(ap);

    fp = fopen(path, "r");
    if(fp == NULL) {
        SAH_TRACEZ_ERROR(ME, "failed to open the file");
        return SFPMGR_INVALID;
    }

    ret = fread(buf, 1, maxlen - 1, fp);
    buf[ret] = '\0';

    if(ferror(fp)) {
        buf[0] = '\0';
        ret = SFPMGR_INVALID;
    } else {
        /* Trim off any CR/LF */
        buf[strcspn(buf, "\r\n")] = '\0';
    }
    fclose(fp);
    return ret;
}

/**
 * @brief Sets the state of a specified GPIO pin.
 *
 * This function writes the specified state ("high" or "low") to the sysfs
 * entry corresponding to the given GPIO pin number. It allows controlling
 * the GPIO pin's state programmatically.
 *
 * @param[in] instance  The GPIO controller instance (if needed for future
 *                      extension or differentiation between GPIO controllers).
 * @param[in] num_gpio  The GPIO pin number whose state is to be set.
 * @param[in] state     The state to set for the GPIO pin: `SFP_GPIO_HIGH`
 *                      for "high" or `SFP_GPIO_LOW` for "low".
 *
 * @return Returns `0` on success, or a non-zero value if an error occurs
 *         during the operation.
 */
int sfpmgr_gpio_set(int instance, int num_gpio, int state) {
    char gpio_file[GPIO_FILE_MAX_LENGTH] = {0};
    int ret = 0;

    snprintf(gpio_file, sizeof(gpio_file),
             GPIO_SYSPATH_FMT, num_gpio);
    ret = sysfs_set_attr(gpio_file, (state ? "high" : "low"));

    return ret;
}

/**
 * @brief Retrieves the state of a specified GPIO pin.
 *
 * This function reads the state of a GPIO pin by accessing its corresponding
 * sysfs entry. It checks whether the GPIO pin is in a "high" or "low" state
 * and returns the appropriate value.
 *
 * @param[in] instance  The GPIO controller instance (if needed, for future
 *                      extension or differentiation between GPIO controllers).
 * @param[in] num_gpio  The GPIO pin number whose state is to be retrieved.
 *
 * @return Returns `SFP_GPIO_LOW` if the pin state is "low", or
 *         `SFP_GPIO_HIGH` if the pin state is "high".
 */
int sfpmgr_gpio_get(int instance, int num_gpio) {
    char gpio_file[GPIO_FILE_MAX_LENGTH] = {0};
    char state[STATE_MAX_LENGTH] = {0};

    snprintf(gpio_file, sizeof(gpio_file),
             GPIO_SYSPATH_FMT, num_gpio);
    sysfs_get_attr(gpio_file, state, sizeof(state));
    return (strcmp(state, "low") == 0) ? SFP_GPIO_LOW : SFP_GPIO_HIGH;
}
