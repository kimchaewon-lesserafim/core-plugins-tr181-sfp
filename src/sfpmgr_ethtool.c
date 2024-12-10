/**
 * @file sfpmgr_ethtool.c
 *
 * @brief This file contains the functions to handle sfp object parameters.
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
#include "sfpmgr.h"
#include "sfpmgr_common.h"
#include "optical_if.h"

/**
 * @brief Trims leading and trailing whitespace and brackets from a string.
 *
 * This function processes an input string to remove any leading and trailing
 * whitespace characters (e.g., spaces, tabs) and bracket characters (`[` and
 * `]`). It modifies the original string to only contain the trimmed content.
 * If the input string is NULL, it logs an error and returns a failure status.
 *
 * @param str The input string to be processed. It is modified in-place.
 *
 * @return Returns `SFPMGR_TRUE` if successful, otherwise returns
 * `SFPMGR_INVALID` if input is NULL.
 */
int ethtool_trimWhitespaceAndBrackets(char* str) {
    if(str == NULL) {
        SAH_TRACEZ_ERROR(ME, "Sfpmgr: Input string is NULL\n");
        return SFPMGR_FALSE;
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
        return SFPMGR_TRUE;
    }

    strncpy(str, (str + start), newLength);
    str[newLength] = '\0';
    return SFPMGR_TRUE;
}

/**
 * @brief populate_sfp_info
 *
 * @details Executes the ethtool command for a specified Linux network interface,
 * captures its output, parses it, and stores the key-value pairs obtained
 * from the output in a hash maintained per SFP object. This function is called
 * only after the SFP is inserted in the cage.
 *
 * @param[in] cage_object Information stored for the cage.
 * @param[in] sfp_object Information stored for the SFP in the cage.
 *
 * @return None
 */
int populate_sfp_info(amxd_object_t* cage_object, amxd_object_t* sfp_object) {
    SAH_TRACEZ_IN(ME);
    FILE* fp;
    char ethtool_output[MAX_COMMAND_LENGTH] = {0};
    char ethtool_command[ETHTOOL_COMMAND] = {0};
    sfp_cage_t* cage_info = (sfp_cage_t*) cage_object->priv;
    sfp_info_t* sfp_info = (sfp_info_t*) sfp_object->priv;
    int retval = SFPMGR_INVALID;
    SAH_TRACEZ_INFO(ME, "populate_sfp_info\n");
    when_null(cage_info, exit);
    when_null(sfp_info, exit);

    /* Construct the ethtool command to retrieve SFP data */
    snprintf(ethtool_command, sizeof(ethtool_command), "ethtool -m  %s", cage_info->ifName);

    fp = popen(ethtool_command, "r");
    if(fp == NULL) {
        SAH_TRACEZ_ERROR(ME, "failed to open the file");
        goto exit;
    }

    /* update info */
    while(fgets(ethtool_output, sizeof(ethtool_output), fp) != NULL) {
        char* key, * value;
        key = strtok(ethtool_output, ":");
        value = strtok(NULL, "");
        if((key != NULL) && (value != NULL)) {
            amxc_var_add_key(cstring_t, &sfp_info->key_value_pair, key, value);
        }
    }
    pclose(fp);
    retval = SFPMGR_TRUE;

exit:
    SAH_TRACEZ_OUT(ME);
    return retval;
}

/**
 * @brief Populates the SFP (Small Form-factor Pluggable) information for a given
 * cage and SFP object.
 *
 * This function retrieves SFP-related data using the `ethtool` command for the
 * specified cage object, processes the command output, and updates the SFP
 * information accordingly. The function adds key-value pairs representing the
 * SFP information to the `sfp_info` object. If any input object is invalid or
 * if an error occurs during the `ethtool` call, the function returns an error
 * status.
 *
 * @param cage_object The cage object containing information about the SFP cage.
 * @param sfp_object The SFP object to be updated with the retrieved SFP information.
 *
 * @return Returns `SFPMGR_TRUE` on success, or `SFPMGR_INVALID` if an error occurs.
 */
