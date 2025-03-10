/****************************************************************************
**
** SPDX-License-Identifier: BSD-2-Clause-Patent
**
** SPDX-FileCopyrightText: Copyright (c) 2023 SoftAtHome
**
** Redistribution and use in source and binary forms, with or
** without modification, are permitted provided that the following
** Redistribution and use in source and binary forms, with or
** without modification, are permitted provided that the following
** conditions are met:
**
** 1. Redistributions of source code must retain the above copyright
** notice, this list of conditions and the following disclaimer.
**
** 2. Redistributions in binary form must reproduce the above
** copyright notice, this list of conditions and the following
** disclaimer in the documentation and/or other materials provided
** with the distribution.
**
** Subject to the terms and conditions of this license, each
** copyright holder and contributor hereby grants to those receiving
** rights under this license a perpetual, worldwide, non-exclusive,
** no-charge, royalty-free, irrevocable (except for failure to
** satisfy the conditions of this license) patent license to make,
** have made, use, offer to sell, sell, import, and otherwise
** transfer this software, where such license applies only to those
** patent claims, already acquired or hereafter acquired, licensable
** by such copyright holder or contributor that are necessarily
** infringed by:
**
** (a) their Contribution(s) (the licensed copyrights of copyright
** holders and non-copyrightable additions of contributors, in
** source or binary form) alone; or
**
** (b) combination of their Contribution(s) with the work of
** authorship to which such Contribution(s) was added by such
** copyright holder or contributor, if, at the time the Contribution
** is added, such addition causes such combination to be necessarily
** infringed. The patent license shall not apply to any other
** combinations which include the Contribution.
**
** Except as expressly stated above, no rights or licenses from any
** copyright holder or contributor is granted under this license,
** whether expressly, by implication, estoppel or otherwise.
**
** DISCLAIMER
**
** THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND
** CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES,
** INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
** MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
** DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDERS OR
** CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
** SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
** LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF
** USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED
** AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
** LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN
** ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
** POSSIBILITY OF SUCH DAMAGE.
**
****************************************************************************/

#include <stdlib.h>
#include <stdio.h>
#include <setjmp.h>
#include <stdarg.h>
#include <stddef.h>
#include <cmocka.h>
#include <string.h>

#include <signal.h>
#include <unistd.h>

#include <amxc/amxc.h>
#include <amxc/amxc_macros.h>
#include <amxm/amxm.h>

#include <amxp/amxp.h>
#include <amxd/amxd_dm.h>
#include <amxd/amxd_object.h>
#include <amxd/amxd_object_event.h>
#include <amxd/amxd_transaction.h>
#include <amxd/amxd_action.h>
#include <amxc/amxc_macros.h>

#include "sfpmgr.h"
#include "optical_if.h"
#include "test_tr181_sfp.h"
#include "../test_utils/test_utils.h"
#define MOD_DM_MNGR "dm-mngr"

void sigalrm_handler(UNUSED int signum);

void sigalrm_handler(UNUSED int signum) {
    printf("SIGALRM received\n");
}

FILE* __wrap_retrieve_sfp_data(char *command);

FILE* __wrap_retrieve_sfp_data(char *command) {
    printf("LakshmiDbg: %s:%d command:%s\n", __func__, __LINE__, command);
    return(fopen("ethtool_output.txt", "r"));
}

void test_tr181_sfp(UNUSED void** state) {
     signal(SIGALRM, sigalrm_handler);
    amxc_var_t* ret = NULL;
    amxc_var_new(&ret);
    // FILE *fp = fopen("ethtool_output.txt", "r");
    // Stubbed return value for get_hw_info()
    will_return(__wrap_retrieve_sfp_data, "ethtool_output.txt");
    //retrieve_sfp_data("ethtool_output.txt");
    amxc_var_t* data = read_json_from_file("test_data/test_mode.json");
    assert_int_equal(amxm_execute_function("self", MOD_DM_MNGR, "cage-info-update", data, ret), 0);
//    assert_int_equal(amxm_execute_function("self", MOD_DM_MNGR, "sfp-info" ,data, ret), 0);
    assert_int_equal(amxm_execute_function("self", MOD_DM_MNGR, "sfp-inserted", data, ret), 0);
    assert_int_equal(amxm_execute_function("self", MOD_DM_MNGR, "sfp-removed", data, ret), 0);
    assert_int_equal(amxm_execute_function("self", MOD_DM_MNGR, "sfp-rx-los", data, ret), 0);
    assert_int_equal(amxm_execute_function("self", MOD_DM_MNGR, "sfp-rx-los-cleared", data, ret), 0);
    amxc_var_delete(&data);
    amxc_var_delete(&ret);
}

void test_tr181_sfp_intf_enable(UNUSED void** state) {
     amxd_object_t* tr181_sfp = amxd_dm_findf(test_get_dm(), "Optical.Interface.1.");
     amxd_trans_t transaction;

     signal(SIGALRM, sigalrm_handler);

     assert_non_null(tr181_sfp);

     bool enable = amxd_object_get_value(bool, tr181_sfp, "Enable", NULL);
     assert_non_null(enable);
     assert_true(enable);

     amxd_trans_init(&transaction);
     amxd_trans_select_object(&transaction, tr181_sfp);
     amxd_trans_set_value(bool, &transaction, "Enable", false);
     amxd_trans_apply(&transaction, test_get_dm());

     test_handle_events();

     enable = amxd_object_get_value(bool, tr181_sfp, "Enable", NULL);
     assert_false(enable);

     amxd_trans_clean(&transaction);
 }

