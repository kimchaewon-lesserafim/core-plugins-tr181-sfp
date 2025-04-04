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
#if !defined(__OPTICAL_IF_H__)
#define __OPTICAL_IF_H__

#ifdef __cplusplus
extern "C"
{
#endif

#define OPTICAL_IF_LOWER_LAYER         ""
#define OPTICAL_IF_DEFAULT_UPSTREAM     true

/* private object holding information of index, last change for optical interfaces */
typedef struct _optical_if_info {
    amxd_object_t* object;     /* pointer to object this structure belongs to */
    uint32_t sfp_index;        /* SFP index number */
    uint32_t last_change;      /* time definition for time of last status change */
    uint32_t optical_if_index; /* Optical interface index number, used to uniquely identify the interface */
    bool tx_enabled;           /* Flag indicating whether the transmitter (TX) is enabled (true if enabled, false otherwise) */
    sfp_cage_t* cage_info;     /* Pointer to a structure containing information about the SFP cage (hardware component housing the SFP) */
} optical_info_t;

int optical_if_update_interface_instance (sfp_cage_t* cage_info, int index);
int optical_if_clear_interface_instance (int index);
int optical_interface_link_status (sfp_cage_t* cage_info);
int optical_interface_dm_init (sfp_cage_t* cage_info);
int optical_interface_dm_set_status (sfp_cage_t* cage_info, const char* status);
int optical_interface_update_signal_level_params(sfp_ethtool_t* sfp_ethtool);
amxd_status_t _lastchange_on_read(amxd_object_t* const object,
                                  amxd_param_t* const param,
                                  amxd_action_t reason,
                                  const amxc_var_t* const args,
                                  amxc_var_t* const retval,
                                  void* priv);
void _optical_interface_enable_changed(const char* const sig_name,
                                       const amxc_var_t* const data,
                                       void* const priv);
int set_if_state(const char* if_name, int state);
#ifdef __cplusplus
}
#endif

#endif // __OPTICAL_IF_H__
