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
#include <pthread.h>
#include <termios.h>
#include <time.h>
#include <stddef.h>
#include <semaphore.h>
#include <syslog.h>

#include "disp_manager.h"
#include "font_manager.h"
#include "input_manager.h"
#include "page_manager.h"
#include "config.h"
#include "ui.h"
#include "ziku.h"

#define UARTADDRESS "/dev/ttymxc2"
#define MAX_LINES 5
#define MAX_LENGTH 100

//static Button g_find_tButtons[ITEMCFG_MAX_NUM];
char net_status[100];

unsigned short databuf[3];	
float realbuf[7];	
char uart3_recv[100] = {};
char g_messages[MAX_LINES][MAX_LENGTH] = {  
		"Message 1",
        "Message 2",
        "Message 3",
        "Message 4",
		"Message 5",};

char new_messages[] = {
	"messageBox",
};

pthread_t tid_ap3216c;
pthread_t tid_icm20608;
pthread_t tid_rs232;
pthread_t tid_MsgBox;

pthread_mutex_t disp_mutex; //互斥量变量 一般申请全局变量
pthread_mutex_t msg_mutex; //互斥量变量 一般申请全局变量

Region pressed_tRegion; /* 按下按钮传递的显示改变值得region，没有对应的线程，使用默认区域 */
Region icm20608_tRegion; /* 按下按钮传递的显示改变值得region，在线程对应的区域持续刷新 */
Region ap3216c_tRegion; /* 按下按钮传递的显示改变值得region，在线程对应的区域持续刷新  */
Region rs232_tRegion; /* 按下按钮传递的显示改变值得region，在线程对应的区域持续刷新  */
Region speaker_tRegion;

void read_icm20608(int fd, float realbuf[7])
{
	int ret;
	int data_icm[7];

	signed int gyro_x_adc, gyro_y_adc, gyro_z_adc;
	signed int accel_x_adc, accel_y_adc, accel_z_adc;
	signed int temp_adc;	

	float gyro_x_act, gyro_y_act, gyro_z_act;
	float accel_x_act, accel_y_act, accel_z_act;
	float temp_act;

	ret = read(fd, data_icm, sizeof(data_icm));
	if(ret == 0){
		gyro_x_adc = data_icm[0];
		gyro_y_adc = data_icm[1];
		gyro_z_adc = data_icm[2];
		accel_x_adc = data_icm[3];
		accel_y_adc = data_icm[4];
		accel_z_adc = data_icm[5];
		temp_adc = data_icm[6];		

		/* 计算实际值 */
		realbuf[0] = gyro_x_act = (float)(gyro_x_adc) / 16.4;
		realbuf[1] = gyro_y_act = (float)(gyro_y_adc) / 16.4;
		realbuf[2] = gyro_z_act = (float)(gyro_z_adc) / 16.4;
		realbuf[3] = accel_x_act = (float)(accel_x_adc) / 2048;
		realbuf[4] = accel_y_act = (float)(accel_y_adc) / 2048;
		realbuf[5] = accel_z_act = (float)(accel_z_adc) / 2048;
		realbuf[6] = temp_act = ((float)(temp_adc) - 25 ) / 326.8 + 25;	

	/*	
		printf("\r\n 原始值:\r\n");
		printf("gx = %d, gy = %d, gz = %d\r\n", gyro_x_adc,gyro_y_adc, gyro_z_adc);
		printf("ax = %d, ay = %d, az = %d\r\n", accel_x_adc,accel_y_adc, accel_z_adc);
		printf("temp = %d\r\n", temp_adc);
		

		printf("实际值:");
		printf("act gx = %.2f°/S, act gy = %.2f°/S,act gz = %.2f°/S\r\n", gyro_x_act, gyro_y_act,gyro_z_act);
		printf("act ax = %.2fg, act ay = %.2fg,act az = %.2fg\r\n", accel_x_act, accel_y_act,accel_z_act);
		printf("act temp = %.2f°C\r\n", temp_act);
		*/
	}
}

void ScrollMessages(char messages[MAX_LINES][MAX_LENGTH], const char *new_message) {
	int i;
    // Shift all messages up
    for (i = 0; i < MAX_LINES - 1; i++) {
        strcpy(g_messages[i], g_messages[i + 1]);
    }
    // Add new message at the end
    strcpy(g_messages[MAX_LINES - 1], new_message);
}

