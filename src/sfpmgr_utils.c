/**
 * @file sfpmgr_utils.c
 *
 * @brief This file contains the functions to handle sfp object parameters.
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

#include "sfpmgr_main.h"
#include "sfpmgr_common.h"
#include "sfpmgr.h"

/**
 * @brief Retrieves the category name for a given SFP type.
 *
 * This function maps an SFP type to its corresponding category name. It supports
 * various SFP types such as copper, GPON, XGSPON, and AE. If an unknown type
 * is provided, it returns the category "UNKNOWN".
 *
 * @param[in] sfp_type The SFP type for which the category is requested.
 * @param[out] sfp_category A string buffer to hold the category name.
 *
 * @return Returns 0 (SFPMGR_SUCCESS) to indicate successful execution.
 */
int sfpmgr_get_category (sfp_types_e sfp_type, char* sfp_category) {
    switch(sfp_type) {
    case SFP_COPPER:
        strcpy(sfp_category, "SFP_COPPER");
        break;
    case SFP_GPON:
        strcpy(sfp_category, "SFP_GPON");
        break;
    case SFP_XGSPON:
        strcpy(sfp_category, "SFP_XGSPON");
        break;
    case SFP_AE:
        strcpy(sfp_category, "SFP_AE");
        break;
    case SFP_UNKNOWN:
    default:
        strcpy(sfp_category, "UNKNOWN");
        break;
    }
    return SFPMGR_SUCCESS;
}

/**
 * @brief Sets a string parameter in the provided transaction.
 *
 * This function sets a string parameter with the specified name and value in
 * the given transaction object. It initializes the string parameter and
 * checks for any NULL inputs before attempting to set the parameter.
 *
 * @param[in] transaction Pointer to the transaction object where the parameter
 *                       will be set.
 * @param[in] paramName Name of the parameter to set.
 * @param[in] paramValue Value of the parameter to set.
 *
 * @return Returns `amxd_status_ok` on success, or an error code on failure.
 *         If any input is NULL, `amxd_status_unknown_error` is returned.
 */
int setStringParam(amxd_trans_t* transaction, const char* paramName, const char* paramValue) {
    int retval = amxd_status_ok;
    amxc_var_t str_val;
    amxc_var_init(&str_val);
    amxc_var_set_type(&str_val, AMXC_VAR_ID_CSTRING);

    if((transaction == NULL) || (paramName == NULL) || (paramValue == NULL)) {
        SAH_TRACEZ_ERROR(ME, "Transaction , paramName or paramValue is NULL\n");
        retval = amxd_status_unknown_error;
        goto exit;
    }

    amxc_var_set_cstring_t(&str_val, paramValue);
    amxd_trans_set_param(transaction, paramName, &str_val);
    SAH_TRACEZ_INFO(ME, "Successfully set parameter: %s\n", paramName);

exit:
    amxc_var_clean(&str_val);
    return retval;
}

/**
 * @brief Sets a 32-bit unsigned integer parameter in the provided transaction.
 *
 * This function sets a 32-bit unsigned integer parameter with the specified name
 * and value in the given transaction object. It initializes the parameter and
 * checks for any NULL inputs before attempting to set the parameter.
 *
 * @param[in] transaction Pointer to the transaction object where the parameter
 *                       will be set.
 * @param[in] paramName Name of the parameter to set.
 * @param[in] paramValue Value of the parameter to set (32-bit unsigned integer).
 *
 * @return Returns `amxd_status_ok` on success, or an error code on failure.
 *         If any input is NULL, `amxd_status_unknown_error` is returned.
 */
int setUint32Param(amxd_trans_t* transaction, const char* paramName, uint32_t paramValue) {
    int retval = amxd_status_ok;
    amxc_var_t uint32_val;
    amxc_var_init(&uint32_val);
    amxc_var_set_type(&uint32_val, AMXC_VAR_ID_UINT32);

    if((transaction == NULL) || (paramName == NULL)) {
        SAH_TRACEZ_ERROR(ME, "Invalid transaction or parameter name\n");
        retval = amxd_status_unknown_error;
        goto exit;
    }

    amxc_var_set_uint32_t(&uint32_val, paramValue);
    amxd_trans_set_param(transaction, paramName, &uint32_val);
    SAH_TRACEZ_INFO(ME, "Successfully set parameter: %s\n", paramName);

exit:
    amxc_var_clean(&uint32_val);
    return retval;
}

