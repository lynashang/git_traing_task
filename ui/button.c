#include "ui.h"
#include "disp_manager.h"
#include <unistd.h>
#include <stdio.h> 

static int DefaultOnDraw(struct Button *ptButton, PDispBuff ptDispBuff)
{

    /* 绘制底色 */
    DrawRegion(&ptButton->tRegion, BUTTON_DEFAULT_COLOR);

    /* 居中显示文字 */
    //SetFontSize(ptButton->iFontSize);
    DrawTextInRegionCentral(ptButton->name, &ptButton->tRegion, BUTTON_TEXT_COLOR); 

    /* flush to lcd/web */
    FlushDisplayRegion(&ptButton->tRegion, ptDispBuff);

    return 0;
}

static int DefaultOnPressed(struct Button *ptButton, PDispBuff ptDispBuff, PInputEvent ptInputEvent)
{
    unsigned int dwColor = BUTTON_DEFAULT_COLOR;
 
    ptButton->status = !ptButton->status;
    if(ptButton->status)
    {        
        dwColor = BUTTON_PRESSED_COLOR;
        /* flush to lcd/web */    /* 绘制底色 */
        DrawRegion(&ptButton->tRegion, dwColor);

        /* 居中显示文字 */
        DrawTextInRegionCentral(ptButton->name, &ptButton->tRegion, BUTTON_TEXT_COLOR); 
        
        /* flush to lcd/web */
        FlushDisplayRegion(&ptButton->tRegion, ptDispBuff);
    }
    else if (ptButton->status == 0)
    {

    /* flush to lcd/web */    /* 绘制底色 */
        DrawRegion(&ptButton->tRegion, dwColor);

        /* 居中显示文字 */
        DrawTextInRegionCentral(ptButton->name, &ptButton->tRegion, BUTTON_TEXT_COLOR); 

        /* flush to lcd/web */
        FlushDisplayRegion(&ptButton->tRegion, ptDispBuff);
    }

    return 0;
}


void InitButton(char *name, PButton ptButton, PRegion ptRegion, ONDRAW_FUNC OnDraw, ONPRESSED_FUNC Onpressed)
{
    ptButton->status = 0;
    ptButton->name = name;
    if(ptRegion)
    {
         ptButton->tRegion = *ptRegion;
    }

    ptButton->OnDraw = OnDraw ? OnDraw : DefaultOnDraw;
    ptButton->OnPressed = Onpressed ? Onpressed : DefaultOnPressed;
    
}