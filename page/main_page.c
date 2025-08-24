#include "page_manager.h"
#include "disp_manager.h"
#include "input_manager.h"
#include "config.h"
#include "stdio.h"
#include "ui.h"

#include <math.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>

#include "common.h"
#define KEYPRESS "key1"
#define KEYNUM 5

static Button g_tButtons[ITEMCFG_MAX_NUM];  /* 向main函数传递所有按钮的位置状态信息 */
static int g_tButtonCnt;
PMessageBox g_pMessageBox;
MessageBox g_tMessageBox;

static int GetFontSizeForAllButton(void)
{
	int i;
	int max_len = -1;
	int max_index = 0;
	int len;
	RegionCartesian tRegionCar;
	float k, kx, ky;
	
	/* 1. 找出name最长的Button */
	for (i = 0; i < g_tButtonCnt; i++)
	{
		len = strlen(g_tButtons[i].name);
		if (len > max_len)
		{
			max_len = len;
			max_index = i;
		}
	}

	/* 2. 以font_size =100, 算出它的外框 */
	SetFontSize(30);
	GetStringRegionCar(g_tButtons[max_index].name, &tRegionCar);

	/* 3. 把文字的外框缩放为Button的外框 */
	kx = (float)g_tButtons[max_index].tRegion.iWidth / tRegionCar.iWidth;
	ky = (float)g_tButtons[max_index].tRegion.iHeigh / tRegionCar.iHeigh;

	if (kx < ky)
		k = kx;
	else
		k = ky;

	//printf("font size = %d\n", (int)(k*100));
	/* 4. 反算出font size, 只取0.80, 避免文字过于接近边界 */
	return k * 100 * 0.8;
}

static int MainPageOnPressed(struct Button *ptButton, PDispBuff ptDispBuff, PInputEvent ptInputEvent)
{
    unsigned int dwColor = BUTTON_DEFAULT_COLOR;
    char name[100];
    char net_status[100];
    char *strButton;

	char *command_status[3] = {"err", "ok", "percent"};
	int command_status_index = 0;
	char command[1000];
	PItemCfg ptItemCfg;
    int ButtonPressIndex = 0;

    strButton = ptButton->name;

    /* 1、对于触摸屏事件 */
    if((ptInputEvent->iType == INPUT_TYPE_TOUCH) && (ptInputEvent->iPressure))
    {
        /* 1.1 分辨能否被点击 */
        if(GetItemCfgByName(ptButton->name)->bCanBeTouch == 0)
            return -1;          
               
        ButtonPressIndex = GetItemCfgByName(ptButton->name)->index;
        g_tButtons[ButtonPressIndex].status = !g_tButtons[ButtonPressIndex].status;

        /* 1.2 修改颜色 */
        //ptButton->status = !ptButton->status;
        if(g_tButtons[ButtonPressIndex].status)
        {
            dwColor = BUTTON_PRESSED_COLOR;           
            command_status_index = 1;         
        }
    }
 
    else if(ptInputEvent->iType == INPUT_TYPE_NET)
    {
        /*2、对于网络事件 */
        /* 根据传入的字符串修改颜色：wifi ok，wifi error */
        sscanf(ptInputEvent->str, "%s %s",name, net_status);
        strcpy(strButton, name);  // 复制内容
        ButtonPressIndex = GetItemCfgByName(strButton)->index;

        if(strcmp(net_status, "ok") == 0)
        {
            command_status_index = 1;            
            g_tButtons[ButtonPressIndex].status  = 1;
            printf("ok %d", g_tButtons[ButtonPressIndex].status);
            dwColor = BUTTON_PRESSED_COLOR;            
        }
        else if (strcmp(net_status, "err") == 0)
        {
            command_status_index = 0;
            g_tButtons[ButtonPressIndex].status  = 0;
            printf("err %d", g_tButtons[ButtonPressIndex].status);
            dwColor = BUTTON_DEFAULT_COLOR;            
        }
        else if (net_status[0] >'0'  && net_status[0] <='7')
        {
           g_tButtons[ButtonPressIndex].status = 2;
           command_status_index = 2;
           printf("num %d", g_tButtons[ButtonPressIndex].status);
           dwColor = BUTTON_PERCENT_COLOR;           
        } else 
        {
            return -1;
        }
    }    
    else if( (ptInputEvent->iType == INPUT_TYPE_KEY) && (ptInputEvent->keyvalue))
    {
        ButtonPressIndex = KEYNUM;
        g_tButtons[KEYNUM].status = !g_tButtons[KEYNUM].status;

        /* 1.2 修改颜色 */
        //ptButton->status = !ptButton->status;
        if(g_tButtons[KEYNUM].status)
        {
            dwColor = BUTTON_PRESSED_COLOR;           
            command_status_index = 1;         
        }
    }
    else
    {
        return -1;
    }

  
    handle_button_press(strButton, g_tButtons, net_status, ButtonPressIndex, dwColor);        
    
    /* flush to lcd/web */
    //FlushDisplayRegion(&ptButton->tRegion, ptDispBuff);
    
	/* 执行command */
    if(strcmp(strButton,"burn")==0) /* 如果是网络burn按键 显示蓝色和亮度数字 调节屏幕亮度 */
    {
        ptItemCfg = GetItemCfgByName(strButton);
        if (ptItemCfg->command[0] != '\0')  /* 存在commond程序 */
        {
            sprintf(command, "%s %d", ptItemCfg->command, (net_status[0] - '0'));
            system(command);
        }
 
    } else {
        ptItemCfg = GetItemCfgByName(strButton);
        if (ptItemCfg->command[0] != '\0')  
        {
            sprintf(command, "%s %s", ptItemCfg->command, command_status[command_status_index]);
            system(command);
        }
    }

    return 0;
}



