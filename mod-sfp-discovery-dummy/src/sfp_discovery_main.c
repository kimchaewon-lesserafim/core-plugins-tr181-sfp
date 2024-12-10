/**
 * @file sfp_discovery_main.c
 *
 * @brief This file contains the interface for the SFP discovery mods to call in
 *
 * @details The SFP discovery module performs Cage Discovery and reporting.
 * It provides functions for discovering the cages present in the product,
 * stopping the discovery process, and handling timeout events.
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

#define SFP_CAGE_MAX 1
#define DISCOVERY_NS  "sfp-discovery"

amxm_module_t* mod = NULL;
static amxc_llist_t sfp_cage_list;

const char* MOD_DM_MNGR = "dm-mngr";

static void populate_args (amxc_var_t* args, int index, sfp_cage_t* cage_info);
static int discover_execute_function (const char* module_name,
                                      const char* func_name,
                                      amxc_var_t* args,
                                      amxc_var_t* ret);
/**
 * @brief Populates the argument structure with various cage and SFP module
 *        properties.
 *
 * This function populates the provided `args` structure with the properties of
 * the specified SFP cage and SFP module. It uses the `amxc_var_add_key`
 * function to add each piece of data to the argument structure. The arguments
 * include details such as the cage index, I2C chip addresses, GPIO pin settings,
 * and other SFP-related information.
 *
 * The function ensures that neither the `args` nor `cage_info` pointers are
 * null before proceeding. If either pointer is null, the function exits early
 * without performing any actions.
 *
 * @param args Pointer to the argument structure that will be populated with
 *             the cage and SFP module data.
 * @param index The index of the SFP cage (usually the cage ID or similar
 *              identifier).
 * @param cage_info Pointer to the `sfp_cage_t` structure containing the SFP
 *                  module and cage information to populate in the `args`.
 *
 * @return This function does not return a value.
 */
static void populate_args (amxc_var_t* args, int index, sfp_cage_t* cage_info) {
    when_null(args, exit);
    when_null(cage_info, exit);

    amxc_var_add_key(int32_t, args, "Cage_Index", 1);
    amxc_var_add_key(int32_t, args, "i2cChipAddressA0", 0x50);
    amxc_var_add_key(int32_t, args, "i2cChipAddressA2", 0x51);
    amxc_var_add_key(int32_t, args, "i2cBus", 0);
    amxc_var_add_key(int32_t, args, "gpioChipAddress", 0x100);
    amxc_var_add_key(int32_t, args, "gpioPinTxEn", 59);
    amxc_var_add_key(int32_t, args, "gpioPinRxLos", 49);
    amxc_var_add_key(int32_t, args, "gpioPinPowerEnable", 17);
    amxc_var_add_key(int32_t, args, "attachType", 0);
    amxc_var_add_key(int32_t, args, "sfpType", 2);
    amxc_var_add_key(cstring_t, args, "ifName", "gpondef");

    SAH_TRACEZ_INFO(ME, "Populated args for cage %d", index);

exit:
    return;
}

/**
 * @brief Executes a function within the specified module from the shared object.
 *
 * This function executes the specified function (`func_name`) in the given
 * module (`module_name`) of the shared object (`self`). It passes the provided
 * argument (`args`) and returns the result through the `ret` variable. If the
 * execution fails, the function logs an error.
 *
 * The function first retrieves the shared object using `amxm_get_so("self")`
 * and then fetches the desired module. If both the shared object and module
 * are valid, it proceeds to execute the function using `amxm_execute_function`.
 * If an error occurs, it logs a warning message.
 *
 * @param module_name The name of the module containing the function to be executed.
 * @param func_name The name of the function to execute within the module.
 * @param args A pointer to the arguments structure to pass to the function.
 * @param ret A pointer to the result structure where the function's result is stored.
 *
 * @return Returns the result of the function execution, or -1 if the execution
 *         failed.
 */
static int discover_execute_function (const char* module_name,
                                      const char* func_name,
                                      amxc_var_t* args,
                                      amxc_var_t* ret) {
    int rv = -1;
    amxm_shared_object_t* s_so = amxm_get_so("self");

    SAH_TRACEZ_INFO(ME, "discover_execute_function initiated %s", func_name);
    amxm_module_t* module = amxm_so_get_module(s_so, module_name);
    if((s_so) && (module)) {
        rv = amxm_execute_function("self", module_name, func_name, args, ret);
        when_failed_trace(rv, exit, WARNING, "Mod %s, func 'discover_execute_function' returned %d", module_name, rv);
    } else {
        SAH_TRACEZ_ERROR(ME, "Incorrect s_so or module %s", func_name);
    }

exit:
    return rv;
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
    discover_execute_function(MOD_DM_MNGR, "cage-info-update", &args, &ret);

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
 * @param function_name The name of the function (unused in this function).
 * @param args Pointer to the arguments (unused in this function).
 * @param ret Pointer to the return value (unused in this function).
 *
 * @return Returns a status code (-1 on failure, 0 on success).
 */
static int discover_cage (UNUSED const char* function_name,
                          UNUSED amxc_var_t* args,
                          UNUSED amxc_var_t* ret) {
    sfp_cage_t* cage_info;
    int board_index = 1;
    int cage_count = 0;
    int rv = -1;

    amxc_llist_init(&sfp_cage_list);
    SAH_TRACEZ_ERROR(ME, "Cage Discovery Initiated");
    for(cage_count = 0; cage_count < SFP_CAGE_MAX; cage_count++) {
        cage_info = calloc(1, sizeof(sfp_cage_t));
        if(!cage_info) {
            SAH_TRACEZ_ERROR(ME, "Failed to allocate memory for cage info");
            goto exit;
        }

        if(board_index >= 0) {
            amxc_llist_append(&sfp_cage_list, &cage_info->it);
            discover_update_cage_property(cage_count + 1, cage_info);
        } else {
            /* board info was not retrieved properly
             * in future keep retrying until a proper board id is obtained
             * and cage info are updated properly */
            SAH_TRACEZ_ERROR(ME, "CRITICAL: unable to handle cage discovery");
            free(cage_info);
        }
    }

exit:
    return rv;
}

/**
 * @brief Stops the SFP discovery process.
 *
 * This function serves as a placeholder for stopping the SFP discovery process.
 * Currently, it simply returns a success status code without performing any action.
 *
 * @return Returns a status code indicating the success of the operation (SFPMGR_SUCCESS).
 */
static int discovery_stop (void) {
    amxm_module_deregister(&mod);
    return SFPMGR_SUCCESS;
}

/**
 * @brief Initializes the SFP discovery module.
 *
 * This function initializes the SFP discovery process by registering the discovery
 * module and its associated functions. It also performs platform-specific
 * initialization 
 *
 * @return Returns a status code indicating the success of the initialization
 *         (SFPMGR_SUCCESS).
 */
static AMXM_CONSTRUCTOR sfp_discovery_init(void) {
    amxm_shared_object_t* so = amxm_so_get_current();

    amxm_module_register(&mod, so, DISCOVERY_NS);
    amxm_module_add_function(mod, "discover", discover_cage);
    return SFPMGR_SUCCESS;
}

/**
 * @brief Stops the SFP discovery process.
 *
 * This function stops the SFP discovery process by calling the appropriate
 * stopping function (`discovery_stop`). It cleans up any resources associated
 * with the discovery process.
 *
 * @return Returns a status code indicating the success of the stopping process
 *         (SFPMGR_SUCCESS).
 */
static AMXM_DESTRUCTOR sfp_discovery_stop(void) {
    discovery_stop();
    return SFPMGR_SUCCESS;
}