void SetDisplayRegion(MessageBox *tMessageBox, int left, int top, int line) 
{
	tMessageBox->name = g_messages[line];
	tMessageBox->tRegion.iLeftUpX = left;
	tMessageBox->tRegion.iLeftUpY = top + HEIGHT/6 * (line + 1);
	tMessageBox->tRegion.iWidth = WIDTH;
	tMessageBox->tRegion.iHeigh = HEIGHT/6;
}

/* 消息盒子线程 */
static void *tid_MsgBox_thread_func(void)
{ 
	MessageBox tMessageBox;
	PDispBuff pDispBuff;
	int i;

	pDispBuff = NULL;
	scroll_display(&tMessageBox);

	pthread_mutex_lock(&disp_mutex);//加锁 若有线程获得锁，则会阻塞

	DrawRegion(&speaker_tRegion, BUTTON_PRESSED_COLOR); /* flush to lcd/web */    /* 绘制底色 */	
	DrawTextInRegionCentral("history message", &speaker_tRegion, BUTTON_TEXT_COLOR); 

	net_senddata("MsgBox=ON");/* 将数据发送给网络,暂时控制LED*/
	pthread_mutex_unlock(&disp_mutex);//解锁


	while(1)
	{
		//printf("%s\n", tMessageBox.name);
		if (tMessageBox.Onpressed_msg) 
		{
			for (i = 0; i < MAX_LINES; i++) 
			{
				SetDisplayRegion(&tMessageBox, 0, 300, i);
				pthread_mutex_lock(&disp_mutex);//加锁 若有线程获得锁，则会阻塞
				tMessageBox.Onpressed_msg(&tMessageBox, pDispBuff , NULL); // 调用 Onpressed_msg 函数指针			
				pthread_mutex_unlock(&disp_mutex);//解锁		
			}
		}
		else
		{
			scroll_display(&tMessageBox); 
			printf("Onpressed_msg is not initialized.\n");
		}

		sleep(1);
	}

	for (i = 0; i < MAX_LINES; i++) 
	{
		SetDisplayRegion(&tMessageBox, 0, 300, i);
		pthread_mutex_lock(&disp_mutex);//加锁 若有线程获得锁，则会阻塞
		tMessageBox.OnDraw_msg(&tMessageBox, pDispBuff ); // 调用 Onpressed_msg 函数指针			
		pthread_mutex_unlock(&disp_mutex);//解锁		
	}

	pthread_exit(NULL);
	return NULL;
}

static void *tid_ap3216c_thread_func(unsigned short databuf[3])
{
    char *filename_ap3216c = "/dev/ap3216c";
	int fd_ap3216c = 0;
	int ret = 1;
	char irstr[50];
	unsigned short ir=0, als=0, ps=0;

	char net_str[50] ; // 存放显示在网络的整个字符串

	fd_ap3216c = open(filename_ap3216c, O_RDWR);

	if(fd_ap3216c < 0){
		printf("file ap3216c open failed!\r\n");	
		//return -1;
	}

	while(1)
	{
		ret = read(fd_ap3216c, databuf, sizeof(databuf));
		if(ret < 0)
			printf("ap3216c read error\r\n");

		ir = databuf[0];
		als = databuf[1];
		ps = databuf[2];

		printf("ap3216c:\r\n");
		printf("ir = %d, als = %d, ps = %d\r\n", ir, als, ps);

		snprintf(irstr, sizeof(irstr), "%d", databuf[0]);	  

		strcpy(net_str,"AP3216C="); 	// 将转换后的数字字符串拼接到另一个字符串上	
		strcat(net_str,irstr);
		
		pthread_mutex_lock(&disp_mutex);//加锁 若有线程获得锁，则会阻塞

		DrawRegion(&ap3216c_tRegion, BUTTON_PRESSED_COLOR); /* flush to lcd/web */    /* 绘制底色 */	
		DrawTextInRegionCentral(irstr, &ap3216c_tRegion, BUTTON_TEXT_COLOR); /* 显示数据 */	

		//FlushDisplayRegion(&ap3216c_tRegion, net_str); /* 将数据发送给网络*/
        net_senddata(net_str);/* 将数据发送给网络*/

		pthread_mutex_unlock(&disp_mutex);//解锁
		
		//usleep(500000);
		sleep(2);
	}

	ret = close(fd_ap3216c); /* 关闭文件 */
	if(ret < 0)
		printf("fd_ap3216c close failed!/r/n");
	pthread_exit(NULL);
	return NULL;
}