static void GenerateMessage(void)
{
    PDispBuff pDispBuff;

    pDispBuff = GetDisplayBuffer();

    /* 显示message的标题 */
    g_pMessageBox = &g_tMessageBox;   
	g_pMessageBox->tRegion.iLeftUpX = 0;
	g_pMessageBox->tRegion.iLeftUpY = 300;
	g_pMessageBox->tRegion.iWidth = WIDTH;
	g_pMessageBox->tRegion.iHeigh = HEIGHT/6;
    InitMessageBox("error message", g_pMessageBox, NULL, NULL, NULL);

    /* OnDraw */
    g_tMessageBox.iFontSize = 10;
    g_tMessageBox.OnDraw_msg(&g_tMessageBox, pDispBuff);

    /* 显示message的内容 */
	g_pMessageBox->tRegion.iLeftUpX = 0;
	g_pMessageBox->tRegion.iLeftUpY = 300 + HEIGHT/6 + Y_GAP;
	g_pMessageBox->tRegion.iWidth = WIDTH;
	g_pMessageBox->tRegion.iHeigh = HEIGHT/6 * 5-Y_GAP;
    InitMessageBox("", g_pMessageBox, NULL, NULL, NULL);

    /* OnDraw */
    g_tMessageBox.iFontSize = 10;
    g_tMessageBox.OnDraw_msg(&g_tMessageBox, pDispBuff);

}

void scroll_display(MessageBox *pMessageBox) 
{
//    GenerateMessage();
    *pMessageBox = g_tMessageBox;

}

