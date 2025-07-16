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


static amxc_llist_t sfp_cage_list;

static amxp_timer_t* s_timer_discovery = NULL;
static sfp_discovery_timer_data_t* s_timer_data = NULL;

static void populate_args (amxc_var_t* args, int index, sfp_cage_t* cage_info);
static void discovery_timeout_handle (amxp_timer_t* timer, void* priv);
static int get_buffer_values(long* buffer_0_decimal, long* buffer_3_decimal, long* buffer_6_decimal, long* buffer_12_decimal, char* buffer_36, char* ifname);
int read_rxlos(char* output_buffer, size_t buffer_size, char* ifname);
int get_number_of_cages(void);
int populate_cage(int cage_index, sfp_cage_t* cage_info);

// Global variable to hold the parsed JSON data
size_t max_cage = 0;

/**
 * @brief Populates the argument structure with SFP cage and module properties.
 *
 * This function fills the provided `args` structure with data from the specified
 * SFP cage and module, including the cage index, I2C addresses, GPIO settings,
 * and other relevant information. It ensures that both the `args` and `cage_info`
 * pointers are valid before proceeding.
 *
 * @param args Pointer to the argument structure to be populated.
 * @param index The index of the SFP cage.
 * @param cage_info Pointer to the structure containing the SFP cage and module data.
 *
 * @return void This function does not return any value.
 */
static void populate_args (amxc_var_t* args, int index, sfp_cage_t* cage_info) {
    when_null(args, exit);
    when_null(cage_info, exit);

    int cage_number = index;
    amxd_object_t* sfp_cage_obj = amxd_dm_findf(sfp_get_dm(), SFP_CAGE_PATH, cage_number);

    if(sfp_cage_obj != NULL) {
        cstring_t ifName = amxd_object_get_value(cstring_t, sfp_cage_obj, "Name", NULL);
        amxc_var_add_key(int32_t, args, "Cage_Index", cage_number);
        amxc_var_add_key(cstring_t, args, "ifName", ifName);
        amxc_var_add_key(int32_t, args, "attachType", cage_info->attachType);
        amxc_var_add_key(int32_t, args, "sfpType", cage_info->sfp_type);
        free(ifName);
    } else {
        SAH_TRACEZ_INFO(ME, "Failed to get SFPCage object for the index passed %d", index);
    }

exit:
    return;
}

/**
 * @brief Updates the cage property with the provided cage index and cage info.
 *
 * This function initializes arguments and return variables, populates the
 * arguments with cage-specific information, and then invokes the "cage-info-update"
 * function via the "discover_execute_function" to update the cage's property.
 *
 * @param cage_index The index of the cage to update.
 * @param cage_info  A pointer to the sfp_cage_t structure containing the cage info.
 *
 * @return Returns SFPMGR_SUCCESS on successful execution.
 */
static int discover_update_cage_property (int cage_index, sfp_cage_t* cage_info) {
    amxc_var_t args;
    amxc_var_t ret;

    amxc_var_init(&ret);
    amxc_var_set_type(&ret, AMXC_VAR_ID_HTABLE);
    amxc_var_init(&args);
    amxc_var_set_type(&args, AMXC_VAR_ID_HTABLE);

    populate_args(&args, cage_index, cage_info);
    SAH_TRACEZ_INFO(ME, "discover_execute_function cage-info-update");
    sfpmgr_cage_info_update(&args, cage_info);

    amxc_var_clean(&args);
    amxc_var_clean(&ret);

    return SFPMGR_SUCCESS;
}

/**
 * @brief Initiates the discovery process for SFP cages on the current board.
 *
 * This function allocates memory for each cage's information, retrieves the
 * cage's properties based on the board index, and updates the cage properties.
 * It also starts a discovery timer to complete the SFP discovery process after
 * a timeout. In case of memory allocation failure or other issues, error messages
 * are logged and the process exits gracefully.
 *
 * @return Returns a status code (-1 on failure, 0 on success).
 */
