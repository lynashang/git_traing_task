#!/bin/sh
status=$1
if [ "$status" = "ok" ]
then
echo "RS232 has been tested, it is ok"
fi

if [ "$status" = "err" ]
then
echo "RS232 has been tested, it is close"
fi