#!/bin/sh
status=$1
if [ "$status" = "ok" ]
then
echo "icm20608 has been tested, it is ok"
fi

if [ "$status" = "err" ]
then
echo "icm20608 has been tested, it is close"
fi