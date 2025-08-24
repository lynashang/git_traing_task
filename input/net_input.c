#include <input_manager.h>
#include <stdio.h>
#include <sys/types.h> /* See NOTES */
#include <sys/socket.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <stdio.h>
#include <signal.h>
#include <sys/time.h>

#include "common.h"

#define SERVER_PORT 19946
#define IPADDRESS "192.168.10.1"
#define BACKLOG 10

int g_iSocketClient;

static struct sockaddr_in tSocketServerAddr;
static int iRet;

static int iRecvLen;
unsigned char ucRecvBuf[1000];

static int iClientNum = -1;

static int Netinput_GetInputEvent(PInputEvent ptInputEvent)
{

	if (-1 != g_iSocketClient)
	{		
		iRecvLen = recv(g_iSocketClient, ucRecvBuf, 999, 0);
		if (iRecvLen > 0)
		{
			ucRecvBuf[iRecvLen] = '\0';
			printf("Get Msg From Server : %s\n", ucRecvBuf);
			
			ptInputEvent->iType = INPUT_TYPE_NET;
			gettimeofday(&ptInputEvent->tTime, NULL);
			strncpy(ptInputEvent->str, ucRecvBuf, 1000);
			ptInputEvent->str[999] = '\0';
		}
		else
		{
			close(g_iSocketClient);
			return -1;
		}
	}

	return 0;
}
static int Netinput_DeviceInit(void)
{

	signal(SIGCHLD, SIG_IGN);

	g_iSocketClient = socket(AF_INET, SOCK_STREAM, 0);	
	tSocketServerAddr.sin_family = AF_INET;
	tSocketServerAddr.sin_port = htons(SERVER_PORT); /* host to net, short */

	if (0 == inet_aton(IPADDRESS, &tSocketServerAddr.sin_addr))
	{
		printf("invalid server_ip\n");
		return -1;
	}
	memset(tSocketServerAddr.sin_zero, 0, 8);

	iRet = connect(g_iSocketClient, (const struct sockaddr *)&tSocketServerAddr, sizeof(struct sockaddr));
	if (-1 == iRet)
	{
		printf("dis net connect error!\n");
		return -1;
	}

	printf("net_input_connect\r\n");
	return 0;
}

static int Netinput_DeviceExit(void)
{

	close(g_iSocketClient);
	return 0;
}

static InputDevice g_tNetinputDev = {
	.name = "Netinput",
	.GetInputEvent = Netinput_GetInputEvent,
	.DeviceInit = Netinput_DeviceInit,
	.DeviceExit = Netinput_DeviceExit,
};

void Netinput_Register(void)
{
	RegisterInputDevice(&g_tNetinputDev);
}

