#ifndef _INPUT_MANAGER_H_
#define _INPUT_MANAGER_H_

#define INPUT_TYPE_TOUCH 1
#define INPUT_TYPE_NET 2
#define INPUT_TYPE_KEY 3

#include <tslib.h>
#include <sys/time.h>

typedef struct InputEvent {
    struct timeval tTime;
    int iType;
    int iX;
    int iY;
    int iPressure; /* 输入事件来自于屏幕触摸 */
    char str[1024]; /* 输入时间来自于网络 */
    int keyvalue;

}InputEvent, *PInputEvent;

typedef struct InputDevice {
    char *name;
    int (*GetInputEvent)(PInputEvent ptInputEvent);
    int (*DeviceInit)(void);
    int (*DeviceExit)(void);
    struct InputDevice *ptnext;
}InputDevice, *PInputDevice;

void RegisterInputDevice(PInputDevice ptInputDev);
void InputSystemRegister(void);
void InputDeviceInit(void);
int GetInputEvent(PInputEvent ptInputEvent);

#endif