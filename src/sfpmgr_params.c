/**
 * @file sfpmgr_params.c
 *
 * @brief This file contains the main ambiorix plugin function and functions to parse and load the ODL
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
#include "sfpmgr.h"
#include "sfpmgr_common.h"

/**
 * @brief Updates the warning structure for the SFP transceiver based on the
 *        key-value pairs in the provided SFP object.
 *
 * This function iterates over the key-value pairs in the SFP object's private
 * data (key_value_pair) and checks for specific SFP warning parameters. If
 * the relevant warning parameters are found, their values are parsed and
 * stored in the provided `sfp_ethtool_param` structure.
 *
 * @param sfp_object [in]  A pointer to the SFP object containing the SFP info
 *                         with key-value pairs.
 * @param sfp_ethtool_param [in,out]  A pointer to the structure that holds
 *                                    the parsed warning parameters. The
 *                                    function will update this structure
 *                                    based on the values found in `sfp_object`.
 *
 * @return int  Returns `SFPMGR_SUCCESS` on success, as this function does not
 *              need to return any other status.
 */
int sfpmgr_update_warning_structure(amxd_object_t* sfp_object, sfp_ethtool_t* sfp_ethtool_param) {
    SAH_TRACEZ_IN(ME);
    sfp_info_t* sfp_info = (sfp_info_t*) sfp_object->priv;
    SAH_TRACEZ_INFO(ME, "updating SFP warning structure\n");

    const amxc_htable_t* const params_table = amxc_var_constcast(amxc_htable_t, &(sfp_info->key_value_pair));
    when_null(params_table, exit);
    when_null(sfp_info, exit);
    amxc_htable_for_each(it, params_table) {
        amxc_var_t* item = amxc_var_from_htable_it(it);
        const char* hash_key = amxc_htable_it_get_key(it);
        char* key = strdup(hash_key);
        char* value = item->data.s;

        if((key == NULL) || (value == NULL)) {
            continue;
        }

        ethtool_trimWhitespaceAndBrackets(key);
        ethtool_trimWhitespaceAndBrackets(value);

        if(strncmp(key, LASER_BIAS_CURRENT_HIGH_WARNING, strlen(key)) == 0) {
            sfp_ethtool_param->warn_hightxbias = (strncmp(value, "On", sizeof("On")) == 0) ? true : false;
        } else if(strncmp(key, LASER_BIAS_CURRENT_LOW_WARNING, strlen(key)) == 0) {
            sfp_ethtool_param->warn_lowtxbias = (strncmp(value, "On", sizeof("On")) == 0) ? true : false;
        } else if(strncmp(key, LASER_OUTPUT_POWER_HIGH_WARNING, strlen(key)) == 0) {
            sfp_ethtool_param->warn_hightxpower = (strncmp(value, "On", sizeof("On")) == 0) ? true : false;
        } else if(strncmp(key, LASER_OUTPUT_POWER_LOW_WARNING, strlen(key)) == 0) {
            sfp_ethtool_param->warn_lowtxpower = (strncmp(value, "On", sizeof("On")) == 0) ? true : false;
        } else if(strncmp(key, MODULE_TEMPERATURE_HIGH_WARNING, strlen(key)) == 0) {
            sfp_ethtool_param->warn_hightemp = (strncmp(value, "On", sizeof("On")) == 0) ? true : false;
        } else if(strncmp(key, MODULE_TEMPERATURE_LOW_WARNING, strlen(key)) == 0) {
            sfp_ethtool_param->warn_lowtemp = (strncmp(value, "On", sizeof("On")) == 0) ? true : false;
        } else if(strncmp(key, MODULE_VOLTAGE_HIGH_WARNING, strlen(key)) == 0) {
            sfp_ethtool_param->warn_highvolt = (strncmp(value, "On", sizeof("On")) == 0) ? true : false;
        } else if(strncmp(key, MODULE_VOLTAGE_LOW_WARNING, strlen(key)) == 0) {
            sfp_ethtool_param->warn_lowvolt = (strncmp(value, "On", sizeof("On")) == 0) ? true : false;
        } else if(strncmp(key, LASER_RX_POWER_HIGH_WARNING, strlen(key)) == 0) {
            sfp_ethtool_param->warn_highrxpower = (strncmp(value, "On", sizeof("On")) == 0) ? true : false;
        } else if(strncmp(key, LASER_RX_POWER_LOW_WARNING, strlen(key)) == 0) {
            sfp_ethtool_param->warn_lowrxpower = (strncmp(value, "On", sizeof("On")) == 0) ? true : false;
        }
        free(key);
    }

exit:
    SAH_TRACEZ_OUT(ME);
    return SFPMGR_SUCCESS;
}

