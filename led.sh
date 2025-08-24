#!/bin/sh
status=$1
if [ "$status" = "ok" ]
then
echo "led has been tested, it is ok"
cd /lib/modules/4.1.15/
insmod gpioled.ko
./gpioledApp /dev/gpioled 0
fi

if [ "$status" = "err" ]
then
echo "led has been tested, it is close"
cd /lib/modules/4.1.15/
./gpioledApp /dev/gpioled 1
rmmod gpioled.ko
fi