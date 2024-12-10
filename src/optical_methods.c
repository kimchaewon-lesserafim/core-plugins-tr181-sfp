/**
 * @file optical_methods.c
 *
 * @brief This file contains the implementation of Optical Parameters.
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
#include <sys/sysinfo.h>
#include "sfpmgr.h"
#include "optical_if.h"

static int optical_if_populate_instance_data (sfp_cage_t* cage_info, amxd_trans_t* transaction);

/**
 * @brief Retrieves the system's uptime.
 *
 * This function fetches the system uptime using the `sysinfo` function,
 * which is part of the standard library for gathering system statistics.
 * It returns the uptime in seconds.
 *
 * @return Returns the system uptime in seconds if successful, or
 * 0 if the `sysinfo` call fails.
 */
static int get_system_uptime(void) {
    uint32_t uptime = 0;
    struct sysinfo info;

    if(sysinfo(&info) != 0) {
        SAH_TRACEZ_ERROR(ME, "sysinfo failed");
        return 0;
    }
    uptime = info.uptime;
exit:
    return uptime;
}

/**
 * @brief Updates the optical interface instance in the system.
 *
 * This function updates an instance of the "Optical.Interface" object in the
 * device model. It retrieves the relevant optical interface object, populates
 * its data with values from the corresponding cage information, and applies
 * changes to the device model. It also updates the transmission enabled status
 * based on the cage information.
 *
 * @param cage_info A pointer to the `sfp_cage_t` structure that holds the cage
 * information.
 * @param index The index representing the specific optical interface to be updated.
 *
 * @return Returns `amxd_status_ok` if the update was successful, or
 * `SFPMGR_INVALID` in case of failure.
 */
int optical_if_update_interface_instance (sfp_cage_t* cage_info, int index) {
    const char* intf_object = "Optical.Interface";
    const char* intf_format = "Optical.Interface.%d.";
    amxd_status_t rv = 0;
    optical_info_t* info = NULL;
    bool enabled = false;

    SAH_TRACEZ_IN(ME);
    amxd_dm_t* dm = sfp_get_dm();
    if(dm == NULL) {
        SAH_TRACEZ_ERROR(ME, "Failed getting dm");
        return SFPMGR_INVALID;
    }

    if(rv == amxd_status_ok) {
        amxd_object_t* optical_if_object = amxd_dm_findf(dm, intf_format, index);
        amxd_trans_t static_transaction;
        amxd_trans_init(&static_transaction);


        if(optical_if_object == NULL) {
            SAH_TRACEZ_ERROR(ME, "Couldnt retrieve Optical.Interface.%d\n", index);
            return SFPMGR_INVALID;
        }

        enabled = amxd_object_get_value(bool, optical_if_object, "Enable", NULL);

        if(optical_if_object->priv == NULL) {
            info = (optical_info_t*) calloc(1, sizeof(optical_info_t));
            if(!info) {
                SAH_TRACEZ_ERROR(ME, "Couldnt allocate optical info");
                return SFPMGR_INVALID;
            }
            optical_if_object->priv = info;
        } else {
            info = (optical_info_t*) optical_if_object->priv;
        }

        info->object = optical_if_object;
        info->last_change = get_system_uptime();
        info->sfp_index = cage_info->cage_id; /* sfp num */
        info->optical_if_index = index;       /* optical if index */
        info->cage_info = cage_info;          /* back reference to cage information */
        info->tx_enabled = false;             /* default assume tx not enabled when inserted */

        amxd_trans_set_attr(&static_transaction, amxd_tattr_change_ro, true);
        amxd_trans_select_object(&static_transaction, optical_if_object);

        optical_if_populate_instance_data(cage_info, &static_transaction);

        /* Save the changes */
        rv = amxd_trans_apply(&static_transaction, sfp_get_dm());

        // Clean up transaction resources
        amxd_trans_clean(&static_transaction);

        if(rv != amxd_status_ok) {
            SAH_TRACEZ_ERROR(ME, "Interface object updation failed");
            return SFPMGR_INVALID;
        }
        /* set the optical interface true on insertion */
        optical_interface_update_txen(cage_info, info, enabled);

    }

    SAH_TRACEZ_OUT(ME);
    return amxd_status_ok;
}

/**
 * @brief Clears the optical interface instance.
 *
 * This function clears the "SFPReference" parameter of a specific optical
 * interface instance in the device model, effectively resetting its reference.
 * It does this by finding the optical interface object corresponding to the
 * provided index, and then applying a transaction to clear the `SFPReference`
 * parameter value.
 *
 * @param cage_info A pointer to the `sfp_cage_t` structure containing the cage
 * information.
 * @param index The index of the optical interface to be cleared.
 *
 * @return Returns `amxd_status_ok` if the operation was successful, or
 * `SFPMGR_INVALID` in case of failure.
 */
