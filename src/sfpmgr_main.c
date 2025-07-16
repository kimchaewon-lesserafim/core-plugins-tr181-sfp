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
#include "sfpmgr.h"
#include "optical_if.h"
#include <dlfcn.h>

static amxp_timer_t* init_timer = NULL;
static amxp_timer_t* discovery_timer = NULL;
static sfp_app_t app;
amxm_shared_object_t* so_load_controllers_discovery = NULL;
extern amxm_module_t* mod;

static int sfpmgr_discovery_start_timer (void);
static void sfpmgr_start_discovery (amxp_timer_t* timer, void* priv);
static int sfpmgr_diagpoll_start_timer (void);
static int sfpmgr_timer_init (int reason);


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

amxo_parser_t* sfp_get_parser(void) {
    return app.parser;
}

void sfp_set_dm_parser(amxd_dm_t* dm, amxo_parser_t* parser) {
    app.dm = dm;
    app.parser = parser;
}

/**
 * @brief Initiates the SFP discovery process.
 *
 * Starts the SFP discovery process after module load, checking for instantiated
 * SFP cages. If none are found, it triggers the discovery process. Once complete,
 * it cleans up memory and stops the timer.
 *
 * @param[in] timer A pointer to the timer used to trigger the discovery process.
 * @param[in] priv A private data pointer (not used in this function).
 *
 * @return void This function does not return any value.
 */
void sfpmgr_start_discovery (amxp_timer_t* timer, UNUSED void* priv) {
    amxc_var_t data;
    amxc_var_t ret;

    amxc_var_init(&data);
    amxc_var_init(&ret);

    amxc_var_set_type(&data, AMXC_VAR_ID_HTABLE);
    amxc_var_set_type(&ret, AMXC_VAR_ID_HTABLE);

    discover_cage();

    amxc_var_clean(&data);
    amxc_var_clean(&ret);
    amxp_timer_stop(timer);
    return;
}

/**
 * @brief Starts a timer for the SFP discovery process.
 *
 * Initializes and starts a timer to trigger the SFP discovery process after
 * a specified delay. Logs an error if the timer creation or start fails.
 *
 * @return int 0 on success, non-zero on failure.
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
 * @brief Starts the SFP diagnostics polling timer.
 *
 * Creates and starts a timer that periodically checks the presence of SFP modules.
 * Logs an error and exits with a failure status if the timer creation or start fails.
 *
 * @return int 0 on success, non-zero error code on failure.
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
 * @brief Initializes timers for diagpoll and discovery processes.
 *
 * Initializes the timers responsible for periodically checking the presence of SFP devices
 * and triggering the discovery process. Logs the reason for initialization.
 *
 * @param reason The reason for initializing the timers (for logging).
 *
 * @return int 0 on success, non-zero on failure.
 */
int sfpmgr_timer_init (UNUSED int reason) {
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
 * @brief Main function for managing SFP operations.
 *
 * Handles the start and stop operations of the SFP manager, initializing resources,
 * loading the ODL file, configuring the manager, and managing timers for SFP checks.
 * Starts or stops the SFP manager based on the provided reason.
 *
 * @param reason The action to perform: `START` or `STOP`.
 * @param dm A pointer to the data model used by the SFP manager.
 * @param parser A pointer to the parser for loading configuration.
 *
 * @return int 0 on success, error code on failure.
 */
int _sfpmgr_main(int reason,
                 amxd_dm_t* dm,
                 amxo_parser_t* parser) {
    int retval = -1;

    if((dm == NULL) || (parser == NULL)) {
        SAH_TRACEZ_ERROR(ME, "Arguments are NULL\n");
        goto exit;  /* Jump to exit label on failure */
    }

    switch(reason) {
    case AMXO_START:
        SAH_TRACEZ_INFO(ME, "START event received\n");
        sfp_set_dm_parser(dm, parser);
        retval = sfpmgr_timer_init(reason);
        if(retval != 0) {
            goto exit;     // Jump to exit label on failure
        }
        SAH_TRACEZ_INFO(ME, "Initialization completed: retval = %d\n", retval);
        break;
    case AMXO_STOP:
        discovery_stop();
        free_cage();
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