int discover_cage (void) {
    sfp_cage_t* cage_info;
    int cage_count = 0;
    int rv = SFPMGR_INVALID;

    rv = get_number_of_cages();
    if(rv != SFPMGR_SUCCESS) {
        SAH_TRACEZ_ERROR(ME, "Failed to get num of cages");
        goto exit;
    }

    amxc_llist_init(&sfp_cage_list);
    SAH_TRACEZ_ERROR(ME, "Cage Discovery Initiated");


    for(cage_count = 0; cage_count < get_max_cage(); cage_count++) {
        cage_info = calloc(1, sizeof(sfp_cage_t));
        if(!cage_info) {
            SAH_TRACEZ_ERROR(ME, "Failed to allocate memory for cage info");
            goto exit;
        }

        rv = populate_cage(cage_count + 1, cage_info);
        if(rv != SFPMGR_SUCCESS) {
            SAH_TRACEZ_ERROR(ME, "Failed to populate cage");
            goto exit;
        }
        amxc_llist_append(&sfp_cage_list, &cage_info->it);
        discover_update_cage_property(cage_count + 1, cage_info);
    }

    s_timer_data = calloc(1, sizeof(sfp_discovery_timer_data_t));
    if(!s_timer_data) {
        SAH_TRACEZ_ERROR(ME, "Failed to allocate memory for timer data");
        goto exit;
    }

    if(amxp_timer_new(&s_timer_discovery, discovery_timeout_handle, s_timer_data) != 0) {
        SAH_TRACEZ_ERROR(ME, "Failed to create timer to delivery complete callback");
        goto exit;
    }
    amxp_timer_set_interval(s_timer_discovery, DISCOVERY_TIMEOUT_SEC);
    amxp_timer_start(s_timer_discovery, 1000);
    SAH_TRACEZ_ERROR(ME, "Started SFP discovery timer");

exit:
    return rv;
}

/**
 * @brief Handles the timeout event for SFP discovery process.
 *
 * This function is called when the discovery timeout occurs. It iterates through
 * the list of SFP cages, checks if an SFP is present and if the RX loss of signal
 * (Rx LOS) condition exists. Based on the results, it updates the state of the
 * corresponding cage and processes the discovery information for each cage.
 *
 * @param[in] timer Unused timer object.
 * @param[in] priv  Unused private data pointer.
 *
 * @return None.
 */
static void discovery_timeout_handle (UNUSED amxp_timer_t* timer, UNUSED void* priv) {
    sfp_cage_t* cage_info = NULL;
    int rv = SFPMGR_INVALID;
    amxc_llist_for_each(it, &sfp_cage_list) {
        bool sfp_present = false;
        bool sfp_rx_los = true;
        int prev_state = 0;
        cage_info = amxc_llist_it_get_data(it, sfp_cage_t, it);
        if(!cage_info) {
            continue;
        }
        prev_state = cage_info->state;
        SAH_TRACEZ_INFO(ME, "Discovering cage %d ifname %s",
                        cage_info->cage_id,
                        cage_info->ifName);
        rv = discover_detect_sfp(&sfp_present, &sfp_rx_los,
                                 &cage_info->sfp_type, &cage_info->attachType, cage_info->ifName);
        if(rv == SFPMGR_SUCCESS) {
            SAH_TRACEZ_INFO(ME, "discovery processed in cage %d", cage_info->cage_id);
            discover_update_cage_state(cage_info, sfp_present, sfp_rx_los);
            discover_state_functions(cage_info, prev_state);
        } else {
            SAH_TRACEZ_ERROR(ME, "Error detecting SFP %d SFP DISCOVERY >>> ", cage_info->cage_id);
        }
    }
    return;
}

/**
 * @brief Updates the state of an SFP cage based on the presence and Rx LOS status of the SFP.
 *
 * This function updates the state of the specified SFP cage based on whether the SFP is present
 * and if the receive loss of signal (Rx LOS) condition is detected. The cage's state is set to one
 * of the following values:
 * - `SFP_STATE_RX_LOS_CLEARED` if the SFP is present and Rx LOS is cleared.
 * - `SFP_STATE_RX_LOS` if the SFP is present and Rx LOS is active.
 * - `SFP_STATE_REMOVED` if the SFP is not present.
 *
 * @param[in] cage_info Pointer to the SFP cage structure to be updated.
 * @param[in] sfp_present Boolean flag indicating if the SFP is present.
 * @param[in] sfp_rx_los Boolean flag indicating if Rx LOS is detected.
 *
 * @return None
 */
void discover_update_cage_state (sfp_cage_t* cage_info, bool sfp_present, bool sfp_rx_los) {
    if(sfp_present && !sfp_rx_los) {
        cage_info->state = SFP_STATE_RX_LOS_CLEARED;
    } else if(sfp_present && sfp_rx_los) {
        cage_info->state = SFP_STATE_RX_LOS;
    } else if(!sfp_present) {
        cage_info->state = SFP_STATE_REMOVED;
    }
    SAH_TRACEZ_INFO(ME, "SFP DISCOVER TIMER: Updated cage[%d] state to %d",
                    cage_info->cage_id, cage_info->state);
}

