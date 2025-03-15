/*
 * @file sfpmgr_method.h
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

#ifndef __SFPMGR_METHOD_H__
#define __SFPMGR_METHOD_H__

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


amxd_status_t _Transceiver_sfpmgr_set_tx_enable(amxc_var_t* args);

amxd_status_t _Transceiver_sfpmgr_get_ifname(amxd_object_t* device,
                                             amxd_function_t* func,
                                             amxc_var_t* args,
                                             amxc_var_t* ret);

amxd_status_t _Transceiver_sfpmgr_get_tx_status(amxc_var_t* ret);

amxd_status_t _Transceiver_sfpmgr_get_rxlos_status(amxc_var_t* ret);
#endif // __SFPMGR_METHOD_H__
