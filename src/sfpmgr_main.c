/**
 * @file sfpmgr_main.c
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
#include "optical_if.h"
#include <dlfcn.h>

static amxp_timer_t* init_timer = NULL;
static amxp_timer_t* discovery_timer = NULL;
static sfp_app_t app;
amxm_shared_object_t* so_load_controllers_discovery = NULL;
amxm_shared_object_t* so_llapi = NULL;
extern amxm_module_t* mod;

/**
 * @brief Retrieves the `dm` (data manager) associated with the application.
 *
 * This function returns the `dm` pointer from the `app` structure. The `dm`
 * represents the data manager, which is typically used to manage or store
 * application-specific data. This function provides access to the `dm`
 * object, which can be used by other parts of the application.
 *
 * @return A pointer to the `amxd_dm_t` structure representing the data manager.
 *         The returned pointer is the same as stored in the `app` structure.
 *         It is the caller's responsibility to ensure that `app.dm` is valid
 *         before using the returned pointer.
 */
amxd_dm_t* sfp_get_dm(void) {
    return app.dm;
}

/**
 * @brief Retrieves the `parser` associated with the application.
 *
 * This function returns the `parser` pointer from the `app` structure. The
 * `parser` is used to parse or process input data or configurations relevant
 * to the application. This function provides access to the `parser` object,
 * allowing other parts of the application to interact with it.
 *
 * @return A pointer to the `amxo_parser_t` structure representing the parser.
 *         The returned pointer is the same as stored in the `app` structure.
 *         It is the caller's responsibility to ensure that `app.parser` is
 *         valid before using the returned pointer.
 */
amxo_parser_t* sfp_get_parser(void) {
    return app.parser;
}

/**
 * @brief Constructs the ODL file path based on the application name.
 *
 * This function constructs the full path of the ODL (Object Definition Language)
 * file corresponding to the provided application name. The path is built using
 * a predefined constant for the default ODL path and appending the application
 * name with a `.odl` extension. It returns a dynamically allocated string
 * containing the full path of the ODL file.
 *
 * @param app_name The application name used to generate the ODL file path.
 *                 If this parameter is NULL, the function returns NULL.
 *
 * @return A dynamically allocated string containing the full path to the ODL file.
 *         The caller is responsible for freeing the returned string. If
 *         `app_name` is NULL, the function returns NULL.
 */
static char* get_odl_file_name(const char* app_name) {
    char* buffer = NULL;
    amxc_string_t odl_path;

    if(app_name == NULL) {
        return buffer;
    }

    amxc_string_init(&odl_path, 0);
    amxc_string_setf(&odl_path, "/%s/%s.odl", DEFAULT_ODL_PATH, app_name);


    buffer = amxc_string_take_buffer(&odl_path);
    amxc_string_clean(&odl_path);
    SAH_TRACEZ_INFO(ME, "SFP Mgr ODL path is %s", buffer);
    return buffer;
}

/**
 * @brief Loads the ODL (Object Definition Language) file and parses it.
 *
 * This function loads the provided ODL file and uses the `parser` to parse its
 * content into the data structure represented by `dm`. It disables the signal
 * manager temporarily, performs the parsing, and then re-enables the signal manager.
 *
 * @param dm A pointer to the data manager (`amxd_dm_t`), which is used to store
 *           the parsed data.
 * @param parser A pointer to the parser (`amxo_parser_t`), which is used to parse
 *               the ODL file.
 * @param odl_file A string representing the path to the ODL file to be loaded
 *                 and parsed.
 *
 * @return An integer status code. If successful, returns the result of
 *         `amxo_parser_parse_file`. If any of the input parameters are NULL or
 *         if parsing fails, returns `ERROR`.
 */
static int sfpmgr_load_odl(amxd_dm_t* dm,
                           amxo_parser_t* parser,
                           char* odl_file) {
    int retval = -1;
    amxd_object_t* root_obj = NULL;

    if((dm == NULL) || (parser == NULL) || (odl_file == NULL)) {
        return retval;
    }

    root_obj = amxd_dm_get_root(dm);
    if(root_obj == NULL) {
        return retval;
    }

    amxp_sigmngr_enable(&dm->sigmngr, false);
    retval = amxo_parser_parse_file(parser, odl_file, root_obj);
    amxp_sigmngr_enable(&dm->sigmngr, true);

    return retval;
}

/**
 * @brief Initiates the SFP discovery process.
 *
 * This function starts the SFP (Small Form-factor Pluggable) discovery process
 * a few seconds after the module is loaded. It checks if there are any SFP
 * cages instantiated, and if not, it triggers the discovery process by calling
 * the appropriate function. The function also cleans up the allocated memory
 * and stops the timer when the discovery process is complete.
 *
 * @param timer A pointer to the timer that is used to trigger the discovery
 *              process.
 * @param priv A private data pointer, which may contain additional context or
 *             data (not used in this function).
 *
 * @return This function does not return any value.
 */
