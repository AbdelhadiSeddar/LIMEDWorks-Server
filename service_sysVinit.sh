#!/bin/sh

#### BEGIN INIT INFO  
## Short-Description: (LWAS) LIMEDWorks API Server By Seddar Abdelhadi
#### END INIT INFO

_VAR_TEMP=/var/tmp/LWAS/
_BIN_PATH=/usr/bin/
_BIN=LWAS

start() {
        $_HOME$_BIN.run &
        ### Create the lock file ###
        /bin/touch /var/lock/$_BIN
}
stop() {
        pkill $_BIN &
        /bin/rm /var/lock/$_BIN
        echo "$BIN Terminated"
}
status() {
	if [ -f "/var/lock/$_BIN" ]; then
		if /bin/pgrep -x $_BIN >/dev/null
		then
		    echo -n $_BIN "Running\n"
		    if [ -f $_VAR_TEMP$_BIN.log ]; then
			    /bin/cat $_VAR_TEMP$_BIN.log
		    fi;
		else
		    echo -n $_BIN "Crashed\n"
		fi;
	else
		echo -n $_BIN "Stopped\n"
	fi;
}
case "$1" in
  start)
        start
        ;;
  stop)
        stop
        ;;
  status)
        status
        ;;
  restart|reload)
        stop
        sleep 1;
        start
        ;;
  *)
        echo $"Usage: $0 {start|stop|restart|reload|status}"
        exit 1
esac


exit 0
