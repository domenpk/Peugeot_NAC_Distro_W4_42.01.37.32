#!/usr/bin/env sh

if test "$INTERFACES" != ""; then 
  for I in $INTERFACES; do 
    IFCMD=${IFCMD}" -i "${I}" "
  done 
fi 
echo ${IFCMD}