void sfpmgr_start_discovery (amxp_timer_t* timer, void* priv) {
    int rv = -1;
    amxc_var_t data;
    amxc_var_t ret;

    amxc_var_init(&data);
    amxc_var_init(&ret);

    amxc_var_set_type(&data, AMXC_VAR_ID_HTABLE);
    amxc_var_set_type(&ret, AMXC_VAR_ID_HTABLE);

    SAH_TRACEZ_IN(ME);

    /* start the SFP discovery a few seconds after loading the module */
    /* Request SFP Cage discovery if there are no SFP cage instantiated */
    const char* ctrl = mod_ctrl_get(NULL, DISCOVERY_CTRL);
    rv = amxm_execute_function(ctrl, DISCOVERY_NS, "discover", &data, &ret);
    SAH_TRACEZ_INFO(ME, "discover invocation returned rv = %d\n", rv);

    amxc_var_clean(&data);
    amxc_var_clean(&ret);
    amxp_timer_stop(timer);
    return;
}

/**
 * @brief Starts a timer to trigger the SFP discovery process.
 *
 * This function creates and initializes a timer to start the SFP discovery
 * process. It sets an interval for the timer and starts it, which will trigger
 * the discovery process after a specified delay. If any step of the timer
 * creation or starting fails, an error message is logged.
 *
 * @return An integer value indicating the result of the timer creation and
 *         start operation.
 *         - 0 indicates success.
 *         - A non-zero value indicates failure.
 */
int sfpmgr_discovery_start_timer (void) {
    int rv = -1;
    /* Create a new timer for starting discovery  */
    rv = amxp_timer_new(&discovery_timer, sfpmgr_start_discovery, NULL);
    if(rv != 0) {
        SAH_TRACEZ_ERROR(ME, "Failed to start discovery timer rv=%d\n", rv);
        goto exit;                                  // Jump to exit label on failure
    }
    amxp_timer_set_interval(discovery_timer, 1000); /* 1000 ms */
    rv = amxp_timer_start(discovery_timer, 100);    /* 100 ms */
    if(rv != 0) {
        SAH_TRACEZ_ERROR(ME, "Failed to start discovery timer: rv = %d\n", rv);
        goto exit;  // Jump to exit label on failure
    }
exit:
    return rv;
}

/**
 * sfpmgr_diagpoll_start_timer - Initializes and starts the SFP diagnostics polling timer
 *
 * This function creates and starts a timer that checks the presence of SFP
 * modules by polling at regular intervals. If the timer creation or starting
 * fails, an error is logged, and the function exits with a failure status.
 *
 * Return:
 *  - int: Returns 0 on success, non-zero error code on failure.
 */
int sfpmgr_diagpoll_start_timer (void) {
    int rv = -1;

    /* Diagnostics polling check */
    rv = amxp_timer_new(&init_timer, sfpmgr_poll_sfp, NULL);
    if(rv != 0) {
        SAH_TRACEZ_ERROR(ME, "Failed to create diagpoll timer: rv = %d\n", rv);
        goto exit;  // Jump to exit label on failure
    }
    amxp_timer_set_interval(init_timer, 2000);
    rv = amxp_timer_start(init_timer, 100);
    if(rv != 0) {
        SAH_TRACEZ_ERROR(ME, "Failed to start diagpoll timer: rv = %d\n", rv);
        goto exit;  // Jump to exit label on failure
    }

exit:
    return rv;
}

/**
 * @brief Initializes the timers for diagpoll and discovery process.
 *
 * This function initializes the timer for diagpoll and triggers
 * the discovery process by starting the associated timers. These timers are
 * responsible for periodically checking the presence of SFP
 * devices and initiating the discovery process.
 *
 * @param reason The reason for initializing the timers (used for logging purposes).
 * @param dm Unused parameter for device management structure.
 * @param parser Unused parameter for parser structure.
 *
 * @return An integer value indicating the success or failure of the timer
 *         initialization:
 *         - 0 indicates success.
 *         - A non-zero value indicates failure.
 */
int sfpmgr_timer_init (int reason,
                       UNUSED amxd_dm_t* dm,
                       UNUSED amxo_parser_t* parser) {
    int rv = -1;

    SAH_TRACEZ_INFO(ME, "Link Timer Initialization started: reason = %d\n", reason);

    rv = sfpmgr_diagpoll_start_timer();

    if(rv != 0) {
        goto exit;  // Jump to exit label on failure
    }

    rv = sfpmgr_discovery_start_timer();

    if(rv != 0) {
        goto exit;  // Jump to exit label on failure
    }

exit:
    return rv;
}

