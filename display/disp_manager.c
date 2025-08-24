#include <stdio.h>
#include <string.h>
#include "disp_manager.h"
#include "font_manager.h"
#include "common.h"
#include "ui.h"

/* 管理底层的LCD、WEB */
/* 创建一个链表，开始时是空的 */
static PDispOpr g_DispDevs = NULL;
static PDispOpr g_DispDefault = NULL;
static DispBuff g_tDispBuff ; /* t表示结构体 */
static Region   g_tRegion;
static int line_width; /* 宽度占据多少个字节 */
static int pixel_width; /* 每个像素占据多少个字节 */

void DrawFontBitMap(PFontBitMap ptFontBitMap, unsigned int dwColor)
{
    int i, j, p, q;
	int x = ptFontBitMap->tRegion.iLeftUpX;
	int y = ptFontBitMap->tRegion.iLeftUpY;
    int x_max = x + ptFontBitMap->tRegion.iWidth;
    int y_max = y + ptFontBitMap->tRegion.iHeigh;
	int width = ptFontBitMap->tRegion.iWidth;
	unsigned char *buffer = ptFontBitMap->pucBuffer;

    for ( j = y, q = 0; j < y_max; j++, q++ )
    {
        for ( i = x, p = 0; i < x_max; i++, p++ )
        {
            if ( i < 0      || j < 0       ||
                i >= g_tDispBuff.iXres || j >= g_tDispBuff.iYres )
            continue;

            if (buffer[q * width + p])
	            PutPixel(i, j, dwColor);
        }
    }
	
}

void DrawRegion(PRegion ptRegion , unsigned int dwColor)
{
    int x = ptRegion->iLeftUpX;
    int y = ptRegion->iLeftUpY;
    int width = ptRegion->iWidth;
    int heigh = ptRegion->iHeigh;
    int i, j;

    for(j = y; j < heigh + y; j++)
        for(i = x; i < width + x; i++)
        {
            PutPixel(i, j, dwColor);
        }
}

int PutPixel(int x, int y, int dwColor)
{
	unsigned char *pen_8 = (unsigned char *)g_tDispBuff.buff + y * line_width + x * pixel_width;
	unsigned short *pen_16;	
	unsigned int *pen_32;	

	unsigned int red, green, blue;	

	pen_16 = (unsigned short *)pen_8;
	pen_32 = (unsigned int *)pen_8;

	switch (g_tDispBuff.iBpp)
	{
		case 8:
		{
			*pen_8 = dwColor;
			break;
		}
		case 16:
		{
			/* 565 */
			red   = (dwColor >> 16) & 0xff;
			green = (dwColor >> 8) & 0xff;
			blue  = (dwColor >> 0) & 0xff;
			dwColor = ((red >> 3) << 11) | ((green >> 2) << 5) | (blue >> 3);
			*pen_16 = dwColor;
			break;
		}
		case 32:
		{
			*pen_32 = dwColor;
			break;
		}
		default:
		{
			printf("can't surport %dbpp\n", g_tDispBuff.iBpp);
			break;
		}
	}

	return 0;
}

void DrawTextInRegionCentral(char *name, PRegion ptRegion, unsigned int dwColor)
{
	FontBitMap tFontBitMap;
	RegionCartesian tRegionCar;

	int iOriginX, iOriginY;
	int i = 0;
	int error;

	/* 计算字符串的外框 */
	GetStringRegionCar(name, &tRegionCar);

	/* 算出第一个字符的origin */
	iOriginX = ptRegion->iLeftUpX + (ptRegion->iWidth - tRegionCar.iWidth)/2 - tRegionCar.iLeftUpX;
	iOriginY = ptRegion->iLeftUpY + (ptRegion->iHeigh - tRegionCar.iHeigh)/2 + tRegionCar.iLeftUpY;


	/* 逐个绘制 */
	while (name[i])
	{
		/* get bitmap */
		tFontBitMap.iCurOriginX = iOriginX;
		tFontBitMap.iCurOriginY = iOriginY;
		error = GetFontBitMap(name[i], &tFontBitMap);
		if (error)
		{
			printf("SelectAndInitFont err\n");
			return;
		}

		/* draw on buffer */		
		DrawFontBitMap(&tFontBitMap, dwColor);		
		iOriginX = tFontBitMap.iNextOriginX;
		iOriginY = tFontBitMap.iNextOriginY;	
		i++;
	}
	
}

/* 把注册结构体放入链表 选择显示的设备 */
void RegisterDisplay(PDispOpr ptDispOpr)
{
    ptDispOpr->ptNext = g_DispDevs;
    g_DispDevs = ptDispOpr;
}

int SelectDefaultDisplay(char *name)
{
    PDispOpr pTmp = g_DispDevs;
    while(pTmp)
    {
        if(strcmp(pTmp->name, name) == 0){
            g_DispDefault = pTmp;
            return 0;
        }
        pTmp = pTmp->ptNext;
    }
    return -1;
}
 
 void DispClean(void)
 {
	g_DispDefault->GetBuffer(&g_tDispBuff);
	g_tRegion.iLeftUpX = 0;
	g_tRegion.iLeftUpY = 0;
	g_tRegion.iWidth = g_tDispBuff.iXres;
	g_tRegion.iHeigh = g_tDispBuff.iYres;
	DrawRegion(&g_tRegion , 0x000000);	
 }

 int InitDefaultDisplay(void)
 {
    int ret;

    ret = g_DispDefault->DeviceInit();
    if(ret){ /* 如果变量ret的值非零，则执行if语句中的代码块； */
        printf("DeviceInit err \n");
        return -1;
    }
    ret = g_DispDefault->GetBuffer(&g_tDispBuff);
    if(ret){
        printf("GetBuffer err \n");
        return -1;
    }

    line_width =g_tDispBuff.iXres * g_tDispBuff.iBpp /8;
    pixel_width = g_tDispBuff.iBpp / 8;

    return 0;
 }

PDispBuff GetDisplayBuffer(void)
{
	return &g_tDispBuff;
}
int FlushDisplayRegion(PRegion ptRegion, char *str)
//int FlushDisplayRegion(PRegion ptRegion, PDispBuff ptDispBuff)
{
	//printf("send message to net!\r\n");
	return 0;
    //return g_DispDefault->FbFlushRegion(ptRegion, ptDispBuff);
}

void DisplaySystemRegister(void) 
{
    extern void FramebufferRegister(void);
    FramebufferRegister();
}
