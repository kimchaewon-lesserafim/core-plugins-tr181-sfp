/**
 * @file sfpmgr_mod.c
 *
 * @brief This file contains the interface for the SFP discovery mods to call in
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
#include "optical_if.h"

#define MOD_DM_MNGR "dm-mngr"

amxm_module_t* mod = NULL;

/**
 * @brief Handles the insertion of an SFP (Small Form-factor Pluggable) device.
 *
 * This function is invoked when an SFP device is inserted into a cage. It retrieves
 * the SFP and cage objects, updates their parameters using Ethtool information,
 * and updates the SFP's operational state. Additionally, it initializes the SFP
 * object and triggers the optical interface update based on the SFP type.
 *
 * @param function_name Unused parameter representing the function's name.
 * @param args A pointer to the arguments containing relevant information,
 *             including `Cage_Index`, `ifName`, and `sfpType`.
 * @param ret Unused parameter, reserved for storing return values.
 *
 * @return Returns 0 on success, or a non-zero value if an error occurs.
 */
static int sfpmgr_sfp_inserted (UNUSED const char* function_name,
                                amxc_var_t* args,
                                UNUSED amxc_var_t* ret) {
    SAH_TRACEZ_IN(ME);
    int rv = -1;
    int cage_index = GET_INT32(args, "Cage_Index");
    sfp_info_t* sfp_info = NULL;
    sfp_cage_t* sfp_cage_info = NULL;

    SAH_TRACEZ_INFO(ME, "SFP Insert Handling for Cage %d", cage_index);

    /* Retreive Cage and SFP object
     * populate the SFP object with Ethtool information */
    char* sfp_path = SFP_CAGE_INDEX_PATH;
    amxd_object_t* sfp_cage_object = amxd_dm_findf(sfp_get_dm(), sfp_path, cage_index);
    when_null(sfp_cage_object, exit);

    //sfp_cage_t *sfp_cage_info = (sfp_cage_t *)sfp_cage_object->priv;
    sfp_cage_info = (sfp_cage_t*) sfp_cage_object->priv;
    when_null(sfp_cage_info, exit);

    const char* ifName = GET_CHAR(args, "ifName");
    if(ifName == NULL) {
        SAH_TRACEZ_ERROR(ME, "Failed to get ifName, it is NULL");
        goto exit;
    }
    strncpy(sfp_cage_info->ifName, ifName, sizeof(sfp_cage_info->ifName) - 1);
    sfp_cage_info->ifName[sizeof(sfp_cage_info->ifName) - 1] = '\0';
    SAH_TRACEZ_INFO(ME, "SFP Name updated for Cage %s", sfp_cage_info->ifName);

    sfp_path = SFP_CAGE_INDEX_XCVR_PATH;
    amxd_object_t* sfp_object = amxd_dm_findf(sfp_get_dm(), sfp_path, cage_index);
    when_null(sfp_object, exit);

    SAH_TRACEZ_INFO(ME, "Updating Optical IF Instance\n");
    sfp_info = (sfp_info_t*) sfp_object->priv;
    if(sfp_info == NULL) {
        //sfp_info_t *sfp_info = calloc (sizeof(sfp_cage_t),1);
        sfp_info = calloc(1, sizeof(sfp_info_t));
        when_null(sfp_info, exit);
        SAH_TRACEZ_INFO(ME, "inside sfp_info \n");
        sfp_object->priv = sfp_info;
    } else {
        memset(sfp_info, 0, sizeof(sfp_info_t));
    }
    /* update state */
    sfp_info->sfp_cage_id = cage_index;
    SAH_TRACEZ_INFO(ME, "sfp_cage_id %d\n", cage_index);
    sfp_info->sfp_type = GET_UINT32(args, "sfpType");
    SAH_TRACEZ_INFO(ME, "sfp_cage_id %d sfp type: %d", cage_index, sfp_info->sfp_type);
    sfp_info->rx_los = true;
    SAH_TRACEZ_INFO(ME, "rx_los \n");
    sfp_cage_info->state = SFP_STATE_RX_LOS;
    SAH_TRACEZ_INFO(ME, "Updated All sfp_info \n");

    /* update static parameters */
    sfpmgr_object_init(sfp_cage_object, sfp_object);
    SAH_TRACEZ_INFO(ME, " calling sfpmgr_object_init success \n");

    /* update dynamic parameters */
    /* sfpmgr_object_update (sfp_cage_object, sfp_object); */

    if(sfp_info->sfp_type == SFP_AE) {
        SAH_TRACEZ_INFO(ME, "Updating Optical IF Instance\n");
        rv = optical_if_update_interface_instance(sfp_cage_info, sfp_cage_info->cage_id);
    } else {
        rv = 0;
    }
exit:
    SAH_TRACEZ_OUT(ME);
    return rv;
}

