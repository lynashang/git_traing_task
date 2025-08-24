#include "stdio.h"
#include "unistd.h"
#include "sys/types.h"
#include "sys/stat.h"
#include "fcntl.h"
#include "stdlib.h"
#include "string.h"
#include "linux/input.h"
#define KEY0VALUE 0XF0
#define INVAKEY 0X00
/*
 * @description		: main主程序
 * @param - argc 	: argv数组元素个数
 * @param - argv 	: 具体参数
 * @return 			: 0 成功;其他 失败
 */
static struct input_event inputevent;

int main(int argc, char *argv[])
{
	int fd, ret;
	unsigned char value;
	char *filename;

	if(argc != 2){
		printf("Error Usage!\r\n");
		return -1;
	}

	filename = argv[1];

	/* 打开led驱动 */
	fd = open(filename, O_RDWR);
	if(fd < 0){
		printf("file %s open failed!\r\n", argv[1]);
		return -1;
	}

	while(1){
		ret = read(fd, &inputevent, sizeof(inputevent));
		if(ret > 0){ /* 读取成功 */
			switch(inputevent.type) {
				case EV_KEY:   
					if(inputevent.code < BTN_MISC){
						printf("button %d %s\r\n", inputevent.code, inputevent.value ? "perss":"release");
					}else{
						printf("button %d %s\r\n", inputevent.code, inputevent.value?"perss":"release");
					}				        
                    break;
				case EV_SYN:
					printf("EV_SYN事件\r\n"); 
					break;
				case EV_REL:
					break;
				case EV_ABS:
					break;
                default:
                    break;
			}
		}else{
			printf("read failed!\r\n");
		}
	}

	ret = close(fd); /* 关闭文件 */

	return 0;
}
