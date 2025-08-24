#include <sys/types.h>          /* See NOTES */
#include <sys/socket.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <stdio.h>
#include <pthread.h>

#include "common.h"
/* socket
 * connect
 * send/recv
 */

int g_iSocketClient;

int net_senddata(char *str_send)
{
	int iSendLen;
	printf("%s\n", str_send);
	iSendLen = send(g_iSocketClient, str_send, strlen(str_send), 0);

	return 0;
}
