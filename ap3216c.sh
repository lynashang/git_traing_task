#!/bin/sh
status=$1
if [ "$status" = "ok" ]
then
echo "ap3216c has been tested, it is ok"
fi

if [ "$status" = "err" ]
then
echo "ap3216c has been tested, it is close"
fi