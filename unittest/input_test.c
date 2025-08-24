#include <sys/mman.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <linux/fb.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>

#include "disp_manager.h"
#include "input_manager.h"

int main(int argc, char **argv)
{
	int ret;
	InputEvent event;

	InputInit();
	InputDeviceInit();

	while(1){
		ret = GetInputEvent(&event);
		if(ret){
			printf("GetInputEvent error\n");
            return -1;
		}
		else
		{
			if(event.iType == INPUT_TYPE_TOUCH){
				printf("TYPE = %d, x = %d, y = %d, pressure = %d\n", event.iType, event.iX, event.iY, event.iPressure);
			}
			else if(event.iType == INPUT_TYPE_NET){
                printf("TYPE = %d, str = %s\n", event.iType, event.str);
            }
		}
	}
	return 0;	
}
