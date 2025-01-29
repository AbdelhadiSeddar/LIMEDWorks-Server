#!/bin/sh

_NAME="LIMEDWorks API Server By Abdelhadi Seddar"
_ACRONYM=LWAS

if [ -d "/run/systemd/system" ]
then 
  echo "Detected Systemd"
  cp service_systemd.service /lib/systemd/system/$_ACRONYM.service
  chmod +x /lib/systemd/system/$_ACRONYM.service
  $(which systemctl) daemon-reload
else
  echo "Detected System V init"
  if [ -f "/var/lock/SRBNP" ]
  then
    /etc/init.d/SRBNP stop 
    sleep 1
  fi
  $(which cp) service_systemVinit.sh /etc/init.d/$_ACRONYM;
  $(which service) SRBNP start ;
fi
