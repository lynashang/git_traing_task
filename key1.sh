#!/bin/sh

PROGRAM="./test ./simsun.ttc"

restart_program() {
    echo "Restarting the program..."
    exec $PROGRAM
}

# 启动程序
$PROGRAM &

# 获取程序PID
PROGRAM_PID=$!

status=$1
if [ "$status" = "ok" ]
then
    # 终止当前程序
    kill $PROGRAM_PID

    # 重新启动程序
    restart_program

fi
