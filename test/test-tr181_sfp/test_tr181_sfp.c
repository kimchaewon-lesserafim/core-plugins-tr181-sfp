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

#include <assert.h>
#include "sfpmgr.h"
#include "optical_if.h"
#include "test_tr181_sfp.h"
#include <cmocka.h>

void sigalrm_handler(UNUSED int signum);

void sigalrm_handler(UNUSED int signum) {
    printf("SIGALRM received\n");
}

void test_sfpmgr_sfp_cage_info_update(UNUSED void** state) {
    signal(SIGALRM, sigalrm_handler);
    amxc_var_t args;
    amxc_var_init(&args);
    amxc_var_set_type(&args, AMXC_VAR_ID_HTABLE);
    amxc_var_add_key(int32_t, &args, "Cage_Index", 1);
    amxc_var_add_key(int32_t, &args, "attachType", 1);
    amxc_var_add_key(cstring_t,&args, "ifName", "eth5");
    sfpmgr_cage_info_update(&args);
}

void test_verify_gpon(UNUSED void** state){

    test_sfp_insert();
    validate_gpon_sfp_info();
    test_sfp_rxlos();
    test_sfp_rxlos_clear();
    test_sfp_remove();
    validate_gpon_sfp_removal();
}

void test_sfp_insert() {
    signal(SIGALRM, sigalrm_handler);
    amxc_var_t args;
    amxc_var_init(&args);
    amxc_var_set_type(&args, AMXC_VAR_ID_HTABLE);
    amxc_var_add_key(int32_t, &args, "Cage_Index", 1);
    amxc_var_add_key(cstring_t,&args, "ifName", "eth5");
    amxc_var_add_key(int32_t, &args, "sfpType",2);
    assert_int_equal(sfpmgr_sfp_inserted(&args), amxd_status_ok);

    amxd_object_t* sfp_cage_object = amxd_dm_findf(sfp_get_dm(), SFP_CAGE_INDEX_PATH, 1);
    assert_non_null(sfp_cage_object);

    sfp_cage_t *sfp_cage_info = (sfp_cage_t *)sfp_cage_object->priv;
    assert_non_null(sfp_cage_info);

    amxd_object_t* sfp_object = amxd_dm_findf(sfp_get_dm(), SFP_CAGE_INDEX_XCVR_PATH, 1);
    assert_non_null(sfp_object);

    sfp_info_t *sfp_info  = (sfp_info_t*) sfp_object->priv;
    assert_non_null(sfp_info);

    bool rxLosStatus;
    int cageState;
    rxLosStatus = sfp_info->rx_los;
    cageState  = sfp_cage_info->state;
    assert(rxLosStatus == true);
    assert(cageState == 1);

}

void validate_gpon_sfp_info() {

    amxd_object_t* sfp_cage_object = amxd_dm_findf(sfp_get_dm(), SFP_CAGE_INDEX_PATH, 1);
    assert_non_null(sfp_cage_object);

    sfp_cage_t *sfp_cage_info = (sfp_cage_t *)sfp_cage_object->priv;
    assert_non_null(sfp_cage_info);

    amxd_object_t* sfp_object = amxd_dm_findf(sfp_get_dm(), SFP_CAGE_INDEX_XCVR_PATH, 1);
    assert_non_null(sfp_object);

    sfp_info_t* sfp_info = (sfp_info_t*) sfp_object->priv;
    assert_non_null(sfp_info);

    amxc_var_init(&sfp_info->key_value_pair);
    amxc_var_set_type(&sfp_info->key_value_pair, AMXC_VAR_ID_HTABLE);

    sfp_ethtool_t   *sfp_param = calloc(1, sizeof(sfp_ethtool_t));
    char ethtool_output[1024] = {0};
    FILE *fp;

    fp = fopen("../test-tr181_sfp/test_data/gpon_sfp_test_data/gpon_ethtool_data.txt", "r");

    if (fp == NULL) {
        return;
    }
    /* update info */
    while (fgets(ethtool_output, sizeof(ethtool_output), fp) != NULL) {
        char *key, *value;
        key = strtok(ethtool_output, ":");
        value = strtok(NULL, "");
        if (key != NULL && value != NULL) {
            amxc_var_add_key(cstring_t, &sfp_info->key_value_pair, key, value);
        }
    }
    fclose(fp);

    assert_int_equal(sfpmgr_update_base_ext_structure (sfp_object, sfp_param),1);

    update_dmc_sff8472_params(sfp_param);
    assert_int_equal(sfpmgr_update_threshold_structure(sfp_object, sfp_param),0);
    assert_int_equal(sfpmgr_update_alarm_structure(sfp_object, sfp_param),0);
    assert_int_equal(sfpmgr_update_warning_structure(sfp_object, sfp_param),0);
    assert_int_equal(sfpmgr_update_status_structure(sfp_object, sfp_param),0);
    assert_int_equal(sfpmgr_update_static_params (sfp_object, sfp_param),0);
    assert_int_equal(sfpmgr_update_dynamic_params(sfp_object,sfp_param),0);


    validate_sfp_gpon();

    optical_interface_update_signal_level_params(sfp_param);
    optical_if_update_interface_instance(sfp_cage_info, sfp_cage_info->cage_id);
    optical_if_clear_interface_instance(sfp_cage_info->cage_id);
}