/**
 * @brief Updates the alarm structure based on the key-value pairs in the SFP
 *        object.
 *
 * This function iterates over the key-value pairs in the SFP object's private
 * data and updates the alarm parameters in the provided `sfp_ethtool_param`
 * structure. It checks for specific SFP alarm conditions (e.g., bias current,
 * output power, temperature, voltage) and updates the corresponding flags in
 * the structure based on the values found.
 *
 * @param sfp_object [in]  Pointer to the SFP object containing key-value pairs
 *                         for SFP alarms.
 * @param sfp_ethtool_param [in,out]  Pointer to the structure where alarm
 *                                    parameters will be updated.
 *
 * @return int  Returns `SFPMGR_SUCCESS` to indicate successful operation.
 *              No other error codes are currently used.
 */
int sfpmgr_update_alarm_structure(amxd_object_t* sfp_object, sfp_ethtool_t* sfp_ethtool_param) {
    SAH_TRACEZ_IN(ME);
    sfp_info_t* sfp_info = (sfp_info_t*) sfp_object->priv;

    SAH_TRACEZ_INFO(ME, "updating SFP alarm structure\n");

    const amxc_htable_t* const params_table = amxc_var_constcast(amxc_htable_t, &(sfp_info->key_value_pair));
    when_null(params_table, exit);

    when_null(sfp_info, exit);
    amxc_htable_for_each(it, params_table) {
        amxc_var_t* item = amxc_var_from_htable_it(it);
        const char* hash_key = amxc_htable_it_get_key(it);
        char* key = strdup(hash_key);
        char* value = item->data.s;

        if((key == NULL) || (value == NULL)) {
            continue;
        }

        ethtool_trimWhitespaceAndBrackets(key);
        ethtool_trimWhitespaceAndBrackets(value);

        if(strncmp(key, LASER_BIAS_CURRENT_HIGH_ALARM, strlen(key)) == 0) {
            sfp_ethtool_param->alarm_hightxbias = (strncmp(value, "On", sizeof("On")) == 0) ? true : false;
        } else if(strncmp(key, LASER_BIAS_CURRENT_LOW_ALARM, strlen(key)) == 0) {
            sfp_ethtool_param->alarm_lowtxbias = (strncmp(value, "On", sizeof("On")) == 0) ? true : false;
        } else if(strncmp(key, LASER_OUTPUT_POWER_HIGH_ALARM, strlen(key)) == 0) {
            sfp_ethtool_param->alarm_hightxpower = (strncmp(value, "On", sizeof("On")) == 0) ? true : false;
        } else if(strncmp(key, LASER_OUTPUT_POWER_LOW_ALARM, strlen(key)) == 0) {
            sfp_ethtool_param->alarm_lowtxpower = (strncmp(value, "On", sizeof("On")) == 0) ? true : false;
        } else if(strncmp(key, MODULE_TEMPERATURE_HIGH_ALARM, strlen(key)) == 0) {
            sfp_ethtool_param->alarm_hightemp = (strncmp(value, "On", sizeof("On")) == 0) ? true : false;
        } else if(strncmp(key, MODULE_TEMPERATURE_LOW_ALARM, strlen(key)) == 0) {
            sfp_ethtool_param->alarm_lowtemp = (strncmp(value, "On", sizeof("On")) == 0) ? true : false;
        } else if(strncmp(key, MODULE_VOLTAGE_HIGH_ALARM, strlen(key)) == 0) {
            sfp_ethtool_param->alarm_highvolt = (strncmp(value, "On", sizeof("On")) == 0) ? true : false;
        } else if(strncmp(key, MODULE_VOLTAGE_LOW_ALARM, strlen(key)) == 0) {
            sfp_ethtool_param->alarm_lowvolt = (strncmp(value, "On", sizeof("On")) == 0) ? true : false;
        } else if(strncmp(key, LASER_RX_POWER_HIGH_ALARM, strlen(key)) == 0) {
            sfp_ethtool_param->alarm_highrxpower = (strncmp(value, "On", sizeof("On")) == 0) ? true : false;
        } else if(strncmp(key, LASER_RX_POWER_LOW_ALARM, strlen(key)) == 0) {
            sfp_ethtool_param->alarm_lowrxpower = (strncmp(value, "On", sizeof("On")) == 0) ? true : false;
        }
        free(key);
    }

exit:
    SAH_TRACEZ_OUT(ME);
    return SFPMGR_SUCCESS;
}