static void *tid_icm20608_thread_func(float realbuf[7])
{
	char *filename_icm20608 = "/dev/icm20608";	
	int fd_icm20608 = 0;
	int ret = 0;
	char irstr[50];
	char net_str[50] ; // 存放显示在网络的整个字符串

	fd_icm20608 = open(filename_icm20608, O_RDWR);
	if(fd_icm20608 < 0){
		printf("file icm20608 open failed!\r\n");
		//return -1;
	}
	while(1)
	{
		read_icm20608(fd_icm20608, realbuf);		
		printf("icm20608实际值:\r\n");
		printf("act gx = %.2f°/S, act gy = %.2f°/S,act gz = %.2f°/S\r\n", realbuf[0], realbuf[1],realbuf[2]);
		printf("act ax = %.2fg, act ay = %.2fg,act az = %.2fg\r\n", realbuf[3], realbuf[4],realbuf[5]);
		printf("act temp = %.2f°C\r\n", realbuf[6]);
		printf("\r\n");	
		usleep(500000);

		snprintf(irstr, sizeof(irstr), "%f", realbuf[0]);

		strcpy(net_str,"ICM20608="); 	// 将转换后的数字字符串拼接到另一个字符串上	
		strcat(net_str,irstr);

		pthread_mutex_lock(&disp_mutex);//加锁 若有线程获得锁，则会阻塞  	

		DrawRegion(&icm20608_tRegion, BUTTON_PRESSED_COLOR); /* flush to lcd/web */    /* 绘制底色 */
		DrawTextInRegionCentral(irstr, &icm20608_tRegion, BUTTON_TEXT_COLOR); 

		//FlushDisplayRegion(&icm20608_tRegion, net_str); /* 将数据发送给网络*/
        net_senddata(net_str);/* 将数据发送给网络*/

		pthread_mutex_unlock(&disp_mutex);//解锁		
	}
	
	ret = close(fd_icm20608); /* 关闭文件 */
	if(ret < 0)
		printf("fd_icm20608 close failed!/r/n");

	pthread_exit(NULL);
	return NULL;
}

static void *tid_rs232_thread_func(char uart3_recv[100])
{
    int fd_uart3;
    struct termios st;

    int ch = 0;
    int len = 0;

	char net_str[50] ; // 存放显示在网络的整个字符串
    /*打开指定的串口3*/
    if ((fd_uart3 = open(UARTADDRESS, O_RDWR)) < 0)
    {
        printf("open failed\n");
        exit(1);
    }

    /*配置串口*/
    st.c_iflag = 0;
    st.c_oflag = 0;
    st.c_cflag = 0;
    CS8 | CREAD | CLOCAL;
    cfsetospeed(&st, B115200);
    cfsetispeed(&st, B115200);
    tcsetattr(fd_uart3, TCSANOW, &st);

	DrawRegion(&rs232_tRegion, BUTTON_PRESSED_COLOR); /* flush to lcd/web */    /* 绘制底色 */
	DrawTextInRegionCentral("wating data", &rs232_tRegion, BUTTON_TEXT_COLOR); 					
	pthread_mutex_unlock(&disp_mutex);//解锁	

    /*进入主循环*/
    while (1)
    {
        len = 0;
        memset(uart3_recv,'\0', sizeof(uart3_recv));   

        while(read(fd_uart3, &ch, 1) > 0)
        {			
            uart3_recv[len] = ch;
            len++;
            if (ch == '\n')
            {
                printf("read uart %s\n", uart3_recv);

				strcpy(net_str,"UART="); 	// 将转换后的数字字符串拼接到另一个字符串上	
				strcat(net_str, uart3_recv);

				pthread_mutex_lock(&disp_mutex);//加锁 若有线程获得锁，则会阻塞

				DrawRegion(&rs232_tRegion, BUTTON_PRESSED_COLOR); /* flush to lcd/web */    /* 绘制底色 */
				DrawTextInRegionCentral(uart3_recv, &rs232_tRegion	, BUTTON_TEXT_COLOR); 

				//FlushDisplayRegion(&rs232_tRegion, net_str); /* 将数据发送给网络*/
        		net_senddata(net_str);/* 将数据发送给网络*/	

				pthread_mutex_unlock(&disp_mutex);//解锁			
                break;
            }

			
        }
    } 

    close(fd_uart3);
	pthread_exit(NULL);
	return NULL;	
}


