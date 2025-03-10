
/**
 * @file sfp_discovery.h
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

#if !defined(_SFP_DISCOVERY_H_)
#define _SFP_DISCOVERY_H_

#ifdef __cplusplus
extern "C"
{
#endif

#include "sfpmgr.h"

// module trace zone
#ifdef ME
#undef ME
#define ME "sfp-discovery"
#else
#define ME "sfp-discovery"
#endif

#define TICKS_PER_SECOND        1000
#define DISCOVERY_TIMEOUT_SEC  (5 * TICKS_PER_SECOND) /*5  seconds*/

/* Timer data */
typedef struct sfp_discovery_timer_data {
    int                 active_cage_count;
} sfp_discovery_timer_data_t;


void discover_insert_action (sfp_cage_t *cage_info, bool inserted);
void discover_rxlos_clear (sfp_cage_t *cage_info, bool cleared);
int discover_state_functions (sfp_cage_t *cage_info, int prev_state);
int discover_detect_sfp (bool *present, bool *rx_los, sfp_types_e *sfp_type, char *ifName);
int detect_sfp_rx_los (int file, bool *rx_los);
int discover_update_cage_state (sfp_cage_t *cage_info, bool sfp_present, bool sfp_rx_los);


#ifdef __cplusplus
}
#endif

#endif // _SFP_DISCOVERY_H_
