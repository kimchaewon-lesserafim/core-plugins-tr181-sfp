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
#include "optical_if.h"

amxm_module_t* mod = NULL;

/**
 * @brief Handles the insertion of an SFP (Small Form-factor Pluggable) device.
 *
 * @param args A pointer to the arguments containing relevant information
 *             like `Cage_Index`, `ifName`, and `sfpType`.
 *
 * @return int Returns 0 on success, or a non-zero value if an error occurs.
 */
int sfpmgr_sfp_inserted (amxc_var_t* args) {
    int rv = -1;
    int cage_index = GET_INT32(args, "Cage_Index");
    sfp_info_t* sfp_info = NULL;
    sfp_cage_t* sfp_cage_info = NULL;

    SAH_TRACEZ_INFO(ME, "SFP Insert Handling for Cage %d", cage_index);

    /* Retreive Cage and SFP object
     * populate the SFP object with Ethtool information */
    amxd_object_t* sfp_cage_object = amxd_dm_findf(sfp_get_dm(), SFP_CAGE_INDEX_PATH, cage_index);
    when_null(sfp_cage_object, exit);

    //sfp_cage_t *sfp_cage_info = (sfp_cage_t *)sfp_cage_object->priv;
    sfp_cage_info = (sfp_cage_t*) sfp_cage_object->priv;
    when_null(sfp_cage_info, exit);

    const char* ifName = GET_CHAR(args, "ifName");
    if(ifName == NULL) {
        SAH_TRACEZ_ERROR(ME, "Failed to get ifName, it is NULL");
        goto exit;
    }

    strncpy(sfp_cage_info->ifName, ifName, strlen(ifName));
    SAH_TRACEZ_INFO(ME, "SFP Name updated for Cage %s", sfp_cage_info->ifName);

    amxd_object_t* sfp_object = amxd_dm_findf(sfp_get_dm(), SFP_CAGE_INDEX_XCVR_PATH, cage_index);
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
    sfpmgr_object_update(sfp_cage_object, sfp_object);

    if(sfp_info->sfp_type == SFP_AE) {
        SAH_TRACEZ_INFO(ME, "Updating Optical IF Instance\n");
        rv = optical_if_update_interface_instance(sfp_cage_info, sfp_cage_info->cage_id);
    } else {
        rv = 0;
    }
exit:
    return rv;
}

/**
 * @brief Handles the removal of an SFP (Small Form-factor Pluggable) module.
 *
 * @param[in] args A pointer to a structure containing arguments for the SFP
 *                 removal event, including the cage index.
 *
 * @return int Returns 0 on success, or a negative error code on failure.
 */
int sfpmgr_sfp_removed (amxc_var_t* args) {
    int rv = -1;
    int cage_index = GET_INT32(args, "Cage_Index");
    sfp_ethtool_t* sfp_param = calloc(1, sizeof(sfp_ethtool_t));
    if(sfp_param == NULL) {
        SAH_TRACEZ_INFO(ME, "sfp param is NULL\n");
        goto exit;
    }

    SAH_TRACEZ_INFO(ME, "SFP Remove Handling");
    amxd_object_t* sfp_cage_object = amxd_dm_findf(sfp_get_dm(), SFP_CAGE_INDEX_PATH, cage_index);
    when_null(sfp_cage_object, exit);

    sfp_cage_t* sfp_cage_info = (sfp_cage_t*) sfp_cage_object->priv;
    when_null(sfp_cage_info, exit);
    strcpy(sfp_cage_info->ifName, "");

    amxd_object_t* sfp_object = amxd_dm_findf(sfp_get_dm(), SFP_CAGE_INDEX_XCVR_PATH, cage_index);
    when_null(sfp_object, exit);
    sfp_info_t* sfp_info = (sfp_info_t*) sfp_object->priv;
    when_null(sfp_info, exit);

    if(sfp_info->sfp_type == SFP_AE) {
        SAH_TRACEZ_INFO(ME, "Updating Optical IF Instance\n");
        rv = optical_if_clear_interface_instance(sfp_cage_info->cage_id);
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
    return rv;
}

/**
 * @brief Handles the event of an SFP module receiving a loss of signal (Rx LOS).
 *
 * @param[in] args A pointer to a structure containing arguments for the Rx LOS
 *                 event, including the cage index.
 *
 * @return int Returns 0 on success, or a negative error code on failure.
 */
int sfpmgr_sfp_rxlos (amxc_var_t* args) {
    int rv = -1;
    int cage_index = GET_INT32(args, "Cage_Index");

    amxd_object_t* sfp_cage_object = amxd_dm_findf(sfp_get_dm(), SFP_CAGE_INDEX_PATH, cage_index);
    when_null(sfp_cage_object, exit);

    sfp_cage_t* sfp_cage_info = (sfp_cage_t*) sfp_cage_object->priv;
    when_null(sfp_cage_info, exit);

    amxd_object_t* sfp_object = amxd_dm_findf(sfp_get_dm(), SFP_CAGE_INDEX_XCVR_PATH, cage_index);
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
    return rv;
}

/**
 * @brief Handles the event when the Rx LOS (Loss of Signal) is cleared on an SFP.
 *
 * @param[in] args A pointer to a structure containing the arguments for the
 *                 Rx LOS cleared event, including the cage index.
 *
 * @return int Returns 0 on success, or a negative error code on failure.
 */
int sfpmgr_sfp_rxlos_cleared (amxc_var_t* args) {
    int rv = -1;
    int cage_index = GET_INT32(args, "Cage_Index");

    amxd_object_t* sfp_cage_object = amxd_dm_findf(sfp_get_dm(), SFP_CAGE_INDEX_PATH, cage_index);
    when_null(sfp_cage_object, exit);

    sfp_cage_t* sfp_cage_info = (sfp_cage_t*) sfp_cage_object->priv;
    when_null(sfp_cage_info, exit);

    amxd_object_t* sfp_object = amxd_dm_findf(sfp_get_dm(), SFP_CAGE_INDEX_XCVR_PATH, cage_index);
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
    return rv;
}

/**
 * @brief Updates the information for an SFP cage.
 *
 * @param[in] args A pointer to a structure containing the arguments for the
 *                 SFP cage update, including the cage index and configuration parameters.
 *
 * @return int Returns 0 on success, or a negative error code on failure.
 */
int sfpmgr_cage_info_update (amxc_var_t* args) {
    int rv = -1;
    int cage_index = GET_INT32(args, "Cage_Index");
    sfp_cage_t* sfp_cage_info = NULL;

    amxd_object_t* sfp_cage_object = amxd_dm_findf(sfp_get_dm(), SFP_CAGE_INDEX_PATH, cage_index);
    when_null(sfp_cage_object, exit);

    sfp_cage_info = (sfp_cage_t*) sfp_cage_object->priv;
    if(sfp_cage_info == NULL) {
        sfp_cage_info = calloc(1, sizeof(sfp_cage_t));
        when_null(sfp_cage_info, exit);
        sfp_cage_object->priv = sfp_cage_info;
    }

    sfp_cage_info->attachType = GET_INT32(args, "attachType");
    sfp_cage_info->cage_id = GET_INT32(args, "Cage_Index");
    const char* ifname = GET_CHAR(args, "ifName");
    strncpy(sfp_cage_info->ifName, ifname, strlen(ifname));
    SAH_TRACEZ_ERROR(ME, "Updated Cage Info [%d] \n", sfp_cage_info->cage_id);

    /* initialize the optical interface dm for this cage */
    optical_interface_dm_init(sfp_cage_info);

    rv = 0;

exit:
    return rv;
}