/**
 * @brief Updates the status structure with the SFP parameters based on the
 *        key-value pairs in the SFP object.
 *
 * This function iterates through the key-value pairs in the private data of
 * the SFP object, extracts relevant SFP parameters (such as bias current,
 * output power, receiver signal, temperature, and voltage), and updates the
 * corresponding fields in the `sfp_ethtool_param` structure. It parses the
 * values from the key-value pairs and converts them into appropriate units
 * where necessary (e.g., converting optical power to .1 dB).
 *
 * @param sfp_object [in]  Pointer to the SFP object that contains the key-value
 *                         pairs for SFP status information.
 * @param sfp_ethtool_param [in,out]  Pointer to the structure where the SFP
 *                                    status parameters will be updated.
 *
 * @return int  Returns `SFPMGR_SUCCESS` to indicate successful operation.
 *              No other error codes are currently used.
 */
int sfpmgr_update_status_structure(amxd_object_t* sfp_object, sfp_ethtool_t* sfp_ethtool_param) {
    SAH_TRACEZ_IN(ME);
    sfp_info_t* sfp_info = (sfp_info_t*) sfp_object->priv;

    SAH_TRACEZ_INFO(ME, "updating SFP status structure\n");

    when_null(sfp_info, exit);

    const amxc_htable_t* const params_table = amxc_var_constcast(amxc_htable_t, &(sfp_info->key_value_pair));
    when_null(params_table, exit);
    amxc_htable_for_each(it, params_table) {
        amxc_var_t* item = amxc_var_from_htable_it(it);
        const char* hash_key = amxc_htable_it_get_key(it);
        char* key = strdup(hash_key);
        char* value = item->data.s;

        if((key == NULL) || (value == NULL)) {
            continue;
        }

        ethtool_trimWhitespaceAndBrackets(key);
        ethtool_trimWhitespaceAndBrackets(value);
        if(strncmp(key, LASER_BIAS_CURRENT, strlen(key)) == 0) {
            float bias = 0;
            sscanf(value, "%f", &bias);
            sfp_ethtool_param->bias = (uint16_t) bias;
        } else if(strncmp(key, LASER_OUTPUT_POWER, strlen(key)) == 0) {
            float txpower = 0;
            if(sscanf(value, "%*f %*s / %f %*s", &txpower) != 1) {
                SAH_TRACEZ_ERROR(ME, "sscanf failed for '%s'", value);
            } else {
                sfp_ethtool_param->tx_power = txpower * 10; /* converted txpower in .1 db */
            }
        } else if(strncmp(key, RECEIVER_SIGNAL_AVG_OPTICAL_POWER, strlen(key)) == 0) {
            float rxpower = 0;
            if(sscanf(value, "%*f %*s / %f %*s", &rxpower) != 1) {
                SAH_TRACEZ_ERROR(ME, "sscanf failed for '%s'", value);
            } else {
                sfp_ethtool_param->rx_power = rxpower * 10; /* converted rxpower in .1 db */
            }
        } else if(strncmp(key, MODULE_TEMPERATURE, strlen(key)) == 0) {
            float temperature = 0;
            sscanf(value, "%f", &temperature);
            sfp_ethtool_param->temperature = (int16_t) temperature; /* Celsius */
        } else if(strncmp(key, MODULE_VOLTAGE, strlen(key)) == 0) {
            float volt = 0;
            sscanf(value, "%f", &volt);
            sfp_ethtool_param->volt = (uint16_t) volt; /* mv */
        }
        free(key);
    }

exit:
    SAH_TRACEZ_OUT(ME);
    return SFPMGR_SUCCESS;
}

/**
 * @brief Updates the threshold structure with SFP parameter thresholds based
 *        on key-value pairs from the SFP object.
 *
 * This function iterates through the key-value pairs in the private data of
 * the SFP object, parses relevant threshold values (e.g., temperature,
 * voltage, laser bias, laser power, receiver power), and updates the
 * corresponding fields in the `sfp_ethtool_param` structure. The threshold
 * values are parsed from the key-value pairs and, where necessary, converted
 * to appropriate units (e.g., multiplying by 10 for certain parameters to
 * convert thresholds to .1 dB).
 *
 * @param sfp_object [in]  Pointer to the SFP object that contains the key-value
 *                         pairs for SFP threshold information.
 * @param sfp_ethtool_param [in,out]  Pointer to the structure where the SFP
 *                                    threshold parameters will be updated.
 *
 * @return int  Returns `SFPMGR_SUCCESS` to indicate successful operation.
 *              No other error codes are currently used.
 */
