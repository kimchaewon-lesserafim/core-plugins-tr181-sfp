/****************************************************************************
**
** SPDX-License-Identifier: BSD-2-Clause-Patent
**
** SPDX-FileCopyrightText: Copyright (c) 2025 AT&T
**
** Redistribution and use in source and binary forms, with or without modification,
** are permitted provided that the following conditions are met:
**
** 1. Redistributions of source code must retain the above copyright notice,
** this list of conditions and the following disclaimer.
**
** 2. Redistributions in binary form must reproduce the above copyright notice,
** this list of conditions and the following disclaimer in the documentation
** and/or other materials provided with the distribution.
**
** Subject to the terms and conditions of this license, each copyright holder
** and contributor hereby grants to those receiving rights under this license
** a perpetual, worldwide, non-exclusive, no-charge, royalty-free, irrevocable
** (except for failure to satisfy the conditions of this license) patent license
** to make, have made, use, offer to sell, sell, import, and otherwise transfer
** this software, where such license applies only to those patent claims, already
** acquired or hereafter acquired, licensable by such copyright holder or contributor
** that are necessarily infringed by:
**
** (a) their Contribution(s) (the licensed copyrights of copyright holders and
** non-copyrightable additions of contributors, in source or binary form) alone;
** or
**
** (b) combination of their Contribution(s) with the work of authorship to which
** such Contribution(s) was added by such copyright holder or contributor, if,
** at the time the Contribution is added, such addition causes such combination
** to be necessarily infringed. The patent license shall not apply to any other
** combinations which include the Contribution.
**
** Except as expressly stated above, no rights or licenses from any copyright
** holder or contributor is granted under this license, whether expressly, by
** implication, estoppel or otherwise.
**
** DISCLAIMER
**
** THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
** AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
** IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
** ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDERS OR CONTRIBUTORS BE
** LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
** DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
** SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
** CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
** OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE
** USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
**
****************************************************************************/
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <debug/sahtrace.h>
#include <debug/sahtrace_macros.h>
#include <amxc/amxc.h>
#include <amxc/amxc_macros.h>
#include <amxm/amxm.h>

#include "sfpmgr_common.h"
#include "sfp_discovery.h"
#include "optical_if.h"

#define BUFFER_SIZE 50
#define EEPROM_SCRIPT_PATH  "/bin/sh /lib/sfp/get_eeprom_info.sh"
#define RXLOS_SCRIPT_PATH "/bin/sh /lib/sfp/get_rxlos.sh"

/**
 * @brief Executes a script to retrieve and parse buffer values.
 *
 * This function runs a script using the provided interface name (`ifname`),
 * retrieves its output, and stores parts of it in the provided buffers.
 *
 * @param[out] buffer_0_decimal buffer value used to determine sfp is present or not
 * @param[out] buffer_3_decimal buffer value to determine sfp type
 * @param[out] buffer_6_decimal buffer value to determine sfp type
 * @param[out] buffer_12_decimal buffer value for br nominal value
 * @param[out] buffer_36 buffer value to determine copper sfp type
 * @param[in]  ifname The interface name passed to the script.
 *
 * @return SFPMGR_SUCCESS on success, SFPMGR_INVALID if an error occurred.
 */
static int get_buffer_values(long* buffer_0_decimal, long* buffer_3_decimal, long* buffer_6_decimal, long* buffer_12_decimal, char* buffer_36, const char* ifname) {
    FILE* fp;
    char output[BUFFER_SIZE * 5];
    char buffer_0[BUFFER_SIZE];
    char buffer_3[BUFFER_SIZE];
    char buffer_6[BUFFER_SIZE];
    char buffer_12[BUFFER_SIZE];
    char script[BUFFER_SIZE];
    int status;

    // Construct the script path
    snprintf(script, sizeof(script), "%s %s", EEPROM_SCRIPT_PATH, ifname);

    SAH_TRACEZ_INFO(ME, "script path with ifname %s", script);

    // Open the script for reading
    fp = popen(script, "r");
    if(fp == NULL) {
        SAH_TRACEZ_ERROR(ME, "popen failed for %s", script);
        return SFPMGR_INVALID;
    }

    // Read the output of the script
    if(fgets(output, sizeof(output), fp) == NULL) {
        SAH_TRACEZ_ERROR(ME, "Failed to read output from script or script returned no output.");
        pclose(fp);
        return SFPMGR_INVALID;
    }

    // Check the exit status of the script
    status = pclose(fp);
    if(status != 0) {
        SAH_TRACEZ_ERROR(ME, "Script failed with status code %d", status);
        return SFPMGR_INVALID;
    }

    if(sscanf(output, "%s %s %s %s %s", buffer_0, buffer_3, buffer_6, buffer_12, buffer_36) != 5) {
        SAH_TRACEZ_ERROR(ME, "Failed to extract values from the script output.");
        return SFPMGR_INVALID;
    }

    *buffer_0_decimal = strtol(buffer_0, NULL, 16);   // Convert buffer_0 to decimal
    *buffer_3_decimal = strtol(buffer_3, NULL, 16);   // Convert buffer_3 to decimal
    *buffer_6_decimal = strtol(buffer_6, NULL, 16);   // Convert buffer_6 to decimal
    *buffer_12_decimal = strtol(buffer_12, NULL, 16); // Convert buffer_12 to decimal

    return SFPMGR_SUCCESS;                            // Return success if everything went fine
}

