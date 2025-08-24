#include "ui.h"
#include "disp_manager.h"
#include <unistd.h>
#include <stdio.h> 

static int DefaultOnDraw(struct MessageBox *ptMessageBox, PDispBuff ptDispBuff)
{

    /* 绘制底色 */
    DrawRegion(&ptMessageBox->tRegion, BUTTON_DEFAULT_COLOR);

    /* 居中显示文字 */
//    DrawTextInRegionCentral(ptMessageBox->name, &ptMessageBox->tRegion, BUTTON_TEXT_COLOR); 

    /* flush to lcd/web */
    FlushDisplayRegion(&ptMessageBox->tRegion, ptDispBuff);
  
    return 0;
}

static int DefaultOnPressed(struct MessageBox *ptMessageBox, PDispBuff ptDispBuff, PInputEvent ptInputEvent)
{
    unsigned int dwColor = BUTTON_DEFAULT_COLOR;
 
 //   ptMessageBox->status = !ptMessageBox->status;
    if(ptMessageBox->status)
    {        
        dwColor = BUTTON_PRESSED_COLOR;
        /* flush to lcd/web */    /* 绘制底色 */
        DrawRegion(&ptMessageBox->tRegion, dwColor);

        /* 居中显示文字 */
        DrawTextInRegionCentral(ptMessageBox->name, &ptMessageBox->tRegion, BUTTON_TEXT_COLOR); 
        
        /* flush to lcd/web */
        FlushDisplayRegion(&ptMessageBox->tRegion, ptDispBuff);
    }
    else if (ptMessageBox->status == 0)
    {

    /* flush to lcd/web */    /* 绘制底色 */
        DrawRegion(&ptMessageBox->tRegion, dwColor);

        /* 居中显示文字 */
        DrawTextInRegionCentral(ptMessageBox->name, &ptMessageBox->tRegion, BUTTON_TEXT_COLOR); 

        /* flush to lcd/web */
        FlushDisplayRegion(&ptMessageBox->tRegion, ptDispBuff);
    }

    return 0;
}

void InitMessageBox(char *name, PMessageBox ptMessageBox, PRegion ptRegion, ONDRAW_FUNC_MSG OnDraw_msg, ONPRESSED_FUNC_MSG Onpressed_msg)
{
    ptMessageBox->status = 1;
    ptMessageBox->line = 1;
    ptMessageBox->name = name;
    if(ptRegion)
    {
        ptMessageBox->tRegion = *ptRegion;
    }

    ptMessageBox->OnDraw_msg =  OnDraw_msg ? OnDraw_msg : DefaultOnDraw;
    ptMessageBox->Onpressed_msg = Onpressed_msg ? Onpressed_msg : DefaultOnPressed;
    
}