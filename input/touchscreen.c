#include <input_manager.h>
#include <tslib.h>
#include <stdio.h>

#ifndef NULL
#define NULL ((void *)0)
#endif

static struct tsdev *g_ts;

static int Touchscreen_GetInputEvent(PInputEvent ptInputEvent){
    struct ts_sample samp;
    int ret;
    printf("Touchscreen_start\n");
    ret = ts_read(g_ts, &samp, 1);

    if(ret != 1){
        printf("ts_read failed\n");
        return -1;
    }
    
    ptInputEvent->iType       = INPUT_TYPE_TOUCH;
    ptInputEvent->iX         = samp.x;
    ptInputEvent->iY         = samp.y;
    ptInputEvent->iPressure  = samp.pressure;
    ptInputEvent->tTime      = samp.tv;

    return 0;
}

static int Touchscreen_DeviceInit(void){

    g_ts = ts_setup(NULL, 0);
    if(!g_ts)
    {
        printf("ts_setup failed\n");
        return -1;
    }
    return 0;
}

static int Touchscreen_DeviceExit(void){

    ts_close(g_ts);
    return 0;
}

static InputDevice g_tTouchscreenDev = {
    .name = "Touchscreen",
    .GetInputEvent = Touchscreen_GetInputEvent,
    .DeviceInit = Touchscreen_DeviceInit,
    .DeviceExit = Touchscreen_DeviceExit,
};

void Touchscreen_Register(void) {
    RegisterInputDevice(&g_tTouchscreenDev);
}


#if 0

int main(int argc, char ** argv){
    
    InputEvent event;
    int ret;

    g_tTouchscreenDev.DeviceInit();
    while(1){
        ret = g_tTouchscreenDev.GetInputEvent(&event);
        if(ret){
            printf("GetInputEvent failed\n");
            return -1;
        }
        printf("x = %d, y = %d, pressure = %d\n", event.iX, event.iY, event.iPressure);
    }
    return 0;
}
#endif