int optical_if_clear_interface_instance (sfp_cage_t* cage_info, int index) {
    const char* intf_object = "Optical.Interface";
    const char* intf_format = "Optical.Interface.%d.";
    amxd_status_t rv = 0;
    optical_info_t* info = NULL;

    SAH_TRACEZ_IN(ME);
    amxd_dm_t* dm = sfp_get_dm();
    if(dm == NULL) {
        SAH_TRACEZ_ERROR(ME, "Failed getting dm");
        return SFPMGR_INVALID;
    }

    if(rv == amxd_status_ok) {
        amxd_object_t* optical_if_object = amxd_dm_findf(dm, intf_format, index);
        amxd_trans_t static_transaction;
        amxd_trans_init(&static_transaction);
        char sfpReference[256];
        if(optical_if_object == NULL) {
            SAH_TRACEZ_ERROR(ME, "Couldnt retrieve Optical.Interface.%d\n", index);
            return SFPMGR_INVALID;
        }
        amxd_trans_set_attr(&static_transaction, amxd_tattr_change_ro, true);
        amxd_trans_select_object(&static_transaction, optical_if_object);
        sfpReference[0] = '\0';
        setStringParam(&static_transaction, "SFPReference", sfpReference);
        /* Save the changes */
        rv = amxd_trans_apply(&static_transaction, sfp_get_dm());
        // Clean up transaction resources
        amxd_trans_clean(&static_transaction);
        if(rv != amxd_status_ok) {
            SAH_TRACEZ_ERROR(ME, "Interface object updation failed");
            return SFPMGR_INVALID;
        }
    }
    SAH_TRACEZ_OUT(ME);
    return amxd_status_ok;
}

/**
 * @brief Populates the optical interface instance data in a transaction.
 *
 * This function populates various parameters for an optical interface instance,
 * including its name, upstream status, lower layers, SFP reference, and status.
 * These parameters are set in the provided transaction, which will later be
 * applied to the device model.
 *
 * @param cage_info A pointer to the `sfp_cage_t` structure containing the cage
 * information.
 * @param transaction A pointer to the `amxd_trans_t` structure representing the
 * transaction to update the device model.
 *
 * @return Returns `amxd_status_ok` if the operation was successful, or an
 * appropriate error code in case of failure.
 */
static int optical_if_populate_instance_data (sfp_cage_t* cage_info, amxd_trans_t* transaction) {
    SAH_TRACEZ_IN(ME);
    char sfpReference[256];

    setStringParam(transaction, "Name", cage_info->ifName);
    setStringParam(transaction, "LowerLayers", OPTICAL_IF_LOWER_LAYER);
    setint32Param(transaction, "UpStream", OPTICAL_IF_DEFAULT_UPSTREAM);
    snprintf(sfpReference, sizeof(sfpReference), SFP_CAGE_INDEX_XCVR_PATH, cage_info->cage_id);
    setStringParam(transaction, "SFPReference", sfpReference);
    setStringParam(transaction, "Status", "Down");

    return amxd_status_ok;
}

/**
 * @brief Updates the transmission (TX) enable state of the optical interface's GPIO.
 *
 * This function toggles the TX GPIO pin to either enable or disable transmission
 * on the optical interface, based on the provided `enable` parameter. It updates
 * the GPIO pin that controls the transmission state, and depending on the platform,
 * it either calls the low-level API (LLAPI) or invokes platform-specific code to
 * enable or disable the GPIO power.
 *
 * @param cage_info A pointer to the `sfp_cage_t` structure containing information
 * about the SFP cage, including the GPIO pin.
 * @param optical_info A pointer to the `optical_info_t` structure holding optical
 * interface information. This parameter is cu.
 * @param enable A boolean value indicating whether to enable (`true`) or disable
 * (`false`) the TX GPIO power.
 *
 * @return Returns `SFPMGR_SUCCESS` to indicate successful execution.
 */
int optical_interface_update_txen (sfp_cage_t* cage_info, optical_info_t* optical_info, bool enable) {
    SAH_TRACEZ_IN(ME);
    if(enable) {
        SAH_TRACEZ_INFO(ME, "GPIO to be enabled");
        /* Set SFP GPIO power up */
        optical_if_tx_enable(cage_info, true);
        SAH_TRACEZ_INFO(ME, "GPIO Power is UP");
    } else {
        SAH_TRACEZ_INFO(ME, "GPIO to be disable");
        /* Set SFP GPIO power down */
        optical_if_tx_enable(cage_info, false);
        SAH_TRACEZ_INFO(ME, "GPIO Power is Down");
    }
    SAH_TRACEZ_OUT(ME);
    return SFPMGR_SUCCESS;
}