/**
 * @brief Handles the removal of an SFP (Small Form-factor Pluggable) module.
 *
 * This function processes the event of an SFP module being removed from a cage,
 * updates the relevant parameters, and cleans up the resources associated with
 * the SFP and cage. It ensures that the system reflects the removal of the SFP
 * module by updating the state and resetting the associated parameters to default.
 *
 * @param[in] args A pointer to a structure containing the arguments for the SFP
 *                 removal event, including the cage index.
 *
 * @return Returns 0 on success, or a negative error code on failure.
 */
static int sfpmgr_sfp_removed (UNUSED const char* function_name,
                               amxc_var_t* args,
                               UNUSED amxc_var_t* ret) {
    SAH_TRACEZ_IN(ME);
    int rv = -1;
    int cage_index = GET_INT32(args, "Cage_Index");
    sfp_ethtool_t* sfp_param = calloc(1, sizeof(sfp_ethtool_t));
    if(sfp_param == NULL) {
        SAH_TRACEZ_INFO(ME, "sfp param is NULL\n");
        goto exit;
    }

    SAH_TRACEZ_INFO(ME, "SFP Remove Handling");
    char* sfp_path = SFP_CAGE_INDEX_PATH;
    amxd_object_t* sfp_cage_object = amxd_dm_findf(sfp_get_dm(), sfp_path, cage_index);
    when_null(sfp_cage_object, exit);

    sfp_cage_t* sfp_cage_info = (sfp_cage_t*) sfp_cage_object->priv;
    when_null(sfp_cage_info, exit);
    strcpy(sfp_cage_info->ifName, "");

    sfp_path = SFP_CAGE_INDEX_XCVR_PATH;
    amxd_object_t* sfp_object = amxd_dm_findf(sfp_get_dm(), sfp_path, cage_index);
    when_null(sfp_object, exit);
    sfp_info_t* sfp_info = (sfp_info_t*) sfp_object->priv;
    when_null(sfp_info, exit);

    if(sfp_info->sfp_type == SFP_AE) {
        SAH_TRACEZ_INFO(ME, "Updating Optical IF Instance\n");
        rv = optical_if_clear_interface_instance(sfp_cage_info, sfp_cage_info->cage_id);
    }

    sfp_info->sfp_type = SFP_UNKNOWN;
    sfp_info->rx_los = true;

    memset(sfp_param, 0, sizeof(sfp_ethtool_t));
    SAH_TRACEZ_INFO(ME, "sfpmgr_update_static_params with empty value ");
    sfpmgr_update_static_params(sfp_object, sfp_param);
    SAH_TRACEZ_INFO(ME, "sfpmgr_update_dynamic_params with empty value ");
    sfpmgr_update_dynamic_params(sfp_object, sfp_param);

    /* reset the SFP object parameters to default */
    /* update state */
    sfp_cage_info->state = SFP_STATE_REMOVED;
    SAH_TRACEZ_INFO(ME, "Updated Cage Info [%d] SFP removed\n", sfp_cage_info->cage_id);
    rv = 0;

exit:
    if(sfp_param != NULL) {
        free(sfp_param);
    }
    SAH_TRACEZ_OUT(ME);
    return rv;
}

/**
 * @brief Handles the event of an SFP module receiving a loss of signal (Rx LOS).
 *
 * This function processes the event when an SFP module experiences a loss of signal
 * on the receive (Rx) path. It updates the relevant SFP and cage parameters, including
 * setting the state of the cage and the Rx LOS flag. If the SFP type is AE (Active Ethernet),
 * the optical interface link status is updated accordingly.
 *
 * @param[in] args A pointer to a structure containing the arguments for the Rx LOS
 *                 event, including the cage index.
 *
 * @return Returns 0 on success, or a negative error code on failure.
 */