void test_sfp_rxlos(UNUSED void** state) {
    signal(SIGALRM, sigalrm_handler);
    amxc_var_t args;
    amxc_var_init(&args);
    amxc_var_set_type(&args, AMXC_VAR_ID_HTABLE);
    amxc_var_add_key(int32_t, &args, "Cage_Index", 1);
    assert_int_equal(sfpmgr_sfp_rxlos(&args),0);

    amxd_object_t* sfp_cage_object = amxd_dm_findf(sfp_get_dm(), SFP_CAGE_INDEX_PATH, 1);
    assert_non_null(sfp_cage_object);

    sfp_cage_t *sfp_cage_info = (sfp_cage_t *)sfp_cage_object->priv;
    assert_non_null(sfp_cage_info);

    amxd_object_t* sfp_object = amxd_dm_findf(sfp_get_dm(), SFP_CAGE_INDEX_XCVR_PATH, 1);
    assert_non_null(sfp_object);

    sfp_info_t *sfp_info  = (sfp_info_t*) sfp_object->priv;
    assert_non_null(sfp_info);

    bool rxLosStatus;
    int cageState;
    rxLosStatus = sfp_info->rx_los;
    cageState  = sfp_cage_info->state;
    printf("rxLosStatus is %d ",rxLosStatus);
    printf("cageState is %d",cageState);
    assert(rxLosStatus == true);
    assert(cageState == 1);
}

void test_sfp_rxlos_clear(UNUSED void** state) {
    signal(SIGALRM, sigalrm_handler);
    amxc_var_t args;
    amxc_var_init(&args);
    amxc_var_set_type(&args, AMXC_VAR_ID_HTABLE);
    amxc_var_add_key(int32_t, &args, "Cage_Index", 1);
    assert_int_equal(sfpmgr_sfp_rxlos_cleared(&args),0);

    amxd_object_t* sfp_cage_object = amxd_dm_findf(sfp_get_dm(), SFP_CAGE_INDEX_PATH, 1);
    assert_non_null(sfp_cage_object);

    sfp_cage_t *sfp_cage_info = (sfp_cage_t *)sfp_cage_object->priv;
    assert_non_null(sfp_cage_info);

    amxd_object_t* sfp_object = amxd_dm_findf(sfp_get_dm(), SFP_CAGE_INDEX_XCVR_PATH, 1);
    assert_non_null(sfp_object);

    sfp_info_t *sfp_info  = (sfp_info_t*) sfp_object->priv;
    assert_non_null(sfp_info);

    bool rxLosStatus;
    int cageState;
    rxLosStatus = sfp_info->rx_los;
    cageState  = sfp_cage_info->state;
    assert(rxLosStatus == false);
    assert(cageState == 2);

}

void test_sfp_remove(UNUSED void** state) {
    signal(SIGALRM, sigalrm_handler);
    amxc_var_t args;
    amxc_var_init(&args);
    amxc_var_set_type(&args, AMXC_VAR_ID_HTABLE);
    amxc_var_add_key(int32_t, &args, "Cage_Index", 1);
    assert_int_equal(sfpmgr_sfp_removed(&args),0);

    amxd_object_t* sfp_cage_object = amxd_dm_findf(sfp_get_dm(), SFP_CAGE_INDEX_PATH, 1);
    assert_non_null(sfp_cage_object);

    sfp_cage_t *sfp_cage_info = (sfp_cage_t *)sfp_cage_object->priv;
    assert_non_null(sfp_cage_info);

    amxd_object_t* sfp_object = amxd_dm_findf(sfp_get_dm(), SFP_CAGE_INDEX_XCVR_PATH, 1);
    assert_non_null(sfp_object);

    sfp_info_t *sfp_info  = (sfp_info_t*) sfp_object->priv;
    assert_non_null(sfp_info);

    bool rxLosStatus;
    int cageState;
    rxLosStatus = sfp_info->rx_los;
    cageState  = sfp_cage_info->state;
    printf("rxLosStatus is %d",rxLosStatus);
    printf("cageState is %d",cageState);
    assert(rxLosStatus == true);
    assert(cageState == 0);
}

