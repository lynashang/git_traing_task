#ifndef _FONT_MANAGER_H_
#define _FONT_MANAGER_H_

#include "font_manager.h"
#include "common.h"

typedef struct FontBitMap {
    Region tRegion;
    int iCurOriginX;
    int iCurOriginY;
    int iNextOriginX;
    int iNextOriginY;
    unsigned char *pucBuffer;
}FontBitMap, *PFontBitMap;


typedef struct FontOpr {
    char *name;
    int (*FontInit)(char *aFontname);
    int (*SetFontSize)(int iFontSize);
    int (*GetFontBitMap)(unsigned int dwCode, PFontBitMap ptFontBitMap);
    int (*GetStringRegionCar)(char *str, PRegionCartesian ptRegionCar);
    struct FontOpr *ptnext;
}FontOpr, *PFontOpr;


void FontSystemRegister(void);
void RegisterFont(PFontOpr ptFontOpr);
int SelectAndInitFont(char* aFontOprName, char* aFontFileName);
int  SetFontSize(int iFontSize);
int GetFontBitMap(unsigned int dwCode, PFontBitMap ptFontBitMap);
int GetStringRegionCar(char *str, PRegionCartesian ptRegionCar);
#endif