int sfpmgr_update_threshold_structure(amxd_object_t* sfp_object, sfp_ethtool_t* sfp_ethtool_param) {
    SAH_TRACEZ_IN(ME);
    sfp_info_t* sfp_info = (sfp_info_t*) sfp_object->priv;

    SAH_TRACEZ_INFO(ME, "updating SFP threshold structure\n");

    const amxc_htable_t* const params_table = amxc_var_constcast(amxc_htable_t, &(sfp_info->key_value_pair));
    when_null(params_table, exit);

    when_null(sfp_info, exit);
    amxc_htable_for_each(it, params_table) {
        amxc_var_t* item = amxc_var_from_htable_it(it);
        const char* key = amxc_htable_it_get_key(it);
        char* value = item->data.s;
        double threshold_power = 0;
        if((key == NULL) || (value == NULL)) {
            continue;
        }

        ethtool_trimWhitespaceAndBrackets(value);
        if(strstr(key, MODULE_TEMP_HIGH_ALARM_THRESHOLD) != NULL) {
            sscanf(value, "%hd", &sfp_ethtool_param->temp_high_alarm);
        } else if(strstr(key, MODULE_TEMP_LOW_ALARM_THRESHOLD) != NULL) {
            sscanf(value, "%hd", &sfp_ethtool_param->temp_low_alarm);
        } else if(strstr(key, MODULE_TEMP_HIGH_WARNING_THRESHOLD) != NULL) {
            sscanf(value, "%hd", &sfp_ethtool_param->temp_high_warning);
        } else if(strstr(key, MODULE_TEMP_LOW_WARNING_THRESHOLD) != NULL) {
            sscanf(value, "%hd", &sfp_ethtool_param->temp_low_warning);
        } else if(strstr(key, MODULE_VOLT_HIGH_ALARM_THRESHOLD) != NULL) {
            sscanf(value, "%hu", &sfp_ethtool_param->volt_high_alarm);
        } else if(strstr(key, MODULE_VOLT_LOW_ALARM_THRESHOLD) != NULL) {
            sscanf(value, "%hu", &sfp_ethtool_param->volt_low_alarm);
        } else if(strstr(key, MODULE_VOLT_HIGH_WARNING_THRESHOLD) != NULL) {
            sscanf(value, "%hu", &sfp_ethtool_param->volt_high_warning);
        } else if(strstr(key, MODULE_VOLT_LOW_WARNING_THRESHOLD) != NULL) {
            sscanf(value, "%hu", &sfp_ethtool_param->volt_low_warning);
        } else if(strstr(key, LASER_BIAS_HIGH_ALARM_THRESHOLD) != NULL) {
            sscanf(value, "%hu", &sfp_ethtool_param->bias_high_alarm);
            sfp_ethtool_param->bias_high_alarm *= 10;
        } else if(strstr(key, LASER_BIAS_LOW_ALARM_THRESHOLD) != NULL) {
            sscanf(value, "%hu", &sfp_ethtool_param->bias_low_alarm);
            sfp_ethtool_param->bias_low_alarm *= 10;
        } else if(strstr(key, LASER_BIAS_HIGH_WARNING_THRESHOLD) != NULL) {
            sscanf(value, "%hu", &sfp_ethtool_param->bias_high_warning);
            sfp_ethtool_param->bias_high_warning *= 10;
        } else if(strstr(key, LASER_BIAS_LOW_WARNING_THRESHOLD) != NULL) {
            sscanf(value, "%hu", &sfp_ethtool_param->bias_low_warning);
            sfp_ethtool_param->bias_low_warning *= 10;
            /* converted threshold_power in .1db hence mutiplying by 10 for below params*/
        } else if(strstr(key, LASER_POWER_HIGH_ALARM_THRESHOLD) != NULL) {
            if(sscanf(value, "%*f %*s / %lf %*s", &threshold_power) == 1) {
                sfp_ethtool_param->tx_power_high_alarm = (int16_t) (threshold_power * 10);
            }
        } else if(strstr(key, LASER_POWER_LOW_ALARM_THRESHOLD) != NULL) {
            if(sscanf(value, "%*f %*s / %lf %*s", &threshold_power) == 1) {
                sfp_ethtool_param->tx_power_low_alarm = (int16_t) (threshold_power * 10);
            }
        } else if(strstr(key, LASER_POWER_HIGH_WARNING_THRESHOLD) != NULL) {
            if(sscanf(value, "%*f %*s / %lf %*s", &threshold_power) == 1) {
                sfp_ethtool_param->tx_power_high_warning = (int16_t) (threshold_power * 10);
            }
        } else if(strstr(key, LASER_POWER_LOW_WARNING_THRESHOLD) != NULL) {
            if(sscanf(value, "%*f %*s / %lf %*s", &threshold_power) == 1) {
                sfp_ethtool_param->tx_power_low_warning = (int16_t) (threshold_power * 10);
            }
        } else if(strstr(key, LASER_RX_POWER_HIGH_ALARM_THRESHOLD) != NULL) {
            if(sscanf(value, "%*f %*s / %lf %*s", &threshold_power) == 1) {
                sfp_ethtool_param->rx_power_high_alarm = (int16_t) (threshold_power * 10);
            }
        } else if(strstr(key, LASER_RX_POWER_LOW_ALARM_THRESHOLD) != NULL) {
            if(sscanf(value, "%*f %*s / %lf %*s", &threshold_power) == 1) {
                sfp_ethtool_param->rx_power_low_alarm = (int16_t) (threshold_power * 10);
            }
        } else if(strstr(key, LASER_RX_POWER_HIGH_WARNING_THRESHOLD) != NULL) {
            if(sscanf(value, "%*f %*s / %lf %*s", &threshold_power) == 1) {
                sfp_ethtool_param->rx_power_high_warning = (int16_t) (threshold_power * 10);
            }
        } else if(strstr(key, LASER_RX_POWER_LOW_WARNING_THRESHOLD) != NULL) {
            if(sscanf(value, "%*f %*s / %lf %*s", &threshold_power) == 1) {
                sfp_ethtool_param->rx_power_low_warning = (int16_t) (threshold_power * 10);
            }
        }
    }

exit:
    SAH_TRACEZ_OUT(ME);
    return SFPMGR_SUCCESS;
}