/**
 * @brief Handles state transitions for an SFP cage and performs the corresponding actions.
 *
 * This function compares the current and previous states of the SFP cage and triggers actions
 * based on the transition between states. The actions include handling insertions, removals,
 * and clearing the Rx LOS (Loss of Signal) condition. It ensures that each state change is processed
 * at least once using a flag to account for identical states, which is particularly important for GBE systems.
 *
 * - If the state transitions to `SFP_STATE_RX_LOS_CLEARED`, actions for insertion and clearing the Rx LOS
 *   are triggered based on the previous state.
 * - If the state transitions to `SFP_STATE_RX_LOS`, it handles clearing Rx LOS if transitioning from
 *   `SFP_STATE_RX_LOS_CLEARED` and triggers actions for insertion from `SFP_STATE_REMOVED`.
 * - If the state is `SFP_STATE_REMOVED`, the SFP module is removed and actions for removal are triggered.
 *
 * @param[in] cage_info Pointer to the SFP cage structure holding the current state.
 * @param[in] prev_state The previous state of the SFP cage.
 *
 * @return Returns 0 on success, or an error code if any issues occur.
 */
int discover_state_functions (sfp_cage_t* cage_info, int prev_state) {
    SAH_TRACEZ_INFO(ME, " SFP DISCOVERY >>>> Cage[%d] prev state %d current state %d",
                    cage_info->cage_id, prev_state, cage_info->state);

    if(cage_info == NULL) {
        SAH_TRACEZ_ERROR(ME, "cage_info is NULL");
        return SFPMGR_INVALID;
    }

    /* flag was introduced to ensure all necessary functions execute at least once,
       even if the states are identical, as observered in GBE */

    static bool initial_check = true;

    if(((int) cage_info->state == prev_state) && (initial_check == false)) {
        return SFPMGR_SUCCESS;
    }

    initial_check = false;

    if(cage_info->state == SFP_STATE_RX_LOS_CLEARED) {
        if(prev_state == SFP_STATE_REMOVED) {
            SAH_TRACEZ_INFO(ME, "Insert action");
            discover_insert_action(cage_info, true);
            discover_rxlos_clear(cage_info, true);
        }
        if(prev_state == SFP_STATE_RX_LOS) {
            discover_rxlos_clear(cage_info, true);
        }
    } else if(cage_info->state == SFP_STATE_RX_LOS) {
        if(prev_state == SFP_STATE_RX_LOS_CLEARED) {
            discover_rxlos_clear(cage_info, false);
        }
        if(prev_state == SFP_STATE_REMOVED) {
            SAH_TRACEZ_INFO(ME, "Insert action");
            discover_insert_action(cage_info, true);
            discover_rxlos_clear(cage_info, false);
        }
    } else if((cage_info->state == SFP_STATE_REMOVED) && (prev_state != SFP_STATE_REMOVED)) {
        SAH_TRACEZ_INFO(ME, "Remove");
        discover_insert_action(cage_info, false);
    }
    return SFPMGR_SUCCESS;
}

/**
 * @brief Handles actions for inserting or removing an SFP (Small Form-factor Pluggable) module.
 *
 * This function performs the necessary actions based on whether an SFP module is inserted or removed.
 * It prepares the argument structure, sets up the appropriate actions, and calls the relevant
 * functions to handle SFP insertion or removal. The actions are logged for visibility.
 *
 * - If the `inserted` parameter is `false`, it triggers the removal action for the SFP.
 * - If the `inserted` parameter is `true`, it triggers the insertion action for the SFP.
 *
 * @param[in] cage_info Pointer to the `sfp_cage_t` structure containing the SFP cage information.
 * @param[in] inserted A boolean indicating whether the SFP is inserted (`true`) or removed (`false`).
 *
 * @return None
 */
void discover_insert_action (sfp_cage_t* cage_info, bool inserted) {
    amxc_var_t args;
    amxc_var_t ret;

    amxc_var_init(&args);
    amxc_var_set_type(&args, AMXC_VAR_ID_HTABLE);
    amxc_var_init(&ret);
    amxc_var_set_type(&ret, AMXC_VAR_ID_HTABLE);

    populate_args(&args, cage_info->cage_id, cage_info);
    if(inserted == false) {
        SAH_TRACEZ_INFO(ME, "discover_execute_function sfp-removed");
        sfpmgr_sfp_removed(&args);
    } else {
        SAH_TRACEZ_INFO(ME, "discover_execute_function sfp-inserted");
        sfpmgr_sfp_inserted(&args);
    }
    amxc_var_clean(&args);
    amxc_var_clean(&ret);
}