int handle_button_press(char *strButton, Button g_find_tButtons[ITEMCFG_MAX_NUM], char net_status[100], int button_index, unsigned int dwColor)
{
	MessageBox tMessageBox;
	int i;

	if(g_find_tButtons[button_index].status == 1)
	{
		/* 使用if比较名字，执行对应的操作 */
		if(strcmp(strButton, "ap3216c") == 0) 
		{
			printf("打开线程ap3216c\n");

			strcpy(new_messages, "打开线程ap3216c");
			pthread_mutex_lock(&msg_mutex);//加锁 若有线程获得锁，则会阻塞
			ScrollMessages(g_messages, "open pthread ap3216c");
			pthread_mutex_unlock(&msg_mutex);//解锁	

			ap3216c_tRegion = g_find_tButtons[button_index].tRegion;

			if (pthread_create(&tid_ap3216c, NULL, tid_ap3216c_thread_func, databuf) != 0) 
			{
				fprintf(stderr, "Failed to create tid_ap3216c thread\n");
				return -1;
			} 
		}else if (strcmp(strButton, "icm20608") == 0) 
		{
			printf("打开线程icm20608\n");
			pthread_mutex_lock(&msg_mutex);//加锁 若有线程获得锁，则会阻塞
			ScrollMessages(g_messages, "open pthread icm20608");
			pthread_mutex_unlock(&msg_mutex);//解锁	

			icm20608_tRegion = g_find_tButtons[button_index].tRegion;
			if (pthread_create(&tid_icm20608, NULL, tid_icm20608_thread_func, realbuf) != 0) 
			{
				fprintf(stderr, "Failed to create tid_icm20608 thread\n");
				return -1;
			}
	
		} else if (strcmp(strButton, "RS232") == 0 )
		{
			printf("打开线程rs232\n");
			pthread_mutex_lock(&msg_mutex);//加锁 若有线程获得锁，则会阻塞
			ScrollMessages(g_messages, "open pthread rs232");
			pthread_mutex_unlock(&msg_mutex);//解锁	
			rs232_tRegion = g_find_tButtons[button_index].tRegion;
			if (pthread_create(&tid_rs232, NULL, tid_rs232_thread_func, uart3_recv) != 0) 
			{
				fprintf(stderr, "Failed to create tid_rs232 thread\n");
				return -1;
			}
		
		} else if(strcmp(strButton, "speaker") == 0 )
		{
			printf("打开线程speaker 显示历史消息 \n");

			pthread_mutex_lock(&msg_mutex);//加锁 若有线程获得锁，则会阻塞
			ScrollMessages(g_messages, "open pthread speaker");
			pthread_mutex_unlock(&msg_mutex);//解锁	
			speaker_tRegion = g_find_tButtons[button_index].tRegion;

			/* 将字符串清空 */
			for (i = 0; i < MAX_LINES; i++)
			 {
				g_messages[i][0] = '\0';  // 将每个元素设置为空字符串
			}

			if (pthread_create(&tid_MsgBox, NULL, tid_MsgBox_thread_func, NULL) != 0) 
			{
				fprintf(stderr, "Failed to create tid_MsgBox thread\n");
				return -1;
			}		
		}  else 
		{
			/* 居中显示文字 */
			DrawRegion(&g_find_tButtons[button_index].tRegion, dwColor); /* flush to lcd/web */    /* 绘制底色 */
			DrawTextInRegionCentral(strButton, &g_find_tButtons[button_index].tRegion, BUTTON_TEXT_COLOR);

			printf("%s 按键颜色变为绿色\n", strButton);			
			pthread_mutex_lock(&msg_mutex);//加锁 若有线程获得锁，则会阻塞
			ScrollMessages(g_messages, "open other pthread");
			pthread_mutex_unlock(&msg_mutex);//解锁	
		}

	} 
	else if (g_find_tButtons[button_index].status == 2) /* 显示百分比 */
	{
		DrawRegion(&g_find_tButtons[button_index].tRegion, dwColor); /* flush to lcd/web */    /* 绘制底色 */

		/* 居中显示文字 */
        DrawTextInRegionCentral(&net_status[0], &g_find_tButtons[button_index].tRegion, BUTTON_TEXT_COLOR);

		/* 根据名字判断是不是调节百分比的名称 */
        if ((strcmp(strButton, "burn") == 0) )  
        {
            printf("调整burn\n");
			pthread_mutex_lock(&msg_mutex);//加锁 若有线程获得锁，则会阻塞
			ScrollMessages(g_messages, "change burn pthread");
			net_senddata("BURN=ON");/* 将数据发送给网络*/
			pthread_mutex_unlock(&msg_mutex);//解锁	
        }

	} 
	else if (g_find_tButtons[button_index].status == 0)
	{
		/* 居中显示文字 */
		DrawRegion(&g_find_tButtons[button_index].tRegion, dwColor); /* flush to lcd/web */    /* 绘制底色 */
		DrawTextInRegionCentral(strButton, &g_find_tButtons[button_index].tRegion, BUTTON_TEXT_COLOR);

		/* 根据名字判断唤醒哪一个线程 */
        if ((strcmp(strButton, "ap3216c") == 0) )  
        {
            printf("关闭线程ap3216c\n");	

			pthread_mutex_lock(&msg_mutex);//加锁 若有线程获得锁，则会阻塞
			ScrollMessages(g_messages, "close ap3216c pthread");
			net_senddata("AP3216C=OFF"); /* 给网络发送关闭消息 */
			pthread_mutex_unlock(&msg_mutex);//解锁	

			pthread_cancel(tid_ap3216c);
 			pthread_join(tid_ap3216c,NULL);//阻塞回收线程 1 
			
			printf("Network off!\r\n");
			

            return -1;
        } else if ( (strcmp(strButton, "icm20608") == 0) )
        {
            printf("关闭线程icm20608\n");
			pthread_mutex_lock(&msg_mutex);//加锁 若有线程获得锁，则会阻塞
			ScrollMessages(g_messages, "close icm20608 pthread");
			net_senddata("ICM20608=OFF"); /* 给网络发送关闭消息 */
			pthread_mutex_unlock(&msg_mutex);//解锁	

			pthread_cancel(tid_icm20608);
            pthread_join(tid_icm20608,NULL);//阻塞回收线程 1 
            return -1;
        } else if ( (strcmp(strButton, "RS232") == 0) )
        {
            printf("关闭线程rs232\n");
			pthread_mutex_lock(&msg_mutex);//加锁 若有线程获得锁，则会阻塞
			ScrollMessages(g_messages, "close rs232 pthread");
			net_senddata("UART=OFF"); /* 给网络发送关闭消息 */
			pthread_mutex_unlock(&msg_mutex);//解锁	

			pthread_cancel(tid_rs232);
			pthread_join(tid_rs232,NULL);//阻塞回收线程 1 			
            return -1;

        } else if ( (strcmp(strButton, "speaker") == 0) )
        {
            printf("关闭线程speaker\n");
			
			pthread_mutex_lock(&msg_mutex);//加锁 若有线程获得锁，则会阻塞
			ScrollMessages(g_messages, "close speaker pthread!");
			net_senddata("MsgBox=OFF");/* 将数据发送给网络,暂时控制LED*/
			pthread_mutex_unlock(&msg_mutex);//解锁	
			
			/* 将显示区域置为初始颜色 */
			scroll_display(&tMessageBox);
			for (i = 0; i < MAX_LINES; i++) 
			{
				SetDisplayRegion(&tMessageBox, 0, 300, i);
				pthread_mutex_lock(&disp_mutex);//加锁 若有线程获得锁，则会阻塞
				tMessageBox.OnDraw_msg(&tMessageBox, NULL); // 调用 Onpressed_msg 函数指针			
				pthread_mutex_unlock(&disp_mutex);//解锁		
			}

			pthread_cancel(tid_MsgBox);
			pthread_join(tid_MsgBox,NULL);//阻塞回收线程 1 	
					
            return -1;

        } else if ( (strcmp(strButton, "burn") == 0) )
        {
			printf("%s 按键释放\n", strButton);
			pthread_mutex_lock(&msg_mutex);//加锁 若有线程获得锁，则会阻塞
			ScrollMessages(g_messages, "burn released!");
			net_senddata("BURN=OFF");/* 将数据发送给网络*/
			pthread_mutex_unlock(&msg_mutex);//解锁	
		
            return -1;

        }else 
        {
			printf("%s 按键颜色变为默认颜色\n", strButton);

			pthread_mutex_lock(&msg_mutex);//加锁 若有线程获得锁，则会阻塞
			ScrollMessages(g_messages, "close other pthread!");
			pthread_mutex_unlock(&msg_mutex);//解锁	
			return 0;
        } 
	}

	return 0;
}