/**
 * @brief Handles the change in the enable state of the optical interface.
 *
 * This function is called when the enable state of the optical interface changes.
 * It performs actions based on whether the optical interface is being enabled
 * or disabled.
 * - When enabling the interface, it updates the hardware TX and performs a
 * link status check.
 * - When disabling the interface, it updates the DM status and brings down the
 * network interface using a system command.
 *
 * @param sig_name The name of the signal (unused in this function).
 * @param data The data associated with the signal, containing the parameters
 * such as "Enable" and "index".
 * @param priv Private data (unused in this function).
 *
 * @return None
 */
void _optical_interface_enable_changed(UNUSED const char* const sig_name,
                                       const amxc_var_t* const data,
                                       UNUSED void* const priv) {
    amxd_object_t* obj = amxd_dm_signal_get_object(sfp_get_dm(), data);
    sfp_cage_t* cage_info = NULL;
    optical_info_t* optical_info = NULL;
    bool enable;
    int index;
    int rv = SFPMGR_INVALID;

    SAH_TRACEZ_IN(ME);
    if(data == NULL) {
        SAH_TRACEZ_ERROR(ME, "data is NULL");
        return;
    }
    if(obj == NULL) {
        SAH_TRACEZ_ERROR(ME, "optical if obj is NULL");
        return;
    }
    enable = GETP_BOOL(data, "parameters.Enable.to");
    index = GET_UINT32(data, "index");

    optical_info = (optical_info_t*) obj->priv;
    when_null(optical_info, exit);

    cage_info = (sfp_cage_t*) optical_info->cage_info;
    when_null(cage_info, exit);

    /* set the HW Tx enable */
    optical_interface_update_txen(cage_info, optical_info, enable);

    /* Lets run through a link status check which is needed
     * when going from disabled to enabled */
    optical_interface_link_status(cage_info);

    if(enable == false) {
        char cmdBuffer[512];
        /* when going from enabled-> disabled
         * set the dm status to Disabled,  and if link status to down */
        optical_interface_dm_set_status(cage_info, "Disabled");
        snprintf(cmdBuffer, sizeof(cmdBuffer), "ip link set dev %s down", cage_info->ifName);
        rv = system(cmdBuffer);
        SAH_TRACEZ_INFO(ME, "%s, rv = %d", cmdBuffer, rv);

    }

exit:
    SAH_TRACEZ_OUT(ME);
    return;
}

/**
 * @brief Initializes the DM (Data Model) status for the optical interface.
 *
 * This function sets the initial DM status of the optical interface to "Down".
 * The status will later change based on insertion events and receive loss-of-signal
 * (LOS) events.
 *
 * @param cage_info Pointer to the `sfp_cage_t` structure, which contains
 * information about the optical interface and its hardware.
 *
 * @return int Returns the status of the operation (the result of
 * `optical_interface_dm_set_status`).
 */
int optical_interface_dm_init (sfp_cage_t* cage_info) {

    /* By default , the DM status should be down
     * it will change after insertion and
     * rx los events */
    SAH_TRACEZ_INFO(ME, "optical_interface_dm_set_status Down >>>>>> ");
    return optical_interface_dm_set_status(cage_info, "Down");
}

/**
 * @brief Sets the status of the optical interface in the Data Model (DM).
 *
 * This function sets the status of the optical interface identified by its
 * `cage_id` in the DM to the specified status. It applies the change in the DM
 * using a transaction.
 *
 * @param cage_info Pointer to the `sfp_cage_t` structure, which contains the
 * information about the optical interface and its hardware.
 * @param status The status to be set for the optical interface (e.g., "Up",
 * "Down", etc.).
 *
 * @return int Returns an integer status code. Typically `SFPMGR_INVALID` is
 * returned on failure.
 */
int optical_interface_dm_set_status (sfp_cage_t* cage_info, const char* status) {
    amxd_status_t retval = amxd_status_ok;
    amxd_object_t* if_instance = amxd_dm_findf(sfp_get_dm(),
                                               "Optical.Interface.%d", cage_info->cage_id);
    when_null(if_instance, exit);
    amxd_trans_t trans;
    amxd_trans_init(&trans);

    SAH_TRACEZ_IN(ME);
    SAH_TRACEZ_INFO(ME, "optical_interface_dm_set_status status %s>>>>>> ", status);
    when_null(if_instance, exit);

    amxd_trans_set_attr(&trans, amxd_tattr_change_ro, true);
    amxd_trans_select_object(&trans, if_instance);
    amxd_trans_set_value(cstring_t, &trans, "Status", status);
    amxd_trans_apply(&trans, sfp_get_dm());
    amxd_trans_clean(&trans);

exit:
    SAH_TRACEZ_OUT(ME);
    return SFPMGR_INVALID;
}