/**
 * @brief Loads the SFP discovery controller module dynamically.
 *
 * This function attempts to load the SFP discovery controller module from a
 * specified directory. It uses a dynamic shared object (DSO) loader to load
 * the module and logs the success or failure of the operation.
 *
 * @param mod_dir Directory path where the module is located (currently unused).
 *
 * @return An integer value indicating the result of the module load operation:
 *         - 0 indicates success.
 *         - A non-zero value indicates failure.
 */
static int dm_mngr_load_controllers_discovery(amxd_dm_t* dm, const char* mod_dir) {
    int rv = -1;
    amxc_string_t mod_path;
    const char* name = NULL;
    amxd_object_t* sfpmgr_obj = NULL;
    const amxc_var_t* controller = NULL;

    amxc_string_init(&mod_path, 0);

    when_null_trace(dm, exit, ERROR, "DM is NULL");
    when_null_trace(mod_dir, exit, ERROR, "mod_dir is NULL");

    sfpmgr_obj = amxd_dm_findf(dm, SFP_CAGE_PATH);
    when_null_trace(sfpmgr_obj, exit, ERROR, "sfpmgr_obj is NULL");

    controller = amxd_object_get_param_value(sfpmgr_obj, "SupportedDiscoveryControllers");
    when_null_trace(controller, exit, ERROR, "controller is NULL");

    name = GET_CHAR(controller, NULL);
    when_null_trace(name, exit, ERROR, "name is NULL");

    amxc_string_setf(&mod_path, "%s/%s.so", mod_dir, name);
    SAH_TRACEZ_INFO(ME, "Loading controller '%s' (file = %s)", name, amxc_string_get(&mod_path, 0));

    rv = amxm_so_open(&so_load_controllers_discovery, name, amxc_string_get(&mod_path, 0));
    SAH_TRACEZ_ERROR(ME, "Loading controller '%s' %s %d", name, rv ? "failed" : "successful", rv);
    when_failed_trace(rv, exit, WARNING, "Not continuing with loading modules");

exit:
    amxc_string_clean(&mod_path);

    return rv;
}

/**
 * @brief Loads the LLAPI controller module dynamically.
 *
 * This function attempts to load the LLAPI (Low-Level API) controller module
 * from a specified directory. It uses a dynamic shared object (DSO) loader to
 * load the module and logs the success or failure of the operation.
 *
 * @param mod_dir Directory path where the module is located (currently unused).
 *
 * @return An integer value indicating the result of the module load operation:
 *         - 0 indicates success.
 *         - A non-zero value indicates failure.
 */
static int dm_mngr_load_controllers_llapi(amxd_dm_t* dm, const char* mod_dir) {
    int rv = -1;
    amxc_string_t mod_path;
    const char* name = NULL;
    amxd_object_t* sfpmgr_obj = NULL;
    const amxc_var_t* controller = NULL;

    amxc_string_init(&mod_path, 0);

    when_null_trace(dm, exit, ERROR, "DM is NULL");
    when_null_trace(mod_dir, exit, ERROR, "mod_dir is NULL");

    sfpmgr_obj = amxd_dm_findf(dm, SFP_CAGE_PATH);
    when_null_trace(sfpmgr_obj, exit, ERROR, "sfpmgr_obj is NULL");

    controller = amxd_object_get_param_value(sfpmgr_obj, "SupportedLLAPIControllers");
    when_null_trace(controller, exit, ERROR, "controller is NULL");

    name = GET_CHAR(controller, NULL);
    when_null_trace(name, exit, ERROR, "name is NULL");

    amxc_string_setf(&mod_path, "%s/%s.so", mod_dir, name);
    SAH_TRACEZ_INFO(ME, "Loading controller '%s' (file = %s)", name, amxc_string_get(&mod_path, 0));

    rv = amxm_so_open(&so_load_controllers_discovery, name, amxc_string_get(&mod_path, 0));
    SAH_TRACEZ_ERROR(ME, "Loading controller '%s' %s %d", name, rv ? "failed" : "successful", rv);
    when_failed_trace(rv, exit, WARNING, "Not continuing with loading modules");

exit:
    amxc_string_clean(&mod_path);

    return rv;
}

/**
 * @brief Initializes the SFP manager by loading required controllers.
 *
 * Registers core functions and attempts to load the discovery and LLAPI controller modules
 * from the specified directory.
 *
 * @param[in] dm Pointer to the device manager object.
 * @param[in] parser Pointer to the parser object.
 *
 * @return 0 on success -1 if any module fails to load.
 */