static int sfpmgr_sfp_rxlos (UNUSED const char* function_name,
                             amxc_var_t* args,
                             UNUSED amxc_var_t* ret) {
    SAH_TRACEZ_IN(ME);
    int rv = -1;
    int cage_index = GET_INT32(args, "Cage_Index");

    char* sfp_path = SFP_CAGE_INDEX_PATH;
    amxd_object_t* sfp_cage_object = amxd_dm_findf(sfp_get_dm(), sfp_path, cage_index);
    when_null(sfp_cage_object, exit);

    sfp_cage_t* sfp_cage_info = (sfp_cage_t*) sfp_cage_object->priv;
    when_null(sfp_cage_info, exit);

    sfp_path = SFP_CAGE_INDEX_XCVR_PATH;
    amxd_object_t* sfp_object = amxd_dm_findf(sfp_get_dm(), sfp_path, cage_index);
    when_null(sfp_object, exit);
    sfp_info_t* sfp_info = (sfp_info_t*) sfp_object->priv;
    sfp_info->rx_los = true;

    /* reset the SFP object parameters to default */
    /* update state */
    sfp_cage_info->state = SFP_STATE_RX_LOS;

    if(sfp_info->sfp_type == SFP_AE) {
        SAH_TRACEZ_INFO(ME, "Updating Optical IF Rx Los\n");
        optical_interface_link_status(sfp_cage_info);
    }

    SAH_TRACEZ_INFO(ME, "Updated Cag Info [%d] updated Rx Los\n", sfp_cage_info->cage_id);
    rv = 0;
exit:
    SAH_TRACEZ_OUT(ME);
    return rv;
}

/**
 * @brief Handles the event when the Rx LOS (Loss of Signal) is cleared on an SFP.
 *
 * This function processes the event when the loss of signal (Rx LOS) is cleared
 * for an SFP module. It updates the state of the cage to reflect the cleared
 * Rx LOS condition. If the SFP type is AE (Active Ethernet), it also triggers
 * an update to the optical interface link status.
 *
 * @param[in] args A pointer to a structure containing the arguments for the
 *                 Rx LOS cleared event, including the cage index.
 *
 * @return Returns 0 on success, or a negative error code on failure.
 */
static int sfpmgr_sfp_rxlos_cleared (UNUSED const char* function_name,
                                     amxc_var_t* args,
                                     UNUSED amxc_var_t* ret) {
    SAH_TRACEZ_IN(ME);
    int rv = -1;
    int cage_index = GET_INT32(args, "Cage_Index");

    char* sfp_path = SFP_CAGE_INDEX_PATH;
    amxd_object_t* sfp_cage_object = amxd_dm_findf(sfp_get_dm(), sfp_path, cage_index);
    when_null(sfp_cage_object, exit);

    sfp_cage_t* sfp_cage_info = (sfp_cage_t*) sfp_cage_object->priv;
    when_null(sfp_cage_info, exit);

    sfp_path = SFP_CAGE_INDEX_XCVR_PATH;
    amxd_object_t* sfp_object = amxd_dm_findf(sfp_get_dm(), sfp_path, cage_index);
    when_null(sfp_object, exit);
    sfp_info_t* sfp_info = (sfp_info_t*) sfp_object->priv;
    sfp_info->rx_los = false;

    /* update state */
    sfp_cage_info->state = SFP_STATE_RX_LOS_CLEARED;
    if(sfp_info->sfp_type == SFP_AE) {
        SAH_TRACEZ_INFO(ME, "Updating Optical IF Rx Los Clear\n");
        optical_interface_link_status(sfp_cage_info);
    }
    SAH_TRACEZ_INFO(ME, "Updated Cage Info [%d] updated Rx Los Clear\n", sfp_cage_info->cage_id);
    rv = 0;
exit:
    SAH_TRACEZ_OUT(ME);
    return rv;

}