void validate_sfp_gpon(){

    amxc_var_t dm_trans_params;
    amxc_var_init(&dm_trans_params);
    amxc_var_t* expected_trans_data = NULL;
    int rv = 0;
    int result = 0;

    amxd_object_t* sfp_trans_object = amxd_dm_findf(sfp_get_dm(),
            SFP_CAGE_INDEX_TRANSCEIVER_PATH, 1);

    assert_non_null(sfp_trans_object);
    amxd_object_get_params(sfp_trans_object, &dm_trans_params, amxd_dm_access_public);
    amxc_var_dump(&dm_trans_params, STDOUT_FILENO);
    expected_trans_data = read_json_from_file("test_data/gpon_sfp_test_data/gpon_dm_transceiver.json");
    amxc_var_compare(&dm_trans_params, expected_trans_data, &result);
    assert_int_equal(rv, 0);
    assert_int_equal(result, 0);

    amxc_var_t dm_threshold_params;
    amxc_var_t* expected_threshold_data = NULL;
    amxc_var_init(&dm_threshold_params);

    amxd_object_t* sfp_threshold_object = amxd_dm_findf(sfp_get_dm(),
            SFP_CAGE_INDEX_THRESHOLD_PATH, 1);

    assert_non_null(sfp_threshold_object);
    amxd_object_get_params(sfp_threshold_object, &dm_threshold_params, amxd_dm_access_public);
    amxc_var_dump(&dm_threshold_params, STDOUT_FILENO);
    expected_threshold_data = read_json_from_file("test_data/gpon_sfp_test_data/gpon_dm_threshold.json");

    rv = amxc_var_compare(&dm_threshold_params, expected_threshold_data, &result);
    assert_int_equal(rv, 0);
    assert_int_equal(result, 0);

    amxc_var_t dm_warn_params;
    amxc_var_init(&dm_warn_params);
    amxc_var_t* expected_warn_data = NULL;

    amxd_object_t* sfp_warn_object = amxd_dm_findf(sfp_get_dm(),
            SFP_CAGE_INDEX_WARNING_PATH, 1);

    assert_non_null(sfp_warn_object);
    amxd_object_get_params(sfp_warn_object, &dm_warn_params, amxd_dm_access_public);
    amxc_var_dump(&dm_warn_params, STDOUT_FILENO);
    expected_warn_data = read_json_from_file("test_data/gpon_sfp_test_data/gpon_dm_warning.json");
    amxc_var_compare(&dm_warn_params, expected_warn_data, &result);
    assert_int_equal(rv, 0);
    assert_int_equal(result, 0);

    amxc_var_t dm_alarm_params;
    amxc_var_init(&dm_alarm_params);
    amxc_var_t* expected_alarm_data = NULL;

    amxd_object_t* sfp_alarm_object = amxd_dm_findf(sfp_get_dm(),
            SFP_CAGE_INDEX_ALARM_PATH, 1);

    assert_non_null(sfp_alarm_object);
    amxd_object_get_params(sfp_alarm_object, &dm_alarm_params, amxd_dm_access_public);
    amxc_var_dump(&dm_alarm_params, STDOUT_FILENO);
    expected_alarm_data = read_json_from_file("test_data/gpon_sfp_test_data/gpon_dm_alarm.json");
    rv = amxc_var_compare(&dm_alarm_params, expected_alarm_data, &result);
    assert_int_equal(rv, 0);
    assert_int_equal(result, 0);

    amxc_var_t dm_status_params;
    amxc_var_init(&dm_status_params);
    amxc_var_t* expected_status_data = NULL;

    amxd_object_t* cage_status_object = amxd_dm_findf(sfp_get_dm(),
            SFP_CAGE_INDEX_STATUS_PATH, 1);

    assert_non_null(cage_status_object);
    amxd_object_get_params(cage_status_object, &dm_status_params, amxd_dm_access_public);
    amxc_var_dump(&dm_status_params, STDOUT_FILENO);
    expected_status_data = read_json_from_file("test_data/gpon_sfp_test_data/gpon_dm_status.json");
    rv = amxc_var_compare(&dm_status_params, expected_status_data, &result);
    assert_int_equal(rv, 0);
    assert_int_equal(result, 0);

    amxc_var_clean(&dm_trans_params);
    amxc_var_clean(expected_trans_data);
    amxc_var_clean(&dm_threshold_params);
    amxc_var_clean(expected_threshold_data);
    amxc_var_clean(&dm_warn_params);
    amxc_var_clean(expected_warn_data);
    amxc_var_clean(&dm_alarm_params);
    amxc_var_clean(expected_alarm_data);
    amxc_var_clean(&dm_status_params);
    amxc_var_clean(expected_status_data);

}

