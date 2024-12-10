/**
 * @file optical_if_detect.c
 *
 * @brief This file contains the functions to detect optical device.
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
#include "sfpmgr_gpio.h"

/**
 * @brief Checks if an SFP module is inserted in the cage.
 *
 * The function checks if the inserted SFP is of type "SFP_AE"
 * and returns true for optical ethernet pluggables inserted.
 *
 * @param[in] cage_info Pointer to the `sfp_cage_t` structure that contains
 *                      information about the SFP module's state and type.
 *
 * @return Returns `SFPMGR_TRUE` if the SFP module is inserted and of type
 *         `SFP_AE`; otherwise returns `SFPMGR_TRUE` if the module is not
 *         inserted or the type is not `SFP_AE`.
 */
int optical_is_sfp_inserted (sfp_cage_t* cage_info) {
    if(cage_info->state != SFP_STATE_REMOVED) {
        if(cage_info->sfp_type == SFP_AE) {
            return SFPMGR_TRUE;
        }
    }
    return SFPMGR_FALSE;
}

/**
 * @brief Enables or disables the transmission (Tx) for the SFP module.
 *
 * This function controls the power state of the SFP module's transmission
 * by setting the GPIO pin corresponding to the transmission enable signal.
 * If the `enable` parameter is `true`, the function powers up the SFP's
 * transmission. If `enable` is `false`, it powers down the transmission.
 * This function interacts with SFPMGR LLAPI interface to control the
 * power state of the SFP.
 *
 * @param[in] cage_info Pointer to the `sfp_cage_t` structure that holds the
 *                      information about the SFP module, including GPIO
 *                      pin configurations.
 * @param[in] enable Boolean value indicating whether to enable (true) or
 *                  disable (false) the transmission for the SFP module.
 *
 * @return Returns `SFPMGR_TRUE` after successfully enabling or disabling
 *         the transmission.
 */
int optical_if_tx_enable(sfp_cage_t* cage_info, bool enable) {
    if(enable) {
        // Set SFP GPIO power up
        sfpmgr_gpio_set(cage_info->cage_id, cage_info->gpioPinTxEn, true); // update the status information/
        SAH_TRACEZ_INFO(ME, "successfully powered up SFP GPIO");
    } else {
        // Set SFP GPIO power down
        sfpmgr_gpio_set(cage_info->cage_id, cage_info->gpioPinTxEn, false); // update the status information/
        SAH_TRACEZ_INFO(ME, "Successfully powered down SFP GPIO");
    }
    return SFPMGR_TRUE;
}

/**
 * @brief Checks if an optical ethernet SFP module is inserted.
 *
 * This function checks the receive link loss status of the SFP module by
 * reading the GPIO pin corresponding to the receive loss of signal (Rx LOS)
 * signal. If the GPIO pin indicates that the receive status is active
 * (i.e., no loss of signal), the function returns `SFPMGR_TRUE`. If the
 * receive status is inactive (i.e., signal loss), it returns `SFPMGR_TRUE`.
 * The function interacts with SFPMgr LLAP to read the
 * GPIO pin state.
 *
 * @param[in] cage_info Pointer to the `sfp_cage_t` structure that holds the
 *                      information about the SFP module, including GPIO
 *                      pin configurations.
 *
 * @return Returns `SFPMGR_TRUE` if the receive status is active,
 *         `SFPMGR_FALSE` if the receive status is inactive.
 */
int optical_if_rx_status(sfp_cage_t* cage_info) {
    if(sfpmgr_gpio_get(cage_info->cage_id, cage_info->gpioPinRxLos) == SFP_GPIO_LOW) {
        SAH_TRACEZ_INFO(ME, "RX Status is active");
        return SFPMGR_TRUE;
    }
    SAH_TRACEZ_INFO(ME, "RX Status is inactive");
    return SFPMGR_FALSE;
}
