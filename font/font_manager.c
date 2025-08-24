#include "font_manager.h"
#include <string.h>

static PFontOpr g_ptDefaultFontOpr = NULL;
static PFontOpr g_ptPFonts = NULL;

void RegisterFont(PFontOpr ptFontOpr)
{
    ptFontOpr->ptnext = g_ptPFonts;
    g_ptPFonts = ptFontOpr;
}

void FontSystemRegister(void)
{
    extern void FreetypeRegister(void);
    FreetypeRegister();
}

int SelectAndInitFont(char* aFontOprName, char* aFontFileName)
{
    PFontOpr ptTmp = g_ptPFonts;
    while(ptTmp)
    {
        if(strcmp(ptTmp->name, aFontOprName) == 0)
        {         
            break;
        ptTmp = ptTmp->ptnext;
        }
    }
    if(!ptTmp){       
        return -1;
    }

    g_ptDefaultFontOpr = ptTmp;
    return ptTmp->FontInit(aFontFileName);
}

int  SetFontSize(int iFontSize)
{
    return g_ptDefaultFontOpr->SetFontSize(iFontSize);
}  

int GetFontBitMap(unsigned int dwCode, PFontBitMap ptFontBitMap)
{
    return g_ptDefaultFontOpr->GetFontBitMap(dwCode, ptFontBitMap);
}

int GetStringRegionCar(char *str, PRegionCartesian ptRegionCar)
{
	return g_ptDefaultFontOpr->GetStringRegionCar(str, ptRegionCar);
}
