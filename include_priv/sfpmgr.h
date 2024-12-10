/*
 * @file sfpmgr.h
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

#ifndef __SFPMGR_H__
#define __SFPMGR_H__

#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>
#include <stdarg.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <err.h>
#include <errno.h>
#include <fcntl.h>
#include <syslog.h>
#include <amxc/amxc.h>
#include <amxc/amxc_common.h>
#include <amxc/amxc_macros.h>
#include <amxm/amxm.h>
#include <amxp/amxp.h>
#include <amxd/amxd_dm.h>
#include <amxd/amxd_object.h>
#include <amxd/amxd_object_event.h>
#include <amxd/amxd_transaction.h>
#include <amxd/amxd_action.h>
#include <amxb/amxb_types.h>
#include <amxo/amxo.h>
#include <amxo/amxo_save.h>
#include <amxb/amxb_be_intf.h>
#include <amxb/amxb.h>
#include <amxm/amxm.h>
#include <amxb/amxb_register.h>
#include <debug/sahtrace.h>
#include <debug/sahtrace_macros.h>

#include "sfpmgr_main.h"
#include "sfpmgr_common.h"
#include "sfpmgr_ethtoolif.h"

/* Name of Control Parameter in the datamodel */
#define DISCOVERY_CTRL "DefaultDiscoveryController"
#define LLAPI_CTRL "DefaultLLAPIController"

/* Name of the modules loaded */
#define MOD_DISCOVERY_CTRL "sfp-discovery"
#define MOD_LLAPI_CTRL "sfp-llapi"
/* namespaces */
#define DISCOVERY_NS  "sfp-discovery"
#define LLAPI_NS      "sfp-llapi"

/* Object paths in data model */
#define SFP_CAGE_PATH                           "X_PRPL-COM_SFPs."
#define SFP_CAGE_INDEX_PATH                     "X_PRPL-COM_SFPs.Cage.%d."
#define SFP_CAGE_INDEX_XCVR_PATH                "X_PRPL-COM_SFPs.Cage.%d.SFP.Transceiver."
#define SFP_CAGE_INDEX_XCVR_THRESHOLDS_PATH     "X_PRPL-COM_SFPs.Cage.%d.SFP.Transceiver.Thresholds."
#define SFP_CAGE_INDEX_XCVR_WARNINGS_PATH       "X_PRPL-COM_SFPs.Cage.%d.SFP.Transceiver.Warnings."
#define SFP_CAGE_INDEX_XCVR_ALARMS_PATH         "X_PRPL-COM_SFPs.Cage.%d.SFP.Transceiver.Alarms."
#define SFP_CAGE_INDEX_XCVR_STATUS_PATH         "X_PRPL-COM_SFPs.Cage.%d.SFP.Transceiver.Status."

#define MAX_IFNAME_LEN  32

#define CONVERT_TOUPPER(dest, src, dest_size) { \
        int j = 0; \
        for(int i = 0; src[i] != '\0' && j < (dest_size - 1); i++) { \
            if(isalpha((unsigned char) src[i]) || isdigit((unsigned char) src[i])) \
            dest[j++] = toupper((unsigned char) src[i]); \
        } \
        dest[j] = '\0'; \
}

/*
 * Details on the SFP inserted in the cage
 */
typedef struct {
    int sfp_cage_id;                                    /* number of the cage inserted */
    bool rx_los;                                        /* rs los condition */
    bool sfp_tx_en;                                     /* is Tx Enabled by provisioning? */
    sfp_types_e sfp_type;                               /*  Eth, gpon, xgpon, AE */
    amxc_var_t key_value_pair;                          /* hash value of SFP MSA info */
} sfp_info_t;

/* init and periodic updates */
int sfpmgr_object_init (amxd_object_t* cage_object, amxd_object_t* sfp_object);
int sfpmgr_object_update (amxd_object_t* cage_object, amxd_object_t* sfp_object);

/* transfer of info from hash to ethtool structure */
int sfpmgr_update_warning_structure(amxd_object_t* sfp_object, sfp_ethtool_t* sfp_ethtool_param);
int sfpmgr_update_alarm_structure(amxd_object_t* sfp_object, sfp_ethtool_t* sfp_ethtool_param);
int sfpmgr_update_status_structure(amxd_object_t* sfp_object, sfp_ethtool_t* sfp_ethtool_param);
int sfpmgr_update_threshold_structure(amxd_object_t* sfp_object, sfp_ethtool_t* sfp_ethtool_param);
void update_dmc_sff8472_params (sfp_ethtool_t* sfp_ethtool_param);
int sfpmgr_update_base_ext_structure (amxd_object_t* sfp_object, sfp_ethtool_t* sfp_ethtool_param);
int sfpmgr_update_dynamic_params(amxd_object_t* sfp_object, sfp_ethtool_t* sfp_param);
int sfpmgr_update_static_params(amxd_object_t* sfp_object, sfp_ethtool_t* sfp_param);
int sfpmgr_get_category (sfp_types_e sfp_type, char* sfp_category);

/* helper routines */
int ethtool_trimWhitespaceAndBrackets(char* str);
int sfpmgr_dev_present(void);

/* module management routines */
int sfpmgr_register_core_functions(void);
const char* mod_ctrl_get(amxd_object_t* obj, const char* ctrl_param);

/* optical if routines */
int optical_if_update_interface_instance (sfp_cage_t* cage_info, int index);
int optical_if_clear_interface_instance (sfp_cage_t* cage_info, int index);
int optical_interface_link_status (sfp_cage_t* cage_info);

/* parameter update utility routines */
int setint32Param(amxd_trans_t* transaction, const char* paramName, int32_t paramValue);
int setUint32Param(amxd_trans_t* transaction, const char* paramName, uint32_t paramValue);
int setStringParam(amxd_trans_t* transaction, const char* paramName, const char* paramValue);
int setUint16Param(amxd_trans_t* transaction, const char* paramName, uint16_t paramValue);
int setBoolParam(amxd_trans_t* transaction, const char* paramName, bool paramValue);

/* diag routines */
void sfpmgr_poll_sfp (amxp_timer_t* timer, UNUSED void* priv);

#endif // __SFPMGR_H__
