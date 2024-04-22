#ifndef _LPR_DEVICE_H_
#define _LPR_DEVICE_H_
#include "VzClientSDK_LPDefine.h"
// #define DEFAULT_PORT 8131
// #define DEFAULT_IP "192.168.120.110"
enum
{
	TCP_BLOCK = 0,
	TCP_UNBLOCK
};
enum
{
	DISABLE_PUSH = 0,
	ENABLE_PUSH
};
enum
{
	FORMAT_BINARY = 0,
	FORMAT_JSON
};
enum
{
	DISABLE_IMAGE = 0,
	ENABLE_IMAGE
};
enum
{
    IMAGE_TYPE_BIG = 0,
    IMAGE_TYPE_SMALL,
    IMAGE_TYPE_BOTH,
    IMAGE_TYPE_DISABLE = 4
};
enum
{
	IO_OUT1 = 0,
	IO_OUT2,
	IO_OUT3,
	IO_OUT4
};
enum
{
	IO_OUT_LOW = 0,
	IO_OUT_HIGH,
	IO_OUT_SQUARE_HIGH //��բ
};
enum
{
    BLOCK_TYPE_JSON_RESULT = 0,
    BLOCK_TYPE_BIN_RESULT,
    BLOCK_TYPE_IMAGE_DATA, 
    BLOCK_TYPE_IMAGE_FRAGMENT_DATA
};
typedef struct 
{
    unsigned char magic[2];
    unsigned char type;
    unsigned char reserved;
    unsigned int length;
}BLOCK_HEADER;
//const int port=5298;
//const char szIp[32]="192.168.1.225";
//cmd json str

// get serial number ��ȡ�豸���к�
const char getsn[] = "{"
						"\"cmd\" : \"getsn\""
					"}";
// //enable image transformation from the ivs result �����������ݷ�ʽ--ʹ�ܷ���ͼƬ
// const char enable[] = "{"
// 						"\"cmd\" : \"ivsresult\","
// 						"\"image\" : true"
// 					"}";
// //disable image transformation from the ivs result �����������ݷ�ʽ--��ʹ�ܷ���ͼƬ
// const char disable[] = "{"
// 						"\"cmd\" : \"ivsresult\","
// 						"\"image\" : false"
// 					"}";
// ��ȡ���һ��ʶ����
const char getivsresult[] = "{"
						"\"cmd\" : \"getivsresult\","
						"\"image\" : true"
					"}";
// ע���ѻ����ܣ�
// static const char offLineRegister[] ="{\n"
// 						"\"cmd\":\"offline\",\n"
// 						"\"interval\":2\n"
// 					"}";
//static const char offLineNotify[] =		"{\n"
//						"\"cmd\":\"offline_notify\",\n"
//						"\"id\":2\n"
//						"}";
// �ֶ���������ʶ��
static const char triggerIVSResult[] =		"{\n"
						"\"cmd\":\"trigger\"\n"						
						"}";
static const char getOfflineRecord[] =		"{\n"
						"\"cmd\":\"get_offline_record\"\n"						
						"}";
// �ѻ�֪ͨ��
static const char offLineNotify[] =		"{\n"
						"\"cmd\":\"ivs_result\",\n"
						"\"response\":\"ok\""
						"}";

#define closeSocket close
#define SOCKET_ERROR -1
#define SOCKET int
#define  INVALID_SOCKET -1

int releaseWinsockIfNecessary(void);
int getLastError();
size_t sendCmd(SOCKET s,const char cmd[]);
int sendKeepAlive(SOCKET s);
int recvPacketSize(SOCKET s);
int recvPacket(SOCKET s,char buff[],int len);
// int getOfflineImageById(SOCKET s,int id);
void saveImage(char buff[], size_t size,char fileName[260]);
void parseBinIVSResult(char *pBuffer, unsigned len, char fileName[]);
int doAsyncRecvPacket(SOCKET client,int packetSize,char fileName[]);
void recvIVSResult(SOCKET s,char ivsResult[],int len, char fileName[]);
int cfgTransferFmt(SOCKET s, int bEnable, int fmt, int image);
int sendIOCtl(SOCKET s,int ioNum, int value);
SOCKET connetServer(const char *ip, int port, int block);
void socketLoop(SOCKET client,bool *pConnetFlag);

#endif