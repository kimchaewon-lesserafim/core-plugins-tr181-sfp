/*
 * @file optical_if.h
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
#if !defined(__OPTICAL_IF_H__)
#define __OPTICAL_IF_H__

#ifdef __cplusplus
extern "C"
{
#endif

#define OPTICAL_DEVICE_INSERTED 1
#define OPTICAL_IF_LOWER_LAYER         ""
#define OPTICAL_IF_DEFAULT_UPSTREAM     true
#define OPTICAL_IF_ALIAS_PREFIX         "cpe-optical-if-"

/* private object holding information of index, last change for optical interfaces */
typedef struct _optical_if_info {
    amxd_object_t* object;     /* pointer to object this structure belongs to */
    uint32_t sfp_index;        /* SFP index number */
    uint32_t last_change;      /* time definition for time of last status change */
    uint32_t optical_if_index; /* Optical interface index number, used to uniquely identify the interface */
    bool tx_enabled;           /* Flag indicating whether the transmitter (TX) is enabled (true if enabled, false otherwise) */
    sfp_cage_t* cage_info;     /* Pointer to a structure containing information about the SFP cage (hardware component housing the SFP) */
} optical_info_t;

int optical_is_sfp_inserted (sfp_cage_t* cage_info);
int optical_if_populate_data (sfp_cage_t* cage_info);
int optical_if_tx_enable(sfp_cage_t* cage_info, bool enable);
int optical_if_rx_status(sfp_cage_t* cage_info);
int optical_if_update_interface_instance (sfp_cage_t* cage_info, int index);
int optical_interface_link_status (sfp_cage_t* cage_info);
int optical_interface_update_txen (sfp_cage_t* cage_info,
                                   optical_info_t* optical_info, bool enable);
int optical_interface_dm_init (sfp_cage_t* cage_info);
int optical_interface_dm_set_status (sfp_cage_t* cage_info, const char* status);
int optical_interface_update_signal_level_params(sfp_ethtool_t* sfp_ethtool);
amxd_status_t _lastchange_on_read(amxd_object_t* const object,
                                  UNUSED amxd_param_t* const param,
                                  amxd_action_t reason,
                                  UNUSED const amxc_var_t* const args,
                                  amxc_var_t* const retval,
                                  UNUSED void* priv);
#ifdef __cplusplus
}
#endif

#endif // __OPTICAL_IF_H__