/**
 * @brief Updates the information for an SFP cage.
 *
 * This function processes the update of the SFP cage information based on the
 * provided arguments. It retrieves various parameters such as I2C addresses,
 * GPIO pin settings, and attachment type, and stores them in the corresponding
 * cage object. It also initializes the optical interface for the cage.
 *
 * @param[in] args A pointer to a structure containing the arguments for the
 *                 SFP cage update, including the cage index and various
 *                 configuration parameters.
 *
 * @return Returns 0 on success, or a negative error code on failure.
 */
static int sfpmgr_cage_info_update (UNUSED const char* function_name,
                                    amxc_var_t* args,
                                    UNUSED amxc_var_t* ret) {
    SAH_TRACEZ_IN(ME);
    int rv = -1;
    int cage_index = GET_INT32(args, "Cage_Index");
    sfp_cage_t* sfp_cage_info = NULL;

    SAH_TRACEZ_INFO(ME, "SFP Cage Update for %d", cage_index);

    char* sfp_path = SFP_CAGE_INDEX_PATH;
    amxd_object_t* sfp_cage_object = amxd_dm_findf(sfp_get_dm(), sfp_path, cage_index);
    when_null(sfp_cage_object, exit);

    sfp_cage_info = (sfp_cage_t*) sfp_cage_object->priv;
    if(sfp_cage_info == NULL) {
        sfp_cage_info = calloc(1, sizeof(sfp_cage_t));
        when_null(sfp_cage_info, exit);
        sfp_cage_object->priv = sfp_cage_info;
    }

    sfp_cage_info->i2cChipAddress_a0 = GET_INT32(args, "i2cChipAddressA0");
    sfp_cage_info->i2cChipAddress_a2 = GET_INT32(args, "i2cChipAddressA2");
    sfp_cage_info->i2cBus = GET_INT32(args, "i2cBus");
    sfp_cage_info->gpioChipAddress = GET_INT32(args, "gpioChipAddress");
    sfp_cage_info->gpioPinTxEn = GET_INT32(args, "gpioPinTxEn");
    sfp_cage_info->gpioPinRxLos = GET_INT32(args, "gpioPinRxLos");
    sfp_cage_info->gpioPinPowerEnable = GET_INT32(args, "gpioPinPowerEnable");
    sfp_cage_info->attachType = GET_INT32(args, "attachType");
    sfp_cage_info->cage_id = cage_index;

    SAH_TRACEZ_INFO(ME, "Updated Cage Info [%d] \n", sfp_cage_info->cage_id);

    /* initialize the optical interface dm for this cage */
    optical_interface_dm_init(sfp_cage_info);

    rv = 0;

exit:
    SAH_TRACEZ_OUT(ME);
    return rv;
}

/**
 * @brief Registers core functions for the SFP manager module.
 *
 * This function registers several core functions for managing SFP operations
 * within the module. The functions include handlers for SFP insertion, removal,
 * and link status changes. It ensures the correct registration of each function
 * and logs errors if registration fails.
 *
 * @return Returns 0 on success, or a negative error code on failure.
 */
int sfpmgr_register_core_functions(void) {
    SAH_TRACEZ_IN(ME);
    int rv = -1;
    amxm_shared_object_t* so = amxm_get_so("self");

    when_null(so, exit);
    when_failed(amxm_module_register(&mod, so, MOD_DM_MNGR), exit);
    rv = amxm_module_add_function(mod, "cage-info-update", sfpmgr_cage_info_update);
    when_failed_trace(rv, exit, ERROR, "Failed to register function cage-info-update");
    rv = amxm_module_add_function(mod, "sfp-inserted", sfpmgr_sfp_inserted);
    when_failed_trace(rv, exit, ERROR, "Failed to register function ");
    rv = amxm_module_add_function(mod, "sfp-removed", sfpmgr_sfp_removed);
    when_failed_trace(rv, exit, ERROR, "Failed to register function ");
    rv = amxm_module_add_function(mod, "sfp-rx-los", sfpmgr_sfp_rxlos);
    when_failed_trace(rv, exit, ERROR, "Failed to register function ");
    rv = amxm_module_add_function(mod, "sfp-rx-los-cleared", sfpmgr_sfp_rxlos_cleared);
    when_failed_trace(rv, exit, ERROR, "Failed to register function ");

    SAH_TRACEZ_ERROR(ME, " sfpmgr_register_core_functions Done\n");
exit:
    SAH_TRACEZ_OUT(ME);
    return rv;
}