int sfpmgr_object_init (amxd_object_t* cage_object, amxd_object_t* sfp_object) {
    SAH_TRACEZ_IN(ME);
    sfp_ethtool_t* sfp_param = calloc(1, sizeof(sfp_ethtool_t));
    sfp_info_t* sfp_info = NULL;
    when_null(sfp_object, exit);
    sfp_info = (sfp_info_t*) sfp_object->priv;
    when_null(sfp_param, exit);
    when_null(sfp_info, exit);
    //sfp_info_t *sfp_info = (sfp_info_t *)sfp_object->priv;

    SAH_TRACEZ_INFO(ME, "object init called during SFP Insert\n");


    amxc_var_init(&sfp_info->key_value_pair);
    amxc_var_set_type(&sfp_info->key_value_pair, AMXC_VAR_ID_HTABLE);
    if(populate_sfp_info(cage_object, sfp_object)) {
        sfpmgr_update_base_ext_structure(sfp_object, sfp_param);
        update_dmc_sff8472_params(sfp_param);
        sfpmgr_update_threshold_structure(sfp_object, sfp_param);
        sfpmgr_update_alarm_structure(sfp_object, sfp_param);
        sfpmgr_update_warning_structure(sfp_object, sfp_param);
        sfpmgr_update_status_structure(sfp_object, sfp_param);
        sfpmgr_update_static_params(sfp_object, sfp_param);

    }
exit:
    if(sfp_param) {
        free(sfp_param);
    }
    if(sfp_info) {
        amxc_var_clean(&sfp_info->key_value_pair);
    }
    SAH_TRACEZ_OUT(ME);
    return EXIT_FAILURE;
}

/**
 * @brief Updates the SFP (Small Form-factor Pluggable) object with new parameters
 * and status.
 *
 * This function updates the SFP object by populating its information using
 * `ethtool`, then updates several related structures, including alarms, warnings,
 * status, and dynamic parameters based on the retrieved SFP data.
 *
 * @param cage_object The cage object that holds information about the SFP cage.
 * @param sfp_object The SFP object that will be updated with the populated
 * information.
 *
 * @return Returns `EXIT_SUCCESS` if the update is successful, otherwise returns
 * `EXIT_FAILURE`.
 */
int sfpmgr_object_update (amxd_object_t* cage_object, amxd_object_t* sfp_object) {
    int retval = EXIT_FAILURE;
    sfp_ethtool_t* sfp_param = calloc(1, sizeof(sfp_ethtool_t));
    sfp_info_t* sfp_info = NULL;

    SAH_TRACEZ_IN(ME);

    when_null(sfp_param, exit2);
    when_null(sfp_object, exit);
    sfp_info = (sfp_info_t*) sfp_object->priv;
    when_null(sfp_info, exit);

    amxc_var_init(&sfp_info->key_value_pair);
    amxc_var_set_type(&sfp_info->key_value_pair, AMXC_VAR_ID_HTABLE);

    if(populate_sfp_info(cage_object, sfp_object)) {
        sfpmgr_update_base_ext_structure(sfp_object, sfp_param);
        update_dmc_sff8472_params(sfp_param);
        sfpmgr_update_alarm_structure(sfp_object, sfp_param);
        sfpmgr_update_warning_structure(sfp_object, sfp_param);
        sfpmgr_update_status_structure(sfp_object, sfp_param);
        retval = sfpmgr_update_dynamic_params(sfp_object, sfp_param);
        if(sfp_info->sfp_type == SFP_AE) {
            optical_interface_update_signal_level_params(sfp_param);
        }

    }
    amxc_var_clean(&sfp_info->key_value_pair);

exit:
    if(sfp_param) {
        free(sfp_param);
    }
exit2:
    SAH_TRACEZ_OUT(ME);
    return retval;
}

