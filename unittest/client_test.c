#include <sys/types.h>          /* See NOTES */
#include <sys/socket.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <stdio.h>

/* socket
 * connect
 * send/recv
 */

#define SERVER_PORT 19946
//#define IPADDRESS "ilnana.access.nanajx.com"
//#define IPADDRESS "154.201.66.69"
#define IPADDRESS "192.168.10.1"

int main(int argc, char **argv)
{
	int iSocketClient;
	struct sockaddr_in tSocketServerAddr;
	
	int iRet;
	unsigned char ucSendBuf[1000] = "helloworld";
	int iSendLen;

	/*if (argc != 2)
	{
		printf("Usage:\n");
		printf("%s <server_ip>\n", argv[0]);
		return -1;
	}
	*/
	iSocketClient = socket(AF_INET, SOCK_STREAM, 0);

	tSocketServerAddr.sin_family      = AF_INET;
	tSocketServerAddr.sin_port        = htons(SERVER_PORT);  /* host to net, short */
 	//tSocketServerAddr.sin_addr.s_addr = INADDR_ANY;
 	if (0 == inet_aton(IPADDRESS, &tSocketServerAddr.sin_addr))
 	{
		printf("invalid server_ip\n");
		return -1;
	}
	memset(tSocketServerAddr.sin_zero, 0, 8);


	iRet = connect(iSocketClient, (const struct sockaddr *)&tSocketServerAddr, sizeof(struct sockaddr));	
	if (-1 == iRet)
	{
		printf("connect error!\n");
		return -1;
	}

	/*while (1)
	{
		printf("connect to!\n");
		iSendLen = send(iSocketClient, ucSendBuf, strlen(ucSendBuf), 0);
		sleep(3);
		if (iSendLen <= 0)
		{
			close(iSocketClient);
			return -1;
		}
	}
	*/

	while (1)
	{
		if (fgets(ucSendBuf, 999, stdin))
		{
			ucSendBuf[strlen(ucSendBuf)-1] = '\0';  // remove '\n'
			iSendLen = send(iSocketClient, ucSendBuf, strlen(ucSendBuf), 0);
			if (iSendLen <= 0)
			{
				close(iSocketClient);
				return -1;
			}
		}
	}

	
	return 0;
}