int ReadSystemInit(void)
{
	if (pthread_create(&tid_ap3216c, NULL, tid_ap3216c_thread_func, databuf) != 0) 
	{
		fprintf(stderr, "Failed to create tid_ap3216c thread\n");
		return -1;
    }


	if (pthread_create(&tid_icm20608, NULL, tid_icm20608_thread_func, realbuf) != 0) 
	{
		fprintf(stderr, "Failed to create tid_icm20608 thread\n");
		return -1;
    }

	if (pthread_create(&tid_rs232, NULL, tid_rs232_thread_func, uart3_recv) != 0) 
	{
		fprintf(stderr, "Failed to create tid_rs232 thread\n");
		return -1;
    }
	
	return 0;

}

int main(int argc, char **argv)
{
	int error,ret = 0;

	ret = pthread_mutex_init(&disp_mutex,NULL);//初始化互斥量
	if(ret != 0){
		perror("pthread_mutex_init");
		return -1;
	}

	if(argc != 2){
		printf("Usage: %s <fontfile>\n", argv[0]);
        return -1;
	}

    /* 初始化显示系统 */
    DisplaySystemRegister(); /* Before: DisplayInit() */

    SelectDefaultDisplay("fb");

    InitDefaultDisplay();


    /* 初始化输入系统 */
	InputSystemRegister();  /* Before: InputInit() */
	InputDeviceInit();

    /* 初始化文字系统 */
	FontSystemRegister();  /* Before: FontsRegister() */

	error = SelectAndInitFont("freetype", argv[1]);
	if(error)
	{
		printf("SelectAndInitFont Failed \n" );
		return -1;
	}

    /* 初始化页面系统 */
	PageSystemRegister(); /* Before: PagesRegister() */

    // 打开 syslog，设置标识符和日志设施
    openlog("my_program", LOG_PID | LOG_CONS | LOG_NDELAY , LOG_LOCAL0);

    // 发送不同优先级的日志消息
	syslog(LOG_INFO, "This is an informational message.");
    syslog(LOG_ERR, "This is an error message.");
    syslog(LOG_DEBUG, "This is a debug message.");
    //syslog(LOG_LOCAL0, "This is an informational message.");
    //syslog(LOG_LOCAL0, "This is an error message.");
    //syslog(LOG_LOCAL0, "This is a debug message.");

    /* 初始化读取线程系统 */
//	ret = ReadSystemInit();
	Page("main")->Run(NULL);

	pthread_join(tid_ap3216c,NULL);//阻塞回收线程 1
	pthread_join(tid_icm20608,NULL);//阻塞回收线程 2
	pthread_join(tid_rs232,NULL);//阻塞回收线程 2

	pthread_join(tid_MsgBox,NULL);//阻塞回收线程 2

	pthread_mutex_destroy(&disp_mutex);//销毁互斥量disp_mutex
	pthread_mutex_destroy(&msg_mutex);//销毁互斥量msg_mutex

	// 关闭 syslog
    closelog();

	return 0;

}