void validate_gpon_sfp_removal(){

    amxc_var_t dm_trans_params;
    amxc_var_init(&dm_trans_params);
    amxc_var_t* expected_trans_data = NULL;
    int rv = 0;
    int result = 0;

    amxd_object_t* sfp_trans_object = amxd_dm_findf(sfp_get_dm(),
            SFP_CAGE_INDEX_TRANSCEIVER_PATH, 1);

    assert_non_null(sfp_trans_object);
    amxd_object_get_params(sfp_trans_object, &dm_trans_params, amxd_dm_access_public);
    amxc_var_dump(&dm_trans_params, STDOUT_FILENO);
    expected_trans_data = read_json_from_file("test_data/gpon_sfp_test_data/gpon_dm_sfp_removal_transceiver.json");
    amxc_var_compare(&dm_trans_params, expected_trans_data, &result);
    assert_int_equal(rv, 0);
    assert_int_equal(result, 0);

    amxc_var_t dm_threshold_params;
    amxc_var_t* expected_threshold_data = NULL;
    amxc_var_init(&dm_threshold_params);

    amxd_object_t* sfp_threshold_object = amxd_dm_findf(sfp_get_dm(),
            SFP_CAGE_INDEX_THRESHOLD_PATH, 1);

    assert_non_null(sfp_threshold_object);
    amxd_object_get_params(sfp_threshold_object, &dm_threshold_params, amxd_dm_access_public);
    amxc_var_dump(&dm_threshold_params, STDOUT_FILENO);
    expected_threshold_data = read_json_from_file("test_data/gpon_sfp_test_data/gpon_dm_sfp_removal_threshold.json");

    rv = amxc_var_compare(&dm_threshold_params, expected_threshold_data, &result);
    assert_int_equal(rv, 0);
    assert_int_equal(result, 0);

    amxc_var_t dm_warn_params;
    amxc_var_init(&dm_warn_params);
    amxc_var_t* expected_warn_data = NULL;

    amxd_object_t* sfp_warn_object = amxd_dm_findf(sfp_get_dm(),
            SFP_CAGE_INDEX_WARNING_PATH, 1);

    assert_non_null(sfp_warn_object);
    amxd_object_get_params(sfp_warn_object, &dm_warn_params, amxd_dm_access_public);
    amxc_var_dump(&dm_warn_params, STDOUT_FILENO);
    expected_warn_data = read_json_from_file("test_data/gpon_sfp_test_data/gpon_dm_sfp_removal_warning.json");
    amxc_var_compare(&dm_warn_params, expected_warn_data, &result);
    assert_int_equal(rv, 0);
    assert_int_equal(result, 0);

    amxc_var_t dm_alarm_params;
    amxc_var_init(&dm_alarm_params);
    amxc_var_t* expected_alarm_data = NULL;

    amxd_object_t* sfp_alarm_object = amxd_dm_findf(sfp_get_dm(),
            SFP_CAGE_INDEX_ALARM_PATH, 1);

    assert_non_null(sfp_alarm_object);
    amxd_object_get_params(sfp_alarm_object, &dm_alarm_params, amxd_dm_access_public);
    amxc_var_dump(&dm_alarm_params, STDOUT_FILENO);
    expected_alarm_data = read_json_from_file("test_data/gpon_sfp_test_data/gpon_dm_sfp_removal_alarm.json");
    rv = amxc_var_compare(&dm_alarm_params, expected_alarm_data, &result);
    assert_int_equal(rv, 0);
    assert_int_equal(result, 0);

    amxc_var_t dm_status_params;
    amxc_var_init(&dm_status_params);
    amxc_var_t* expected_status_data = NULL;

    amxd_object_t* cage_status_object = amxd_dm_findf(sfp_get_dm(),
            SFP_CAGE_INDEX_STATUS_PATH, 1);

    assert_non_null(cage_status_object);
    amxd_object_get_params(cage_status_object, &dm_status_params, amxd_dm_access_public);
    amxc_var_dump(&dm_status_params, STDOUT_FILENO);
    expected_status_data = read_json_from_file("test_data/gpon_sfp_test_data/gpon_dm_sfp_removal_status.json");
    rv = amxc_var_compare(&dm_status_params, expected_status_data, &result);
    assert_int_equal(rv, 0);
    assert_int_equal(result, 0);

    amxc_var_clean(&dm_trans_params);
    amxc_var_clean(expected_trans_data);
    amxc_var_clean(&dm_threshold_params);
    amxc_var_clean(expected_threshold_data);
    amxc_var_clean(&dm_warn_params);
    amxc_var_clean(expected_warn_data);
    amxc_var_clean(&dm_alarm_params);
    amxc_var_clean(expected_alarm_data);
    amxc_var_clean(&dm_status_params);
    amxc_var_clean(expected_status_data);

}