/**
 * @brief Updates the link status of the optical interface based on the current
 * SFP state.
 *
 * This function checks the current state of the optical interface and updates
 * its link status accordingly. If the link status is down (due to RX LOS or
 * removal), it brings the interface down. If the RX LOS condition is cleared,
 * the interface is brought up. The function also updates the status of the
 * interface in the Data Model (DM).
 *
 * @param cage_info Pointer to the `sfp_cage_t` structure, which contains the
 * information about the optical interface and its hardware state.
 *
 * @return int Returns `SFPMGR_SUCCESS` on success, or `SFPMGR_INVALID` on failure.
 */
int optical_interface_link_status (sfp_cage_t* cage_info) {
    amxd_object_t* if_instance = amxd_dm_findf(sfp_get_dm(),
                                               "Optical.Interface.%d", cage_info->cage_id);
    when_null(if_instance, exit);
    optical_info_t* optical_info = (optical_info_t*) if_instance->priv;
    int rv = SFPMGR_INVALID;
    char cmdBuffer[512];
    amxd_trans_t trans;

    when_null(optical_info, exit);

    SAH_TRACEZ_IN(ME);
    amxd_trans_init(&trans);
    if(!if_instance) {
        SAH_TRACEZ_ERROR(ME, "instance not found for optical.interface");
        amxd_trans_clean(&trans);
        return SFPMGR_INVALID;
    }

    bool enabled = amxd_object_get_value(bool, if_instance, "Enable", NULL);
    if(!enabled) {
        SAH_TRACEZ_ERROR(ME, "Optical Interface %d is not enabled", cage_info->cage_id);
        amxd_trans_clean(&trans);
        return SFPMGR_INVALID;
    }

    if((cage_info->state == SFP_STATE_RX_LOS) || (cage_info->state == SFP_STATE_REMOVED)) {
        snprintf(cmdBuffer, sizeof(cmdBuffer), "ip link set dev %s down", cage_info->ifName);
        SAH_TRACEZ_INFO(ME, "%s", cmdBuffer);
        rv = system(cmdBuffer);
        if(rv >= 0) {
            amxd_trans_set_attr(&trans, amxd_tattr_change_ro, true);
            amxd_trans_select_object(&trans, if_instance);
            amxd_trans_set_value(cstring_t, &trans, "Status", "Down");
            amxd_trans_apply(&trans, sfp_get_dm());
            optical_info->last_change = get_system_uptime();
        }

    } else if(cage_info->state == SFP_STATE_RX_LOS_CLEARED) {
        snprintf(cmdBuffer, sizeof(cmdBuffer), "ip link set dev %s up", cage_info->ifName);
        SAH_TRACEZ_INFO(ME, "ip link set dev up : %s", cmdBuffer);
        rv = system(cmdBuffer);
        if(rv >= 0) {
            amxd_trans_set_attr(&trans, amxd_tattr_change_ro, true);
            amxd_trans_select_object(&trans, if_instance);
            amxd_trans_set_value(cstring_t, &trans, "Status", "Up");
            amxd_trans_apply(&trans, sfp_get_dm());
            optical_info->last_change = get_system_uptime();
        }
    }
    amxd_trans_clean(&trans);

exit:
    SAH_TRACEZ_OUT(ME);
    return SFPMGR_SUCCESS;
}

/**
 * @brief Handles the read operation for the LastChange parameter of an optical
 * interface object.
 *
 * This function calculates and returns the time since the last change for the
 * optical interface, based on the system's uptime. It ensures that the LastChange
 * timestamp is valid and computes the difference between the current uptime and
 * the last change. If the object is in an invalid state (e.g., missing private
 * data), an error is returned.
 *
 * @param object Pointer to the `amxd_object_t` that represents the optical
 * interface object.
 * @param param Pointer to the `amxd_param_t`, unused in this case.
 * @param reason The reason for the action, should be `action_param_read`. If not,
 * an error is returned.
 * @param args Pointer to the arguments for the action, unused in this case.
 * @param retval Pointer to the `amxc_var_t` where the result will be stored
 * (time since last change).
 * @param priv Pointer to the private data, unused in this case.
 *
 * @return amxd_status_t Returns `amxd_status_ok` on success, or an error code
 * on failure.
 */
