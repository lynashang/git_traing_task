#ifndef  _DISP_MANAGER_H
#define  _DISP_MANAGER_H

#include "font_manager.h"
#include "common.h"

typedef struct DispBuff {
    int iXres;
    int iYres;
    int iBpp;
    char *buff;
}DispBuff, *PDispBuff;

typedef struct DispOpr {
    char *name;
    int (*DeviceInit)(void);
    int (*DeviceExit)(void);
    int (*GetBuffer)(PDispBuff ptDispBuff);
    int (*FbFlushRegion)(PRegion ptRegion, PDispBuff ptDispBuff);
    struct DispOpr *ptNext;
}DispOpr, *PDispOpr;

void RegisterDisplay(PDispOpr ptDispOpr);
void DisplaySystemRegister(void);
int SelectDefaultDisplay(char *name);
int InitDefaultDisplay(void);
int PutPixel(int x, int y, int dwcolor);
//int FlushDisplayRegion(PRegion ptRegion, PDispBuff ptDispBuff);
int FlushDisplayRegion(PRegion ptRegion, char *str);

PDispBuff GetDisplayBuffer(void);
void FramebufferRegister(void);
void DrawFontBitMap(PFontBitMap ptFontBitMap, unsigned int dwColor);
void DrawRegion(PRegion ptRegion , unsigned int dwColor);
void DrawTextInRegionCentral(char *name, PRegion ptRegion, unsigned int dwColor);
void DispClean(void);

int net_senddata(char *str_send);
int net_init();
#endif