/**
 * @brief Sets a 32-bit signed integer parameter in the provided transaction.
 *
 * This function sets a 32-bit signed integer parameter with the specified name
 * and value in the given transaction object. It initializes the parameter and
 * checks for any NULL inputs before attempting to set the parameter.
 *
 * @param[in] transaction Pointer to the transaction object where the parameter
 *                       will be set.
 * @param[in] paramName Name of the parameter to set.
 * @param[in] paramValue Value of the parameter to set (32-bit signed integer).
 *
 * @return Returns `amxd_status_ok` on success, or an error code on failure.
 *         If any input is NULL, `amxd_status_unknown_error` is returned.
 */
int setint32Param(amxd_trans_t* transaction, const char* paramName, int32_t paramValue) {
    int retval = amxd_status_ok;
    amxc_var_t int32_val;
    amxc_var_init(&int32_val);
    amxc_var_set_type(&int32_val, AMXC_VAR_ID_INT32);

    if((transaction == NULL) || (paramName == NULL)) {
        SAH_TRACEZ_ERROR(ME, "Error: Invalid transaction or parameter name\n");
        retval = amxd_status_unknown_error;
        goto exit;
    }

    amxc_var_set_int32_t(&int32_val, paramValue);
    amxd_trans_set_param(transaction, paramName, &int32_val);
    SAH_TRACEZ_INFO(ME, "Successfully set parameter: %s\n", paramName);
exit:
    amxc_var_clean(&int32_val);
    return retval;
}

/**
 * @brief Sets a 16-bit unsigned integer parameter in the provided transaction.
 *
 * This function sets a 16-bit unsigned integer parameter with the specified name
 * and value in the given transaction object. It initializes the parameter and
 * checks for any NULL inputs before attempting to set the parameter.
 *
 * @param[in] transaction Pointer to the transaction object where the parameter
 *                       will be set.
 * @param[in] paramName Name of the parameter to set.
 * @param[in] paramValue Value of the parameter to set (16-bit unsigned integer).
 *
 * @return Returns `amxd_status_ok` on success, or an error code on failure.
 *         If any input is NULL, `amxd_status_unknown_error` is returned.
 */
int setUint16Param(amxd_trans_t* transaction, const char* paramName, uint16_t paramValue) {
    int retval = amxd_status_ok;
    amxc_var_t uint16_val;
    amxc_var_init(&uint16_val);
    amxc_var_set_type(&uint16_val, AMXC_VAR_ID_UINT16);

    if((transaction == NULL) || (paramName == NULL)) {
        SAH_TRACEZ_ERROR(ME, "Invalid transaction or parameter name\n");
        retval = amxd_status_unknown_error;
        goto exit;
    }

    amxc_var_set_uint16_t(&uint16_val, paramValue);
    amxd_trans_set_param(transaction, paramName, &uint16_val);
    SAH_TRACEZ_INFO(ME, "Successfully set uint16 parameter: %s %x\n", paramName, paramValue);

exit:
    amxc_var_clean(&uint16_val);
    return retval;
}

/**
 * @brief Sets a boolean parameter in the provided transaction.
 *
 * This function sets a boolean parameter with the specified name and value
 * in the given transaction object. It checks for NULL inputs and initializes
 * the parameter before setting it in the transaction.
 *
 * @param[in] transaction Pointer to the transaction object where the parameter
 *                       will be set.
 * @param[in] paramName Name of the parameter to set.
 * @param[in] paramValue Boolean value (true or false) to set for the parameter.
 *
 * @return Returns `amxd_status_ok` on success, or an error code on failure.
 *         If any input is NULL, `amxd_status_unknown_error` is returned.
 */
int setBoolParam(amxd_trans_t* transaction, const char* paramName, bool paramValue) {
    int retval = amxd_status_ok;
    amxc_var_t bool_val;
    amxc_var_init(&bool_val);
    amxc_var_set_type(&bool_val, AMXC_VAR_ID_BOOL);

    if((transaction == NULL) || (paramName == NULL)) {
        SAH_TRACEZ_ERROR(ME, "Invalid transaction or parameter name\n");
        retval = amxd_status_unknown_error;
        goto exit;
    }

    amxc_var_set_bool(&bool_val, paramValue);
    amxd_trans_set_param(transaction, paramName, &bool_val);
    SAH_TRACEZ_INFO(ME, "Successfully set bool parameter: %s %x\n", paramName, paramValue);

exit:
    amxc_var_clean(&bool_val);
    return retval;
}


