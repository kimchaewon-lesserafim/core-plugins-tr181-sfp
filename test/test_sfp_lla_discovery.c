#include <stdlib.h>         // Standard library functions: memory allocation, process control, conversions, etc.
#include <stdarg.h>         // Variable argument handling for functions.
#include <stddef.h>         // Common macro definitions like NULL, offsetof, etc.
#include <string.h>         // String handling functions.
#include <unistd.h>         // POSIX operating system API, including sleep, fork, and file operations.
#include <setjmp.h>         // Functions for non-local jumps (long jumps) for exception handling.
#include <cmocka.h>         // CMocka unit testing framework.
#include <amxc/amxc_macros.h> // AMX (possibly a specific module) macro definitions.
#include <amxc/amxc.h>      // AMX core functionality.
#include <amxp/amxp.h>      // AMX protocol-related functionality.
#include <amxd/amxd_dm.h>   // AMX data model definitions and functions.
#include <amxd/amxd_object.h> // AMX data model object handling functions.
#include <amxb/amxb.h>      // AMX base definitions and functions.
#include <amxo/amxo.h>      // AMX object-related definitions and functions.
#include "test_sfp_llapi_discovery.h"

int test_return_max_sfp_cage(){
        return 5; // hardcoded sfp instances
}
