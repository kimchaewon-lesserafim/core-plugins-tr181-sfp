#!/bin/sh

. /usr/lib/amx/scripts/amx_init_functions.sh

name="tr181-sfp"
datamodel_root="SFPs"

case $1 in
    boot)
        /bin/sh /lib/sfp/populate_cage.sh
        process_boot ${name} -D
        ;;
    start)
        /bin/sh /lib/sfp/populate_cage.sh
        process_start ${name} -D
        ;;
    stop)
        process_stop ${name}
        ;;
    shutdown)
        process_shutdown ${name}
        ;;
    restart)
        $0 stop
        $0 start
        ;;
    debuginfo)
        process_debug_info ${datamodel_root}
        ;;
    *)
        echo "Usage : $0 [start|boot|stop|shutdown|debuginfo|restart]"
        ;;
esac

