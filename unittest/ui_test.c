#include <sys/mman.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <linux/fb.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>

#include <stdlib.h>

#include "disp_manager.h"
#include "font_manager.h"
#include "ui.h"
#include "ziku.h"

void lcd_put_ascii(int x, int y, unsigned char c)
{
	unsigned char *dots = (unsigned char *)&fontdata_8x16[c*16];
	int i, b;
	unsigned char byte;

	for (i = 0; i < 16; i++)
	{
		byte = dots[i];
		for (b = 7; b >= 0; b--)
		{
			if (byte & (1<<b))
			{
				/* show */
				PutPixel(x+7-b, y+i, 0xff0000); /* 白 */
			}
			else
			{
				/* hide */
				PutPixel(x+7-b, y+i, 0); /* 黑 */
			}
		}
	}
}

int main(int argc, char **argv)
{
    PDispBuff ptBuffer;
	int error;
//	FontBitMap tFontBitMap;
    Button tButton;
    Region tRegion;

	if(argc != 2){
		printf("Usage: %s <fontfile> \n", argv[0]);
        return -1;
	}

    DisplayInit();

    SelectDefaultDisplay("fb");

    InitDefaultDisplay();

	ptBuffer = GetDisplayBuffer();

	FontsRegister();

	error = SelectAndInitFont("freetype", argv[1]);
	if(error)
	{
		printf("SelectAndInitFont Failed \n" );
		return -1;
	}


	tRegion.iLeftUpX = 200;
	tRegion.iLeftUpY = 200;
	tRegion.iWidth   = 300;
	tRegion.iHeigh   = 100;

    InitButton("test", &tButton, &tRegion, NULL, NULL);
    tButton.OnDraw(&tButton, ptBuffer);

    while(1)
    {        
		lcd_put_ascii(100, 100, 'A'); /*在屏幕中间显示8*16的字母A*/
        tButton.OnPressed(&tButton, ptBuffer, NULL);
		lcd_put_ascii(100, 100, 'B'); /*在屏幕中间显示8*16的字母A*/
		sleep(1);
    }

	return 0;

}

