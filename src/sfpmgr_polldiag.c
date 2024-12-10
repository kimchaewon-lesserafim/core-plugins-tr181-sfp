/**
 * @file sfpmgr_polldiag.c
 *
 * @brief This file contains the main ambiorix plugin function and functions to parse and load the ODL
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

#define MAX_CAGE 1
#define SFPMGR_SFP_DIAG_POLL_TIMEOUT    2000 /*ms */

/**
 * @brief Periodically polls and updates the SFP cage and transceiver status.
 *
 * This function is called periodically to poll the status of the SFP module
 * in each cage. It checks if the SFP module is inserted and not in the
 * "removed" state, and if so, it updates the SFP cage and transceiver
 * information. The polling is done in a loop for each cage (currently
 * limited to a single cage). The function also restarts the timer for
 * periodic execution.
 *
 * @param[in] timer The timer object that is used for scheduling the next
 *                  polling event.
 * @param[in] priv  A pointer to private data, which is not used in this
 *                  function.
 */
void sfpmgr_poll_sfp (amxp_timer_t* timer, UNUSED void* priv) {
    int rv = -1;
    amxd_object_t* cage_object = NULL;
    amxd_object_t* sfp_object = NULL;

    for(int count = 1; count <= MAX_CAGE; count++) {
        cage_object = amxd_dm_findf(sfp_get_dm(), SFP_CAGE_INDEX_PATH, count);
        if(!cage_object) {
            SAH_TRACEZ_ERROR(ME, "sfpmgr_poll_sfp: cage_object is null");
        }
        when_null(cage_object, exit);

        sfp_object = amxd_dm_findf(sfp_get_dm(), SFP_CAGE_INDEX_XCVR_PATH, count);
        if(!sfp_object) {
            SAH_TRACEZ_ERROR(ME, "sfpmgr_poll_sfp: Transciever is null");
        }
        when_null(sfp_object, exit);

        sfp_cage_t* cage_info = (sfp_cage_t*) cage_object->priv;
        when_null(cage_info, exit);

        if(cage_info->state != SFP_STATE_REMOVED) {
            SAH_TRACEZ_INFO(ME, "Updating SFP Cage %d periodically", cage_info->cage_id);
            sfpmgr_object_update(cage_object, sfp_object);
        } else {
            SAH_TRACEZ_INFO(ME, "Skipping because SFP Cage %d state", cage_info->state);
        }
    }
    amxp_timer_start(timer, SFPMGR_SFP_DIAG_POLL_TIMEOUT);
exit:
    return;
}