amxd_status_t _lastchange_on_read(amxd_object_t* const object,
                                  UNUSED amxd_param_t* const param,
                                  amxd_action_t reason,
                                  UNUSED const amxc_var_t* const args,
                                  amxc_var_t* const retval,
                                  UNUSED void* priv) {
    amxd_status_t rv = amxd_status_unknown_error;
    optical_info_t* optical_info = NULL;
    uint32_t since_change = 0;
    uint32_t uptime = 0;
    char* path = NULL;

    SAH_TRACEZ_IN(ME);
    if(reason != action_param_read) {
        SAH_TRACEZ_ERROR(ME, "wrong reason, expected action_param_read(%d) got %d", action_param_read, reason);
        rv = amxd_status_invalid_action;
        goto exit;
    }

    /* Check if retval is NULL */
    if(retval == NULL) {
        SAH_TRACEZ_ERROR(ME, "retval is NULL");
        rv = amxd_status_invalid_value;
        goto exit;
    }

    /* retval needs to be set, in case of error lastchange will be 0 */
    amxc_var_set_uint32_t(retval, 0);

    /* Check if the object is NULL */
    if(object == NULL) {
        SAH_TRACEZ_ERROR(ME, "optical object cannot be null");
        rv = amxd_status_invalid_value;
        goto exit;
    }

    path = amxd_object_get_path(object, AMXD_OBJECT_INDEXED);
    /**
     * This function is called when the object with the LastChange parameter is
     * is being created. Then 'object->priv' is still NULL. Therefore do not log
     * an error if 'object->priv' is NULL.
     */
    if(object->priv == NULL) {
        SAH_TRACEZ_INFO(ME, "object %s has no private data", path);
        rv = amxd_status_invalid_value;
        goto exit;
    }

    optical_info = (optical_info_t*) object->priv;

    uptime = get_system_uptime();
    if(uptime < optical_info->last_change) {
        SAH_TRACEZ_ERROR(ME, "UpTime is smaller than last change");
        rv = amxd_status_invalid_value;
        goto exit;
    }
    since_change = uptime - optical_info->last_change;
    if(amxc_var_set_uint32_t(retval, since_change) != 0) {
        SAH_TRACEZ_ERROR(ME, "Failed to set lastchange");
        goto exit;
    }
    rv = amxd_status_ok;

exit:
    if(path) {
        free(path);
    }

    SAH_TRACEZ_OUT(ME);
    return rv;
}

/**
 * @brief Updates the optical signal levels (transmit and receive) for an optical
 * interface.
 *
 * This function updates the signal levels for the optical interface based on
 * the provided `sfp_ethtool` values. It retrieves the device instance for the
 * specified cage ID, and applies the transmit and receive power values to the
 * relevant device management object (DM). The transmit power is scaled by a
 * factor of 100 for storage, and the receive power is similarly scaled.
 *
 * @param sfp_ethtool Pointer to the `sfp_ethtool_t` structure that contains
 * the signal power values.
 *
 * @return int Returns 0 on success, or -1 if the operation fails.
 */
int optical_interface_update_signal_level_params(sfp_ethtool_t* sfp_ethtool) {
    amxd_trans_t trans;
    amxd_object_t* if_instance = NULL;
    amxd_status_t dm_status;
    int cage_id = 1, rv = -1, tx_power = 0, rx_power = 0;

    when_null_trace(sfp_ethtool, exit, ERROR, "sfp_ethtool is NULL");

    tx_power = sfp_ethtool->tx_power * 100;
    rx_power = sfp_ethtool->rx_power * 100;

    // Initialize the transaction
    amxd_trans_init(&trans);

    // Find the device instance object using the cage ID
    if_instance = amxd_dm_findf(sfp_get_dm(), "Optical.Interface.%d", cage_id);
    when_null_trace(if_instance, exit, ERROR, "Failed to find device instance for cage ID %d", cage_id);

    // Set the transaction attributes
    amxd_trans_set_attr(&trans, amxd_tattr_change_ro, true);
    amxd_trans_select_object(&trans, if_instance);

    setint32Param(&trans, "TransmitOpticalLevel", tx_power);
    setint32Param(&trans, "OpticalSignalLevel", rx_power);

    // Apply the transaction
    dm_status = amxd_trans_apply(&trans, sfp_get_dm());
    if(dm_status != amxd_status_ok) {
        SAH_TRACEZ_ERROR(ME, "Failed to apply DM transaction, status=%d", dm_status);
        rv = -1;
        goto exit;
    }

    //successfull execution
    rv = 0;

exit:
    amxd_trans_clean(&trans);
    return rv;
}