/**
 * @brief Updates the SFP parameters for DMC SFF-8472 based on the provided
 *        `sfp_ethtool_t` structure.
 *
 * This function checks and updates various parameters of the `sfp_ethtool_param`
 * structure based on bitwise operations with specific byte values in the
 * `options`, `diag_type`, and `en_options` fields. The function handles various
 * status flags and configurations, including optical cooling, power levels,
 * loss of signal, fault conditions, and rate selection. These parameters
 * are updated according to their respective masks and values in the SFF-8427
 * standard.
 *
 * @param sfp_ethtool_param [in,out]  Pointer to the structure containing the
 *                                    SFP parameters to be updated. The function
 *                                    modifies this structure based on the
 *                                    bitwise checks.
 *
 * @return void  This function does not return any value.
 */
void update_dmc_sff8472_params (sfp_ethtool_t* sfp_ethtool_param) {
    SAH_TRACEZ_IN(ME);

    if(sfp_ethtool_param == NULL) {
        SAH_TRACEZ_ERROR(ME, "Invalid sfp_param\n");
        return;
    }

    SAH_TRACEZ_INFO(ME, "updating DMC 8472 Params\n");

    sfp_ethtool_param->optcooltrans = (SFF_8472_A0_BYTE_64_COOLED_TRANS & sfp_ethtool_param->options[0]) ? true : false;
    sfp_ethtool_param->optlinearrcvr = (SFF_8472_A0_BYTE_64_LINEAR_RCVR & sfp_ethtool_param->options[0]) ? true : false;
    sfp_ethtool_param->optpwrlvl = (SFF_8472_A0_BYTE_64_POWER_LVL_1 & sfp_ethtool_param->options[0]) ? true : false;
    if(sfp_ethtool_param->optpwrlvl == POWER_LEVEL_0) {
        sfp_ethtool_param->optpwrlvl = POWER_LEVEL_1;         /* if value is 0 it indicates power level 1 */
    } else if(sfp_ethtool_param->optpwrlvl == POWER_LEVEL_1) {
        sfp_ethtool_param->optpwrlvl = POWER_LEVEL_2;         /* if value is 1 it indicates power level 2 */
    } else {
        sfp_ethtool_param->optpwrlvl = POWER_LEVEL_0;
    }
    sfp_ethtool_param->optlos = (SFF_8472_A0_BYTE_65_LOS & sfp_ethtool_param->options[1]) ? true : false;
    sfp_ethtool_param->optinvlos = (SFF_8472_A0_BYTE_65_INVERTED_LOS & sfp_ethtool_param->options[1]) ? true : false;
    sfp_ethtool_param->opttxfault = (SFF_8472_A0_BYTE_65_TX_FAULT & sfp_ethtool_param->options[1]) ? true : false;
    sfp_ethtool_param->opttxdisable = (SFF_8472_A0_BYTE_65_TX_DISABLE & sfp_ethtool_param->options[1]) ? true : false;
    sfp_ethtool_param->optrateselect = (SFF_8472_A0_BYTE_65_RATE_SELECT & sfp_ethtool_param->options[1]) ? true : false;
    sfp_ethtool_param->dmctypeImplemented = (SFF_8472_A0_BYTE_92_IMPL & sfp_ethtool_param->diag_type) ? true : false;
    sfp_ethtool_param->dmctypeInternalcal = (SFF_8472_A0_BYTE_92_INTERNAL & sfp_ethtool_param->diag_type) ? true : false;
    sfp_ethtool_param->dmctypeExternalcal = (SFF_8472_A0_BYTE_92_EXTERNAL & sfp_ethtool_param->diag_type) ? true : false;
    sfp_ethtool_param->dmctypeRxAvgPwr = (SFF_8472_A0_BYTE_92_RXAVGPWR & sfp_ethtool_param->diag_type) ? true : false;
    sfp_ethtool_param->eocalarmsImplemented = (SFF_8472_A0_BYTE_93_ALARM & sfp_ethtool_param->en_options) ? true : false;
    sfp_ethtool_param->eocsofttxDisable = (SFF_8472_A0_BYTE_93_SOFT_TX_DISABLE & sfp_ethtool_param->en_options) ? true : false;
    sfp_ethtool_param->eocsofttxFault = (SFF_8472_A0_BYTE_93_SOFT_TX_FAULT & sfp_ethtool_param->en_options) ? true : false;
    sfp_ethtool_param->eocsoftrxLOS = (SFF_8472_A0_BYTE_93_SOFT_RX_LOS & sfp_ethtool_param->en_options) ? true : false;
    sfp_ethtool_param->eocsoftrateSelect = (SFF_8472_A0_BYTE_93_SOFT_RATE_SELECT & sfp_ethtool_param->en_options) ? true : false;
    sfp_ethtool_param->sff8079appSelect = (SFF_8472_A0_BYTE_93_SFF_8079 & sfp_ethtool_param->en_options) ? true : false;
    sfp_ethtool_param->sff8431softrateSelect = (SFF_8472_A0_BYTE_93_SFF_8431 & sfp_ethtool_param->en_options) ? true : false;
    sfp_ethtool_param->txdisableState = (SFF_8472_A2_BYTE_110_TX_DISABLE & sfp_ethtool_param->option) ? true : false;
    sfp_ethtool_param->rs1State = (SFF_8472_A2_BYTE_110_RS1_STATE & sfp_ethtool_param->option) ? true : false;
    sfp_ethtool_param->rateselectState = (SFF_8472_A2_BYTE_110_RATE_SELECT & sfp_ethtool_param->option) ? true : false;
    sfp_ethtool_param->txfaultState = (SFF_8472_A2_BYTE_110_TX_FAULT & sfp_ethtool_param->option) ? true : false;
    sfp_ethtool_param->rxlosState = (SFF_8472_A2_BYTE_110_RX_LOS & sfp_ethtool_param->option) ? true : false;
    sfp_ethtool_param->datareadybarState = (SFF_8472_A2_BYTE_110_DATA_READY & sfp_ethtool_param->option) ? true : false;
    sfp_ethtool_param->softtxdisableSelect = (SFF_8472_A0_BYTE_93_SOFT_TX_DISABLE & sfp_ethtool_param->en_options) ? true : false;
    sfp_ethtool_param->softrateselectSelect = (SFF_8472_A0_BYTE_93_SOFT_RATE_SELECT & sfp_ethtool_param->en_options) ? true : false;

    SAH_TRACEZ_OUT(ME);
}