/**
 * @brief Handles the event of clearing or setting the Loss of Signal (Rx LOS) for an SFP module.
 *
 * This function performs actions based on whether the Rx LOS condition is cleared or set.
 * It prepares the argument structure and calls the relevant functions to either trigger the
 * SFP Rx LOS action or clear the condition. The actions are logged for visibility.
 *
 * - If the `cleared` parameter is `false`, it triggers the Rx LOS action for the SFP.
 * - If the `cleared` parameter is `true`, it clears the Rx LOS condition for the SFP.
 *
 * @param[in] cage_info Pointer to the `sfp_cage_t` structure containing the SFP cage information.
 * @param[in] cleared A boolean indicating whether the Rx LOS condition is cleared (`true`) or set (`false`).
 *
 * @return None
 */
void discover_rxlos_clear (sfp_cage_t* cage_info, bool cleared) {
    amxc_var_t args;
    amxc_var_t ret;

    amxc_var_init(&args);
    amxc_var_set_type(&args, AMXC_VAR_ID_HTABLE);
    amxc_var_init(&ret);
    amxc_var_set_type(&ret, AMXC_VAR_ID_HTABLE);

    populate_args(&args, cage_info->cage_id, cage_info);
    if(cleared == false) {
        SAH_TRACEZ_INFO(ME, "discover_execute_function sfp-rx-los");
        sfpmgr_sfp_rxlos(&args);
    } else {
        SAH_TRACEZ_INFO(ME, "discover_execute_function sfp-rx-los-cleared");
        sfpmgr_sfp_rxlos_cleared(&args);
    }
    amxc_var_clean(&args);
    amxc_var_clean(&ret);
}


/**
 * @brief Detects the presence and type of an SFP module based on the cage's I2C data.
 *
 * This function reads values from buffers associated with the SFP module and determines:
 * - Whether the SFP module is present.
 * - The loss of signal (Rx LOS) status of the SFP.
 * - The type of the SFP module (Copper, GPON, XGSPON, or Active Ethernet).
 *
 * It reads from I2C buffers, checks the Rx LOS state, and determines the SFP type based on the nominal bitrate.
 * The results are stored in the provided output parameters.
 *
 * @param[out] present A pointer to a boolean indicating whether the SFP is present (`true`) or not (`false`).
 * @param[out] rx_los A pointer to a boolean indicating the status of the Rx Loss of Signal (`true` if there is LOS, `false` otherwise).
 * @param[out] sfp_type A pointer to an integer that will be set to the detected SFP type (e.g., `GPON`, etc.).
 * @param[out] attach_type A pointer to an integer that will be set to the detected attachment type (e.g., SFP).
 * @param[in] ifName The interface name associated with the SFP module, used to retrieve buffer values and check Rx LOS state.
 *
 * @return Returns `true` if detection was successful, `false` otherwise.
 */
int discover_detect_sfp (bool* present, bool* rx_los, sfp_types_e* sfp_type, sfp_attach_type_e* attach_type, char* ifName) {
    /* current implementation seems to be always working on one i2c bus
     * in future have to extend to work on more than one */
    long buffer_0, buffer_3, buffer_6;
    long br_nominal_value = 0;
    char buffer_36[BUFFER_SIZE] = {0};

    int retval = get_buffer_values(&buffer_0, &buffer_3, &buffer_6, &br_nominal_value, buffer_36, ifName);

    if(retval != SFPMGR_SUCCESS) {
        SAH_TRACEZ_ERROR(ME, "Failed to get ethtool buffer values");
        return SFPMGR_INVALID;
    }

    SAH_TRACEZ_INFO(ME, "offset values %ld %ld %ld %ld %s %s", buffer_0, buffer_3, buffer_6, br_nominal_value, buffer_36, ifName);
    *sfp_type = SFP_UNSUPPORTED;
    *attach_type = SFP_ATTACH_TYPE_SFP;

    if(buffer_0 == 0) {
        *present = false;
        *rx_los = true;
    } else {
        *present = true;
        char state_output[10];
        int result = read_rxlos(state_output, sizeof(state_output), ifName);
        *rx_los = true;

        if((buffer_0 == 2) || (buffer_0 == 7)) {
            *attach_type = SFP_ATTACH_TYPE_SFF;
        }

        if(result == SFPMGR_SUCCESS) {
            if(strcmp(state_output, "UP\n") == 0) {
                *rx_los = false;
            }
        } else {
            SAH_TRACEZ_ERROR(ME, "Failed to read rx_los value");
            return SFPMGR_INVALID;
        }

        if(((buffer_3 & 0xF0) != 0) || ((buffer_6 & 0xF3) != 0)) {
            *sfp_type = SFP_OPTICAL_ETHERNET;
        } else if((buffer_6 & 0xC) != 0) {
            *sfp_type = SFP_ELECTRICAL_ETHERNET;
        } else {
            if((br_nominal_value >= 12) && (br_nominal_value <= 25)) {
                *sfp_type = SFP_GPON;
            } else if(br_nominal_value >= 80) {
                *sfp_type = SFP_XGSPON;
            }
        }
        SAH_TRACEZ_INFO(ME, "discover_detect_sfp sfp_type %d attach_type %d", *sfp_type, *attach_type);
    }
    return SFPMGR_SUCCESS;
}

