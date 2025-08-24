#include <input_manager.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include "linux/input.h"

#ifndef NULL
#define NULL ((void *)0)
#endif

static struct input_event inputevent;
int fd;

static int Key_GetInputEvent(PInputEvent ptInputEvent){

    int ret = 0;
    ret = read(fd, &inputevent, sizeof(inputevent));
    if(ret <= 0){
        printf("keyinput failed\n");
        return -1;
    }
    
    ptInputEvent->iType       = INPUT_TYPE_KEY;
    ptInputEvent->keyvalue    = inputevent.value;

    return 0;
}

static int Key_DeviceInit(void){

    char *filename = "/dev/input/event2";

    fd = open(filename, O_RDWR);
    if(fd < 0){
		printf("file /dev/input/event2 open failed!\r\n");
		return -1;
	}

    return 0;
}

static int Key_DeviceExit(void){

    close(fd);
    return 0;
}

static InputDevice g_tKeyDev = {
    .name = "Key",
    .GetInputEvent = Key_GetInputEvent,
    .DeviceInit = Key_DeviceInit,
    .DeviceExit =Key_DeviceExit,
};

void Keyinput_Register(void) {
    RegisterInputDevice(&g_tKeyDev);
}
