/**
 *
 * @file sfpmgr_main.h
 *
 * @brief This file contains definitinos, data structures and function
 *
 * @copyright Copyright 2024 AT&T Intellectual Property. All rights reserved.
 *      AT&T and Globe logo are registered trademarks and service marks of
 *      AT&T Intellectual Property and/or AT&T affiliated companies.
 *      All other marks are the property of their respective owners.
 *
 *      Proprietary (Internal Use Only). Not for use or disclosure outside
 *      the AT&T companies except under written agreement.
 */

#ifndef _SFPMGR_MAIN_H_
#define _SFPMGR_MAIN_H_

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <unistd.h>
#include <err.h>
#include <errno.h>
#include <amxc/amxc.h>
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

#define ME "sfpmgr"
#define MAX_COMMAND_LENGTH 1024
#define ETHTOOL_COMMAND    50
#define TRANSCEIVER_INDEX  7

#define PATH_MAX             256
#define GPIO_FILE_MAX_LENGTH 64
#define STATE_MAX_LENGTH     16

#define DEFAULT_ODL_PATH     "/data/system/prpl/config/amx/tr181-sfpmgr/odl/"

typedef struct _sfp_app {
    amxb_bus_ctx_t* bus_ctx;
    amxd_dm_t* dm;
    amxo_parser_t* parser;
} sfp_app_t;

amxd_dm_t* sfp_get_dm(void);
amxo_parser_t* sfp_get_parser(void);
amxb_bus_ctx_t* sfp_get_bus_ctx(void);
#endif //_SFPMGR_MAIN_H_