/**
 * @brief Stops the SFP discovery process.
 *
 * @return Returns a status code indicating the success of the operation (SFPMGR_SUCCESS).
 */
int discovery_stop (void) {
    amxp_timer_delete(&s_timer_discovery);
    free(s_timer_data);
    s_timer_data = NULL;
    return SFPMGR_SUCCESS;
}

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
static int get_buffer_values(long* buffer_0_decimal, long* buffer_3_decimal, long* buffer_6_decimal, long* buffer_12_decimal, char* buffer_36, char* ifname) {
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
int read_rxlos(char* output_buffer, size_t buffer_size, char* ifname) {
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

/**
 * @brief Retrieves the number of cages from the JSON data.
 *
 * This function checks if the "cage_info" array exists in the loaded JSON
 * data and returns the number of cages. If the JSON data is not loaded or
 * the array is missing, it returns an error.
 *
 * @return int 0 if successful, -1 if there is an error (data not loaded or
 *              array not found).
 */
int get_number_of_cages(void) {
    amxd_object_t* sfps_obj = amxd_dm_findf(sfp_get_dm(), SFPS_PATH);
    uint32_t cages_count = 0;

    when_null(sfps_obj, exit);

    cages_count = amxd_object_get_value(uint32_t, sfps_obj, "SFPCageNumberOfEntries", NULL);

exit:
    set_max_cage(cages_count);
    return SFPMGR_SUCCESS;
}

/**
 * @brief Retrieves the maximum number of cages.
 *
 * This function returns the maximum number of cages stored in the `max_cage` variable.
 *
 * @return int The maximum number of cages.
 */
int get_max_cage(void) {
    SAH_TRACEZ_INFO(ME, "Max cage: %d", max_cage);
    return max_cage;
}

void set_max_cage(size_t maxcage) {
    max_cage = maxcage;
}

/**
 * @brief Fills the SFP cage information.
 *
 * This function retrieves cage details using the given index and populates the provided
 * `sfp_cage_t` structure with the cage's ID, interface name, and attachment type.
 *
 * @param cage_index The index of the SFP cage.
 * @param cage_info Pointer to the structure to store cage information.
 *
 * @return 0 on success, -1 if no information is found.
 */
int populate_cage(int cage_index, sfp_cage_t* cage_info) {
    amxd_object_t* sfp_cage_obj = amxd_dm_findf(sfp_get_dm(), SFP_CAGE_PATH, cage_index);

    if(!sfp_cage_obj) {
        SAH_TRACEZ_ERROR(ME, "Error: Failed to get SFPCage object with index %d", cage_index);
        return SFPMGR_INVALID;
    }

    cstring_t ifName = amxd_object_get_value(cstring_t, sfp_cage_obj, "Name", NULL);

    cage_info->cage_id = cage_index;
    strncpy(cage_info->ifName, ifName, sizeof(cage_info->ifName));

    free(ifName);

    return SFPMGR_SUCCESS;
}

/**
 * @brief Frees memory allocated for SFP cage objects.
 *
 * This function iterates through all SFP cages and frees the memory
 * allocated for each cage object, including transceiver and optical
 * information.
 */
void free_cage(void) {
    amxc_llist_clean(&sfp_cage_list, NULL);
    for(int i = 1; i <= get_max_cage(); i++) {
        sfp_cage_t* cage_info = get_sfp_cage_info(i);
        if(cage_info != NULL) {
            free(cage_info);
        }

        sfp_info_t* sfp_info = get_sfp_cage_info_trans(i);
        if(sfp_info != NULL) {
            free(sfp_info);
        }

        optical_info_t* optical_info = get_sfp_cage_info_optical(i);
        if(optical_info != NULL) {
            free(optical_info);
        }
    }
}