static void GenerateButtons(void)
{
    int width, height;
    int n_per_line;
    int n;
    PDispBuff pDispBuff;
    int xres, yres;
    int start_x, start_y;
    int pre_start_x, pre_start_y;
    int rows, row;
    int col;
    PButton pButton;
    int i = 0;
	int iFontSize;

    /* 算出单个按钮的width/heigth */
    n = GetItemCfgCount();
    g_tButtonCnt = n;

    pDispBuff = GetDisplayBuffer();
    /* 设置县显示区域为600*300 */
    xres = 600;
    yres = 300;  
    /* 显示区域为整个屏幕 */
 //   xres = (pDispBuff->iXres);
 //   yres = (pDispBuff->iYres); 

    width = sqrt(1.0/0.618 * xres *yres /n);
    n_per_line = xres / width + 1;
    width  = xres / n_per_line;
    //height = 0.618 * width;
    height = width;
    printf("xres = %d, yres = %d width = %d height = %d\n", xres, yres, width, height);
    /* 居中显示：计算每个按钮的region */
    start_x = (xres - width * n_per_line) / 2;
    rows = n / n_per_line;
    if ( rows * n_per_line < n) /* 行数不是为整数 */
        rows ++;
    
    start_y = (yres - height * rows) / 2;


    /* 计算每个按钮的region */
    for (row = 0; (row < rows) && (i < n); row++) 
    {
        pre_start_y = start_y + row * height;
        pre_start_x = start_x - width;
 
        for( col = 0; (col < n_per_line) && (i < n); col++ )
        {

            pButton = &g_tButtons[i];
            pButton->tRegion.iLeftUpX = pre_start_x + width;
            pButton->tRegion.iLeftUpY = pre_start_y;
            
          
            pButton->tRegion.iWidth = width - X_GAP ;
            pButton->tRegion.iHeigh = height - Y_GAP;
            pre_start_x = pButton->tRegion.iLeftUpX;

            /* InitButton */
            InitButton(GetItemCfgByIndex(i)->name, pButton, NULL, NULL, MainPageOnPressed);

            i++;
        }
    }

	iFontSize = GetFontSizeForAllButton();

    /* OnDraw */
    for (i = 0; i < n; i++) {
        g_tButtons[i].iFontSize = iFontSize;
        g_tButtons[i].OnDraw(&g_tButtons[i], pDispBuff);
    }



}
static int isTouchPointRegion(int iX, int iY, PRegion ptRegion)
{
    if(iX < ptRegion->iLeftUpX || iX >= ptRegion->iLeftUpX + ptRegion->iWidth)
        return 0;
    if(iY < ptRegion->iLeftUpY || iY >= ptRegion->iLeftUpY + ptRegion->iHeigh)
        return 0;

    return 1;
}

static PButton GetButtonByName(char *name)
{
    int i =0;
    for(i = 0; i< g_tButtonCnt; i++)
    {
        if(strcmp(name, g_tButtons[i].name) == 0)
            return &g_tButtons[i];
    }
    return NULL;
}

static PButton GetButtonByInputEvent(PInputEvent ptInputEvent)
{
    int i;
    char name[100];
     
    if(ptInputEvent->iType == INPUT_TYPE_TOUCH)
    {
        for(i = 0; i< g_tButtonCnt; i++)
        {
            if(isTouchPointRegion(ptInputEvent->iX, ptInputEvent->iY,  &g_tButtons[i].tRegion))
                return &g_tButtons[i];
        }
    }
    else if(ptInputEvent->iType == INPUT_TYPE_NET)
    {
        sscanf(ptInputEvent->str, "%s", name);
        return GetButtonByName(name);
    }
    else if(ptInputEvent->iType == INPUT_TYPE_KEY)
    {
        strcpy(ptInputEvent->str, KEYPRESS);        
        printf("KEY Presses %s\n", ptInputEvent->str);
        return GetButtonByName(ptInputEvent->str);
    }
    else
        return NULL;
    
    return NULL;
 
}

static void MainPageRun(void *pParams)
{
    int error;
    InputEvent tInputEvent;
    PButton ptButton;
    PDispBuff ptDispBuff = GetDisplayBuffer();

    /* 读取配置文件 */
    error = ParseConfigFile();
    if(error)
        return ;

    /* 根据配置文件生成按钮、界面 */
    GenerateButtons();
    GenerateMessage();

    while(1)
    {
        /* 读取输入事件 */
        printf("waiting for input event\r\n");
        error = GetInputEvent(&tInputEvent);

        if (error)
            continue;

        /* 根据输入事件找到按钮 */
        ptButton = GetButtonByInputEvent(&tInputEvent);
        if (!ptButton)        
            continue;

        /* 调用按钮的ONPress的函数 */
        ptButton->OnPressed(ptButton, ptDispBuff, &tInputEvent);

    }


}

static PageAction g_tMainPage = {
    .name = "main",
    .Run = MainPageRun,
};

void MainPageRegister(void)
{
    PageRegister(&g_tMainPage);
}