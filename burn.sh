#!/bin/bash

status=$1

# 检查 status 是否为 "err"
if [ "$status" = "err" ]; then
    echo "burn has been tested, it is close"
elif [[ "$status" =~ ^[1-7]$ ]]; then
    cd /sys/devices/platform/backlight/backlight/backlight || exit
    echo $status > brightness
    echo "burn has been tested, brightness = $status"
else
    echo "Invalid status: $status"
fi