/**
 * @brief Updates the SFP (Small Form-factor Pluggable) base and extended
 *        parameters in the provided `sfp_ethtool_t` structure based on data
 *        retrieved from the `sfp_object`.
 *
 * This function extracts key-value pairs from the internal `sfp_info` structure
 * within the `sfp_object` and updates the corresponding fields in the
 * `sfp_ethtool_param` structure. It parses various fields such as
 * transceiver type, vendor information, and wavelength, and also processes
 * additional parameters related to diagnostic monitoring, options, and
 * compliance.
 *
 * @param sfp_object [in] Pointer to an `amxd_object_t` structure, which
 *                       contains the private `sfp_info` data that holds
 *                       the key-value pairs to be processed.
 * @param sfp_ethtool_param [in,out]  Pointer to the `sfp_ethtool_t` structure
 *                                    that will be updated with extracted values.
 *
 * @return int  Returns `SFPMGR_TRUE` on success, `SFPMGR_INVALID` on failure.
 */
int sfpmgr_update_base_ext_structure (amxd_object_t* sfp_object, sfp_ethtool_t* sfp_ethtool_param) {
    SAH_TRACEZ_IN(ME);
    int retval = 0;
    u_int16_t laserWavelength;
    sfp_info_t* sfp_info = (sfp_info_t*) sfp_object->priv;

    if(sfp_info == NULL) {
        SAH_TRACEZ_ERROR(ME, "sfp_info is null and so returnig");
        return SFPMGR_INVALID;
    }

    /* setting default value for Transceiver type */
    strncpy((char*) sfp_ethtool_param->transceiver_type, "Unavailable", sizeof(sfp_ethtool_param->transceiver_type) - 1);
    sfp_ethtool_param->transceiver_type[sizeof(sfp_ethtool_param->transceiver_type) - 1] = '\0';

    const amxc_htable_t* const params_table = amxc_var_constcast(amxc_htable_t, &(sfp_info->key_value_pair));
    if(params_table == NULL) {
        SAH_TRACEZ_ERROR(ME, "params_table is null so returning here");
        return SFPMGR_INVALID;
    }
    when_null(params_table, exit);
    when_null(sfp_info, exit);

    SAH_TRACEZ_INFO(ME, "updating SFP Base External Identification\n");

    amxc_htable_for_each(it, params_table) {
        SAH_TRACEZ_INFO(ME, "amxc_htable_for_each\n");
        amxc_var_t* item = amxc_var_from_htable_it(it);
        const char* key = amxc_htable_it_get_key(it);
        char* value = item->data.s;

        if((key == NULL) || (value == NULL)) {
            SAH_TRACEZ_INFO(ME, "amxc_var_from_htable_it key and value is {%s}", value);
            continue;
        } else {
            SAH_TRACEZ_INFO(ME, "key is {%s} : value is = {%s}", key, value);
        }

        retval = ethtool_trimWhitespaceAndBrackets(value);
        if(retval == SFPMGR_FALSE) {
            SAH_TRACEZ_ERROR(ME, "failed to trim whitespace and brackets from the value");
            return SFPMGR_INVALID;
        }
        if(strstr(key, "Identifier") != NULL) {

            /* This logic is for SFPType implementation */
            const char* start = strchr(value, '(');
            const char* end = strchr(value, ')');

            if((start != NULL) && (end != NULL) && (end > start)) {
                /* Copy the content inside the brackets */
                size_t length = end - start - 1;
                if(length < sizeof(sfp_ethtool_param->id)) {
                    strncpy((char*) sfp_ethtool_param->id, start + 1, length);
                    sfp_ethtool_param->id[length] = '\0';  /* Null-terminate the string */
                }
            }
        } else if(strstr(key, "Extended identifier") != NULL) {
            sscanf(value, "%hhx", &sfp_ethtool_param->ext_id);
        } else if(strstr(key, "Connector") != NULL) {
            sscanf(value, "%hhx", &sfp_ethtool_param->connector);
        } else if(strstr(key, "Transceiver codes") != NULL) {
            u_int8_t codes[9] = {0};
            sscanf(value, "%hhx %hhx %hhx %hhx %hhx %hhx %hhx %hhx %hhx",
                   &codes[0], &codes[1], &codes[2], &codes[3],
                   &codes[4], &codes[5], &codes[6], &codes[7], &codes[8]);
            snprintf((char*) sfp_ethtool_param->transceiver, sizeof(sfp_ethtool_param->transceiver),
                     "%02x%02x%02x%02x%02x%02x%02x%02x%02x",
                     codes[0], codes[1], codes[2], codes[3],
                     codes[4], codes[5], codes[6], codes[7], codes[8]);
        } else if(strstr(key, "Transceiver type") != NULL) {
            if(value != NULL) {
                const char* transceiver_type_pos = strstr(value, "Ethernet:");
                if(transceiver_type_pos != NULL) {
                    /* Ethtool has ethernet word so  added logic to remove */
                    transceiver_type_pos += strlen("Ethernet: ");
                    strncpy((char*) sfp_ethtool_param->transceiver_type, transceiver_type_pos, sizeof(sfp_ethtool_param->transceiver_type) - 1);
                }
            } else {
                strncpy((char*) sfp_ethtool_param->transceiver_type, "Unavailable", sizeof(sfp_ethtool_param->transceiver_type) - 1);
            }
            sfp_ethtool_param->transceiver_type[sizeof(sfp_ethtool_param->transceiver_type) - 1] = '\0';
        } else if(strstr(key, "Encoding") != NULL) {
            sscanf(value, "%hhx", &sfp_ethtool_param->encoding);
        } else if(strstr(key, "BR, Nominal") != NULL) {
            sscanf(value, "%hu", &sfp_ethtool_param->br_nominal);
            sfp_ethtool_param->br_nominal = sfp_ethtool_param->br_nominal / 100;
        } else if(strstr(key, "Rate identifier") != NULL) {
            sscanf(value, "%hhx", &sfp_ethtool_param->rate_id);
        } else if(strstr(key, "Length (SMF,km)") != NULL) {
            sscanf(value, "%hhu", &sfp_ethtool_param->len_SMF_km);
        } else if(strstr(key, "Length (SMF)") != NULL) {
            int intValue = atoi(value);
            sfp_ethtool_param->len_SMF = (u_int16_t) (intValue / 100); /* Length supported for single mode fiber is in units of 100 m. */
        } else if(strstr(key, "Length (50um)") != NULL) {
            if(value != 0) {
                snprintf(value, sizeof(value), "%u", (int) strtol(value, NULL, 10) / 10);
            }
            sscanf(value, "%hu", &sfp_ethtool_param->len_50um);
        } else if(strstr(key, "Length (62.5um)") != NULL) {
            if(value != 0) {
                snprintf(value, sizeof(value), "%u", (int) strtol(value, NULL, 10) / 10);
            }
            sscanf(value, "%hu", &sfp_ethtool_param->len_62dot5um);
        } else if(strstr(key, "Length (OM3)") != NULL) {
            sscanf(value, "%hhu", &sfp_ethtool_param->len_OM3);
        } else if(strstr(key, "Vendor name") != NULL) {
            strncpy((char*) sfp_ethtool_param->vendor_name, value, sizeof(sfp_ethtool_param->vendor_name) - 1);
            sfp_ethtool_param->vendor_name[sizeof(sfp_ethtool_param->vendor_name) - 1] = '\0';
        } else if(strstr(key, "Vendor OUI") != NULL) {
            char temp_vendor_oui[sizeof(sfp_ethtool_param->vendor_oui)];
            CONVERT_TOUPPER(temp_vendor_oui, value, sizeof(temp_vendor_oui));
            strncpy((char*) sfp_ethtool_param->vendor_oui, temp_vendor_oui, sizeof(sfp_ethtool_param->vendor_oui));
        } else if(strstr(key, "Vendor PN") != NULL) {
            strncpy((char*) sfp_ethtool_param->vendor_pn, value, sizeof(sfp_ethtool_param->vendor_pn) - 1);
            sfp_ethtool_param->vendor_pn[sizeof(sfp_ethtool_param->vendor_pn) - 1] = '\0';
        } else if(strstr(key, "Vendor rev") != NULL) {
            strncpy((char*) sfp_ethtool_param->vendor_rev, value, sizeof(sfp_ethtool_param->vendor_rev) - 1);
            sfp_ethtool_param->vendor_rev[sizeof(sfp_ethtool_param->vendor_rev) - 1] = '\0';
        } else if(strstr(key, "BR margin, max") != NULL) {
            sscanf(value, "%hhu", &sfp_ethtool_param->br_max);
        } else if(strstr(key, "BR margin, min") != NULL) {
            sscanf(value, "%hhu", &sfp_ethtool_param->br_min);
        } else if(strstr(key, "Vendor SN") != NULL) {
            strncpy((char*) sfp_ethtool_param->vendor_sn, value, sizeof(sfp_ethtool_param->vendor_sn) - 1);
            sfp_ethtool_param->vendor_sn[sizeof(sfp_ethtool_param->vendor_sn) - 1] = '\0';
        } else if(strstr(key, "Date code") != NULL) {
            strncpy((char*) sfp_ethtool_param->vendor_date_code, value, sizeof(sfp_ethtool_param->vendor_date_code) - 1);
            sfp_ethtool_param->vendor_date_code[sizeof(sfp_ethtool_param->vendor_date_code) - 1] = '\0';
        } else if(strstr(key, "Option values") != NULL) {
            sscanf(value, "%hhx %hhx", &sfp_ethtool_param->options[0], &sfp_ethtool_param->options[1]);
        } else if(strstr(key, "Laser wavelength") != NULL) {
            sscanf(value, "%hu", &laserWavelength);
            /* Split the laser wavelength into 8-bit MSB (wavelength) */
            u_int8_t msb = (laserWavelength >> 8) & 0xFF;
            /* The wavelength read  is in the units of 10nm.
               Converting it to nm by multiplying with 10. */
            sfp_ethtool_param->wave_length[0] = msb * 10;
        } else if(strstr(key, "Diagnostic Monitoring Type") != NULL) {
            sscanf(value, "%hhx", &sfp_ethtool_param->diag_type);
        } else if(strstr(key, "Enhanced Options") != NULL) {
            sscanf(value, "%hhx", &sfp_ethtool_param->en_options);
        } else if(strstr(key, "SFF-8472 Compliance") != NULL) {
            sscanf(value, "%hhx", &sfp_ethtool_param->sff_vercompliance);
        } else if(strstr(key, "Optional Status/Control Bits") != NULL) {
            sscanf(value, "%hhx", &sfp_ethtool_param->option);
        }
    }
    /* This ensures that valid transceiver codes are identified as AE WAN types to update Wavelength and RX Wavelength */
    if(sfp_ethtool_param->transceiver[TRANSCEIVER_INDEX] != '0') {
        sfp_ethtool_param->wave_length[0] = laserWavelength;
    }
exit:
    SAH_TRACEZ_OUT(ME);
    return SFPMGR_TRUE;
}