int sfpmgr_init (amxd_dm_t* dm, amxo_parser_t* parser) {
    int rv = -1;
    const char* mod_dir = GETP_CHAR(&parser->config, "sfpmgr.mod-dir");

    when_null_trace(mod_dir, exit, ERROR, "mod_dir is NULL");

    sfpmgr_register_core_functions();

    rv = dm_mngr_load_controllers_discovery(dm, mod_dir);
    when_failed_trace(rv, exit, ERROR, "Failed to load SupportedControllers Discovery");

    rv = dm_mngr_load_controllers_llapi(dm, mod_dir);
    when_failed_trace(rv, exit, ERROR, "Failed to load SupportedControllers LLAPI");

exit:
    return rv;
}

/**
 * @brief Retrieves the controller parameter from the provided object or the default object.
 *
 * This function searches for the controller parameter in the given object. If the
 * object is not provided, it defaults to searching in the SFP manager object. If
 * the controller parameter is not found in the provided object, the function will
 * look for it in the default SFP manager object.
 *
 * @param obj The object from which to retrieve the controller parameter. If `NULL`,
 *            the default object is used.
 * @param ctrl_param The name of the controller parameter to retrieve.
 *
 * @return A string containing the controller name, or `NULL` if the parameter is
 *         not found.
 */
const char* mod_ctrl_get(amxd_object_t* obj, const char* ctrl_param) {
    SAH_TRACEZ_IN(ME);
    amxd_object_t* sfp_obj = amxd_dm_findf(sfp_get_dm(), SFP_CAGE_PATH);
    const amxc_var_t* ctrl_arg = NULL;
    const char* ctrl_name = NULL;

    // If no object is given, use the default
    if(obj == NULL) {
        obj = sfp_obj;
    }
    ctrl_arg = amxd_object_get_param_value(obj, ctrl_param);
    // If no controller value is found, try the default
    if(ctrl_arg == NULL) {
        ctrl_arg = amxd_object_get_param_value(sfp_obj, ctrl_param);
    }
    ctrl_name = GET_CHAR(ctrl_arg, NULL);
    SAH_TRACEZ_OUT(ME);
    return ctrl_name;
}

/**
 * @brief Main function for managing SFP (Small Form-factor Pluggable) operations.
 *
 * This function handles both the start and stop operations of the SFP manager.
 * It initializes the necessary resources, loads the ODL file, configures the
 * SFP manager, and manages timers for SFP presence checks. Depending on the
 * reason provided, it either starts the SFP manager or stops it.
 *
 * @param reason The reason for invoking the function, either `START` or `STOP`.
 * @param dm A pointer to the data model object used by the SFP manager.
 * @param parser A pointer to the parser used for loading configuration.
 *
 * @return Returns 0 on success or an error code (typically `ERROR`) on failure.
 */
int _sfpmgr_main(int reason,
                 amxd_dm_t* dm,
                 amxo_parser_t* parser) {
    int retval = -1;

    if((dm == NULL) || (parser == NULL)) {
        SAH_TRACEZ_ERROR(ME, "Arguments are NULL\n");
        goto exit;  /* Jump to exit label on failure */
    }

    char* odl = get_odl_file_name("tr181-sfpmgr");
    if(odl == NULL) {
        SAH_TRACEZ_ERROR(ME, "Unable to fetch ODL name\n");
        goto exit;  /* Jump to exit label on failure */
    }

    if(sfpmgr_load_odl(dm, parser, odl) != 0) {
        SAH_TRACEZ_ERROR(ME, "Unable to load ODL");
        goto exit;  /* Jump to exit label on failure */
    }

    retval = sfpmgr_init(dm, parser);

    switch(reason) {
    case AMXO_START:
        SAH_TRACEZ_INFO(ME, "START event received\n");
        app.dm = dm;
        app.parser = parser;
        retval = sfpmgr_timer_init(reason, dm, parser);
        if(retval != 0) {
            goto exit;     // Jump to exit label on failure
        }
        SAH_TRACEZ_INFO(ME, "Initialization completed: retval = %d\n", retval);
        break;
    case AMXO_STOP:
        amxm_so_close(&so_load_controllers_discovery);
        amxm_so_close(&so_llapi);
        amxm_module_deregister(&mod);
        SAH_TRACEZ_INFO(ME, "STOP event received\n");
        app.dm = NULL;
        app.parser = NULL;
        retval = 0;
        break;
    default:
        break;
    }

exit:
    /* Clean up resources and log failure only if it's not already logged */
    SAH_TRACEZ_INFO(ME, "Initialization : retval = %d\n", retval);
    return retval;
}
