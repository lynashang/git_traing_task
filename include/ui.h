#ifndef _UI_H
#define _UI_H

#include "common.h"
#include "disp_manager.h"
#include "input_manager.h"
#include <semaphore.h>

#define BUTTON_DEFAULT_COLOR 0xff0000 //红色
#define BUTTON_PRESSED_COLOR 0x00ff00 //绿色
#define BUTTON_PERCENT_COLOR 0x0000ff //蓝色
#define BUTTON_TEXT_COLOR 0x000000    //黑色

struct Button;
struct MessageBox; 

typedef int (*ONDRAW_FUNC)(struct Button *ptButton, PDispBuff ptDispBuff);
typedef int (*ONPRESSED_FUNC)(struct Button *ptButton, PDispBuff ptDispBuff, PInputEvent ptInputEvent);

typedef int (*ONDRAW_FUNC_MSG)(struct MessageBox *ptMessageBox, PDispBuff ptDispBuff);
typedef int (*ONPRESSED_FUNC_MSG)(struct MessageBox *ptMessageBox, PDispBuff ptDispBuff, PInputEvent ptInputEvent);

typedef struct Button {
    char *name;
    int status;  /* 状态值 初始为0*/
    unsigned short value;
    int iFontSize;
    Region tRegion;
    ONDRAW_FUNC OnDraw;
    ONPRESSED_FUNC OnPressed;
} Button, *PButton;

typedef struct MessageBox {
    char *name;
    int line;
    int status; 
    int iFontSize;
    Region tRegion;
    ONDRAW_FUNC_MSG OnDraw_msg;
    ONPRESSED_FUNC_MSG Onpressed_msg;
} MessageBox, *PMessageBox;

void InitButton(char *name, PButton ptButton, PRegion ptRegion, ONDRAW_FUNC OnDraw, ONPRESSED_FUNC Onpressed);
void InitMessageBox(char *name, PMessageBox ptMessageBox, PRegion ptRegion, ONDRAW_FUNC_MSG OnDraw_msg, ONPRESSED_FUNC_MSG Onpressed_msg);
#endif