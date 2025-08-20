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
#include "sfpmgr.h"
#include "sfpmgr_common.h"
#include "optical_if.h"
#include "sfp_ethdata.h"

/**
 * @brief Trims leading/trailing whitespace and brackets from a string.
 *
 * @param str The input string to be processed (modified in-place).
 *
 * @return Returns `SFPMGR_SUCCESS` on success, or `SFPMGR_INVALID` if input is NULL.
 */
int ethtool_trimWhitespaceAndBrackets(char* str) {
    if(str == NULL) {
        SAH_TRACEZ_ERROR(ME, "Sfpmgr: Input string is NULL\n");
        return false;
    }
    int start = 0, newLength = 0, end = strlen(str) - 1;
    while(isspace((unsigned char) str[start]) || str[start] == '[') {
        start++;
    }
    while(end >= start && (isspace((unsigned char) str[end]) || str[end] == ']')) {
        end--;
    }

    newLength = (end - start) + 1;
    if(newLength <= 0) {
        str[0] = '\0';
        return true;
    }

    memmove(str, str + start, newLength);
    str[newLength] = '\0';
    return true;
}

/**
 * @brief Populates SFP info by executing the ethtool command.
 *
 * @details Runs the ethtool command for a specified Linux network interface, parses the output,
 * and stores the resulting key-value pairs in a hash per SFP object. This is called after the SFP is inserted.
 *
 * @param[in] cage_object Information for the cage.
 * @param[in] sfp_object Information for the SFP in the cage.
 *
 * @return None
 */
int populate_sfp_info(amxd_object_t* cage_object, amxd_object_t* sfp_object) {
    char ethtool_command[ETHTOOL_COMMAND] = {0};
    sfp_cage_t* cage_info = (sfp_cage_t*) cage_object->priv;
    sfp_info_t* sfp_info = (sfp_info_t*) sfp_object->priv;
    int retval = SFPMGR_INVALID;
    SAH_TRACEZ_INFO(ME, "populate_sfp_info\n");
    when_null(cage_info, exit);
    when_null(sfp_info, exit);

    /* Construct the ethtool command to retrieve SFP data */
    snprintf(ethtool_command, sizeof(ethtool_command), "ethtool -m  %s", cage_info->ifName);

    if(retrieve_sfp_data(ethtool_command, &sfp_info->key_value_pair) == true) {
        retval = SFPMGR_SUCCESS;
    } else {
        SAH_TRACEZ_INFO(ME, "Popen failed for %s", ethtool_command);
    }

exit:
    return retval;
}

/**
 * @brief Populates SFP information for a given cage and SFP object.
 *
 * @details Retrieves SFP data using the ethtool command, processes the output,
 * and updates the SFP object with key-value pairs. Returns an error status if
 * the input is invalid or an error occurs during the ethtool call.
 *
 * @param cage_object The cage object containing information about the SFP cage.
 * @param sfp_object The SFP object to update with retrieved information.
 *
 * @return Returns true on success, or `SFPMGR_INVALID` on failure.
 */
int sfpmgr_object_init (amxd_object_t* cage_object, amxd_object_t* sfp_object) {
    sfp_ethtool_t* sfp_param = calloc(1, sizeof(sfp_ethtool_t));
    sfp_info_t* sfp_info = NULL;
    when_null(sfp_object, exit);
    sfp_info = (sfp_info_t*) sfp_object->priv;
    when_null(sfp_param, exit);
    when_null(sfp_info, exit);

    SAH_TRACEZ_INFO(ME, "object init called during SFP Insert\n");

    amxc_var_init(&sfp_info->key_value_pair);
    amxc_var_set_type(&sfp_info->key_value_pair, AMXC_VAR_ID_HTABLE);
    if(populate_sfp_info(cage_object, sfp_object) == SFPMGR_SUCCESS) {
        sfpmgr_update_base_ext_structure(sfp_object, sfp_param);
        update_dmc_sff8472_params(sfp_param);
        sfpmgr_update_threshold_structure(sfp_object, sfp_param);
        sfpmgr_update_alarm_structure(sfp_object, sfp_param);
        sfpmgr_update_warning_structure(sfp_object, sfp_param);
        sfpmgr_update_status_structure(sfp_object, sfp_param);
        sfpmgr_update_static_params(cage_object, sfp_object, sfp_param);

    }
exit:
    if(sfp_param) {
        free(sfp_param);
    }
    if(sfp_info) {
        amxc_var_clean(&sfp_info->key_value_pair);
    }
    return EXIT_FAILURE;
}


/**
 * @brief Updates the SFP object with new parameters and status.
 *
 * @details Populates the SFP object with data using `ethtool`, then updates
 * related structures, including alarms, warnings, and dynamic parameters
 * based on the retrieved SFP data.
 *
 * @param cage_object The cage object containing information about the SFP cage.
 * @param sfp_object The SFP object to be updated.
 *
 * @return Returns `EXIT_SUCCESS` on success, or `EXIT_FAILURE` on failure.
 */
int sfpmgr_object_update (amxd_object_t* cage_object, amxd_object_t* sfp_object) {
    int retval = EXIT_FAILURE;
    sfp_ethtool_t* sfp_param = calloc(1, sizeof(sfp_ethtool_t));
    sfp_info_t* sfp_info = NULL;

    when_null(sfp_param, exit2);
    when_null(sfp_object, exit);
    sfp_info = (sfp_info_t*) sfp_object->priv;
    when_null(sfp_info, exit);

    amxc_var_init(&sfp_info->key_value_pair);
    amxc_var_set_type(&sfp_info->key_value_pair, AMXC_VAR_ID_HTABLE);

    if(populate_sfp_info(cage_object, sfp_object) == SFPMGR_SUCCESS) {
        sfpmgr_update_base_ext_structure(sfp_object, sfp_param);
        update_dmc_sff8472_params(sfp_param);
        sfpmgr_update_alarm_structure(sfp_object, sfp_param);
        sfpmgr_update_warning_structure(sfp_object, sfp_param);
        sfpmgr_update_status_structure(sfp_object, sfp_param);
        retval = sfpmgr_update_dynamic_params(cage_object, sfp_object, sfp_param);
        if(sfp_type_is_optical(sfp_info->sfp_type)) {
            optical_interface_update_signal_level_params(sfp_info->sfp_cage_id, sfp_param);
        }

    }
    amxc_var_clean(&sfp_info->key_value_pair);

exit:
    if(sfp_param) {
        free(sfp_param);
    }
exit2:
    return retval;
}