/**
 * @brief Reads the RX LOS (Loss of Signal) status for a given interface.
 *
 * This function executes a script to retrieve the RX LOS status for the specified
 * interface and stores the result in the provided buffer.
 *
 * @param[out] output_buffer The buffer to store the script's output.
 * @param[in] buffer_size The size of the output buffer.
 * @param[in] ifname The name of the interface.
 *
 * @return 0 on success, -1 on failure.
 */
static int read_rxlos(char* output_buffer, size_t buffer_size, const char* ifname) {
    FILE* fp;
    char script[BUFFER_SIZE];

    snprintf(script, sizeof(script), "%s %s", RXLOS_SCRIPT_PATH, ifname);

    // Call the shell script using popen() to capture its output
    fp = popen(script, "r");
    if(fp == NULL) {
        SAH_TRACEZ_ERROR(ME, "popen failed for %s", script);
        return SFPMGR_INVALID;
    }

    // Read the output from the script and store it in the provided buffer
    if(fgets(output_buffer, buffer_size, fp) == NULL) {
        SAH_TRACEZ_ERROR(ME, "Failed to read output buffer");
        pclose(fp);
        return SFPMGR_INVALID;
    }

    pclose(fp);  // Close the file pointer
    return SFPMGR_SUCCESS;
}

static int sfptype_poll(UNUSED const char* function_name,
                        amxc_var_t* args,
                        amxc_var_t* ret) {
    int retval = -1;
    /* current implementation seems to be always working on one i2c bus
     * in future have to extend to work on more than one */
    const cstring_t ifName;
    long buffer_0, buffer_3, buffer_6;
    long br_nominal_value = 0;
    char buffer_36[BUFFER_SIZE] = {0};
    bool present = false;
    bool rx_los = false;
    sfp_types_e sfp_type = SFP_UNSUPPORTED;
    sfp_attach_type_e attach_type = SFP_ATTACH_TYPE_SFP;
    char state_output[10];

    when_null_trace(args, exit, ERROR, "Passed args is NULL");
    when_null_trace(ret, exit, ERROR, "Passed ret is NULL");
    when_failed_trace((amxc_var_type_of(args) != AMXC_VAR_ID_HTABLE), exit, ERROR,
                      "args is not an htable");

    ifName = GET_CHAR(args, "InterfaceName");
    when_str_empty_trace(ifName, exit, ERROR, "Passed interface name is empty");

    retval = get_buffer_values(&buffer_0, &buffer_3, &buffer_6, &br_nominal_value, buffer_36, ifName);
    when_failed_trace(retval, exit, ERROR, "Failed to get ethtool buffer values");
    SAH_TRACEZ_INFO(ME, "offset values %ld %ld %ld %ld %s %s", buffer_0, buffer_3, buffer_6, br_nominal_value, buffer_36, ifName);

    if(buffer_0 == 0) {
        present = false;
        rx_los = true;
    } else {
        retval = read_rxlos(state_output, sizeof(state_output), ifName);
        when_failed_trace(retval, exit, ERROR, "Failed to read rx_los value");

        present = true;
        rx_los = true;

        if((buffer_0 == 2) || (buffer_0 == 7)) {
            attach_type = SFP_ATTACH_TYPE_SFF;
        }

        if(strcmp(state_output, "UP\n") == 0) {
            rx_los = false;
        }

        if(((buffer_3 & 0xF0) != 0) || ((buffer_6 & 0xF3) != 0)) {
            sfp_type = SFP_OPTICAL_ETHERNET;
        } else if((buffer_6 & 0xC) != 0) {
            sfp_type = SFP_ELECTRICAL_ETHERNET;
        } else {
            if((br_nominal_value >= 12) && (br_nominal_value <= 25)) {
                sfp_type = SFP_GPON;
            } else if(br_nominal_value >= 80) {
                sfp_type = SFP_XGSPON;
            }
        }
        SAH_TRACEZ_INFO(ME, "discover_detect_sfp sfp_type %d attach_type %d rx_los %s", sfp_type, attach_type, rx_los ? "true" : "false");
    }
    amxc_var_set_type(ret, AMXC_VAR_ID_HTABLE);
    amxc_var_add_key(bool, ret, "Present", present);
    amxc_var_add_key(bool, ret, "RxLoss", rx_los);
    amxc_var_add_key(uint32_t, ret, "SFPType", sfp_type);
    amxc_var_add_key(uint32_t, ret, "AttachType", sfp_type);

exit:
    return retval;
}

static AMXM_CONSTRUCTOR sfptype_module_start(void) {
    amxm_shared_object_t* so = amxm_so_get_current();
    amxm_module_t* mod = NULL;

    amxm_module_register(&mod, so, MOD_SFP_TYPE);
    amxm_module_add_function(mod, "sfptype-poll", sfptype_poll);

    SAH_TRACEZ_NOTICE(ME, "Module loaded");

    return 0;
}

static AMXM_DESTRUCTOR sfptype_module_stop(void) {

    SAH_TRACEZ_NOTICE(ME, "Module stopped");

    return 0;
}
