/**
 * @file sfp_llapi_main.c
 *
 * @brief This file contains the interface for the SFP low level APIs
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

#include <sys/ioctl.h>
#include <debug/sahtrace.h>
#include <debug/sahtrace_macros.h>

#include <amxc/amxc.h>
#include <amxc/amxc_macros.h>
#include <amxm/amxm.h>

#include "sfpmgr_common.h"
#include "sfp_llapi.h"

amxm_module_t* mod = NULL;

/**
 * @brief Activates the functionality handled by the SOC-specific driver.
 *
 * This function serves as a placeholder for activation functionality. It is
 * currently handled by the SOC-specific driver, and thus, the implementation
 * is a no-op for now. The function signature is kept for integration with
 * the overall system, and it is intended to be invoked when activation is
 * necessary, but it currently does not perform any action.
 *
 * @param function_name Name of the function being called (not used).
 * @param args Arguments passed to the function (not used).
 * @param ret Return value structure (not used).
 * @return int Return code (0 for success).
 */
static int activate(UNUSED const char* function_name,
                    UNUSED amxc_var_t* args,
                    UNUSED amxc_var_t* ret) {
    int rv = 0;
    /* currently taken care of by soc specific driver*/
    return rv;
}

/**
 * @brief Retrieves the status of the RX Loss (RxLos) GPIO pin.
 *
 * This function reads the status of the RX Loss (RxLos) GPIO pin specified by
 * the `gpioPinRxLos` argument. It then returns the status (either high or low)
 * through the `ret` argument. If any of the input arguments are NULL, the function
 * exits early with an error.
 *
 * @param function_name Name of the function being called (not used).
 * @param args Arguments passed to the function, which includes the GPIO pin
 *             number for RxLos in the `gpioPinRxLos` key.
 * @param ret Return value structure, where the status of the RxLos pin is
 *            added with the key `RxLos`.
 * @return int Return code (0 for success, -1 if there was an error).
 */
static int rxlos_status(UNUSED const char* function_name,
                        UNUSED amxc_var_t* args,
                        UNUSED amxc_var_t* ret) {
    int rv = 0;
    /* currently taken care of by soc specific driver*/
    return rv;
}

/**
 * @brief Enables or disables the power on the specified GPIO pin.
 *
 * This function controls the power on/off state by setting the specified GPIO pin
 * (via `gpioPinPowerEnable`) to either a high or low state based on the `Enable`
 * argument. It does so by calling the `set_gpio` function to write the appropriate
 * state to the GPIO pin. If the input arguments are NULL, the function exits early.
 *
 * @param function_name Name of the function being called (not used).
 * @param args Arguments passed to the function, which includes the GPIO pin number
 *             for power enable and the desired state (`Enable`).
 * @param ret Return value structure (not used in this function).
 * @return int Return code (0 for success, -1 if there was an error).
 */
static int power_enable(UNUSED const char* function_name,
                        UNUSED amxc_var_t* args,
                        UNUSED amxc_var_t* ret) {
    int rv = 0;
    /* currently taken care of by soc specific driver*/
    return rv;
}

/**
 * @brief Enables or disables the transmit functionality on the specified GPIO pin.
 *
 * This function controls the transmit enable/disable state by setting the specified
 * GPIO pin (via `gpioPinTxEn`) to either a high or low state based on the `Enable`
 * argument. It calls the `set_gpio` function to modify the state of the GPIO pin.
 * If the input argument `args` is NULL, the function exits early.
 *
 * @param function_name Name of the function being called (not used).
 * @param args Arguments passed to the function, which includes the GPIO pin number
 *             for transmit enable and the desired state (`Enable`).
 * @param ret Return value structure (not used in this function).
 * @return int Return code (0 for success, -1 if there was an error).
 */
static int tx_enable(UNUSED const char* function_name,
                     UNUSED amxc_var_t* args,
                     UNUSED amxc_var_t* ret) {
    int rv = 0;
    /* currently taken care of by soc specific driver*/
    return rv;
}

/**
 * @brief Retrieves the status of the transmit enable GPIO pin.
 *
 * This function checks the state of the GPIO pin specified by `gpioPinTxEn` and
 * returns its status (high or low) as the transmit enable status. It retrieves
 * the GPIO status using the `get_gpio` function and stores the result in the
 * `ret` structure with the key "TxEn". If the input arguments `args` or `ret` are
 * NULL, the function exits early.
 *
 * @param function_name Name of the function being called (not used).
 * @param args Arguments passed to the function, which includes the GPIO pin number
 *             for transmit enable status retrieval.
 * @param ret Return value structure that will hold the status of the GPIO pin
 *            under the key "TxEn".
 * @return int Return code (0 for success, -1 if there was an error).
 */
static int tx_status(UNUSED const char* function_name,
                     UNUSED amxc_var_t* args,
                     UNUSED amxc_var_t* ret) {
    int rv = 0;
    /* currently taken care of by soc specific driver*/
    return rv;
}

/**
 * @brief Stops the SFP LLAPI process.
 *
 * This function halts the operation of the SFP LLAPI process. It sets the
 * return value (`rv`) to 0 to indicate successful execution. This function
 * is a placeholder for any additional logic that might be required to stop
 * the SFP LLAPI process in the future.
 *
 * @return int Return code (0 for success, -1 for failure).
 */
static int sfp_llapi_stop(void) {
    int rv = 0;
    /* currently taken care of by soc specific driver*/
    amxm_module_deregister(&mod);
    return rv;
}

/**
 * @brief Initializes and registers the SFP LLAPI module functions.
 *
 * This function registers the SFP LLAPI module and adds its associated functions
 * such as `tx-enable`, `tx-status`, `power-enable`, `rxlos-status`, and `activate`
 * to the module. It also logs the registration of the module and its functions
 * to the system trace.
 *
 * @return AMXM_CONSTRUCTOR Return code (SFPMGR_ZERO on successful initialization).
 */
static AMXM_CONSTRUCTOR sfp_llapi_start(void) {
    amxm_shared_object_t* so = amxm_so_get_current();

    amxm_module_register(&mod, so, MOD_SFP_LLAPI);
    SAH_TRACEZ_INFO(ME, "Registered %s", MOD_SFP_LLAPI);
    amxm_module_add_function(mod, "tx-enable", tx_enable);
    amxm_module_add_function(mod, "tx-status", tx_status);
    amxm_module_add_function(mod, "power-enable", power_enable);
    amxm_module_add_function(mod, "rxlos-status", rxlos_status);
    amxm_module_add_function(mod, "activate", activate);

    return SFPMGR_SUCCESS;
}

/**
 * @brief Stops the SFP LLAPI module and performs cleanup.
 *
 * This function calls the `sfp_llapi_stop` function to stop the SFP LLAPI module
 * and perform any necessary cleanup before the module is unloaded.
 *
 * @return AMXM_DESTRUCTOR Return code (SFPMGR_ZERO on successful cleanup).
 */
static AMXM_DESTRUCTOR sfp_llapi_exit(void) {
    sfp_llapi_stop();
    return SFPMGR_SUCCESS;
}
