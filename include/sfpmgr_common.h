/*
 * @file sfpmgr_common.h
 *
 * @brief This file contains macro definitions, data structures and function declarations.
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

#ifndef __SFPMGR_COMMON_H__
#define __SFPMGR_COMMON_H__

#define MAX_IFNAME_LEN  32

/* Return type for sfpmgr */
#define SFPMGR_TRUE   true
#define SFPMGR_FALSE  false

typedef enum sfp_type_t {
    SFP_UNKNOWN,
    SFP_COPPER,
    SFP_GPON,
    SFP_XGSPON,
    SFP_AE
} sfp_types_e;

enum sfp_error_codes {
    SFPMGR_INVALID = -1,
    SFPMGR_SUCCESS = 0
};

/*
 * State of the SFP in the cage
 */
typedef enum sfp_discovery_state_t {
    SFP_STATE_REMOVED = 0,
    SFP_STATE_RX_LOS,
    SFP_STATE_RX_LOS_CLEARED,
} sfp_discovery_state_e;

/*
 * Cage attachment type
 */
typedef enum sfp_attach_type_t {
    SFP_ATTACH_TYPE_SFP = 0,
    SFP_ATTACH_TYPE_SFF
} sfp_attach_type_e;

/* SFP Cage information */
typedef struct sfp_cage_s {
    char ifName[MAX_IFNAME_LEN];                        /* ifname mapping to cage */
    int cage_id;                                        /* number of the cage */
    int i2cChipAddress_a0;                              /* typically 0x50 */
    int i2cChipAddress_a2;                              /* typically 0x51 */
    int i2cBus;                                         /* Bus address */
    int gpioChipAddress;                                /* GPIO chip address place holder */
    int gpioPinTxEn;                                    /* Pin for Tx Enable */
    int gpioPinRxLos;                                   /* Pin for Rx Los */
    int gpioPinPowerEnable;                             /* Pin for Power Enable */
    sfp_attach_type_e attachType;                       /* SFP or SFF */
    sfp_discovery_state_e state;                        /* Remove, Insert, Rx Los */
    sfp_types_e sfp_type;                               /* Eth,gpon,xgspon,AE */
    amxc_llist_it_t it;
} sfp_cage_t;

#endif // __SFPMGR_COMMON_H__
