/*
    车牌识别TCP协议封装管理
    基于原有C语言demo基础上，进行的封装
    目前接收数据需在 socketLoop -> doAsyncRecvPacket中判断解析
*/
#include "LPR_Mng.h"
#include "LPR_Device.h"
#include "cJSON.h"
#include "convert.h"
#include "Log_Message.h"
#include "PhotoHander.h"
#include "GetConfigParam.h"
#include "UploadHttpClient.h"

/*设置套接字为非阻塞*/
int setNonBlocking(int sockfd) 
{
    int flags = fcntl(sockfd, F_GETFL, 0);
    if (flags == -1) {
        perror("fcntl F_GETFL error");
        return -1;
    }

    if (fcntl(sockfd, F_SETFL, flags | O_NONBLOCK) == -1) {
        perror("fcntl F_SETFL O_NONBLOCK error");
        return -1;
    }

    return 0;
}
/*设置套接字为阻塞*/
int setBlocking(int sockfd) 
{
    int flags = fcntl(sockfd, F_GETFL, 0);
    if (flags == -1) {
        perror("fcntl F_GETFL error");
        return -1;
    }

    flags &= ~O_NONBLOCK; // 移除非阻塞标志

    if (fcntl(sockfd, F_SETFL, flags) == -1) {
        perror("fcntl F_SETFL ~O_NONBLOCK error");
        return -1;
    }

	return 0;
}

/*监测线圈线程*/
void *CoilThread(void *arg)
{
    LPR_Mng *pLPRMng = (LPR_Mng *)arg;
    GPIO frontCoil = pLPRMng->m_frontCoil;
    int i = 0;

    while(pLPRMng->connetFlag)
    {
        // 如果有线圈触发，则进入等待判断
        if(frontCoil.getGpioValue()){
            // 延迟0.5秒，看是否仍线圈触发，如果无触发，可能是误触发则跳过
            usleep(500*1000);
            if(frontCoil.getGpioValue() == 0){
                continue;
            }
            // 等待两秒看看是否收到车牌识别数据
            for(i=0; i<4; i++){
                if(pLPRMng->m_isReceiveFlag){
                    break;
                }
                usleep(500*1000);
            }

            // 如果超过两秒都还没接收到车牌数据，则手动触发车牌识别
            if(i>3){
                log_message(WARN,"线圈触发两秒而无车牌数据->手动触发车牌识别");
                pLPRMng->sendTriggerLPRCmd();   
            }
        }
        else{
            // 等线圈无触发时，将接收标志位改为否
            pLPRMng->m_rFlagMutex.lock();
            pLPRMng->m_isReceiveFlag = false;
            pLPRMng->m_rFlagMutex.unlock();
        }
        usleep(500*1000);
    }
}
/*车牌识别设备运行线程*/
void *LPRDeviceThread(void *arg)
{
    log_message(INFO,"LPRDeviceThread start!");
    LPR_Mng *pLPRMng = (LPR_Mng *)arg;
	SOCKET client;
    
    while(pLPRMng->connetFlag)
    {
        client = connetServer(pLPRMng->m_connetServerIP.c_str(), pLPRMng->m_connetServerPort, TCP_BLOCK);
        if (INVALID_SOCKET == client)
        {
			usleep(500*1000);
            continue;
        }
        pLPRMng->m_clientSocket = client;

        setBlocking(client);

        char buff[256] = {0};
        strcpy(buff, getsn);
        sendCmd(client,getsn);
		memset(buff,0,sizeof(buff));
        recvPacket(client,buff, 256);
        printf("value:%s\n",buff);

    #ifdef _TEST_GET_IVS
        char ivsResult[1024];
        char fileName[_MAX_FNAME];
        sendCmd(client,getivsresult);
        recvIVSResult(client,ivsResult, 1024,fileName);
    #endif
        // 配置识别结果的传输格式及是否要接收图片
        // DISABLE_PUSH 表示不主动推送, ENABLE_PUSH 表示主动推送
        // FORMAT_BINARY 传输二进制结构体, FORMAT_JSON 传输编码后的json字符串
        // IMAGE_TYPE_BIG为传输大图片，IMAGE_TYPE_SMALL为要传输小图片，IMAGE_TYPE_BOTH为大小图片都传，IMAGE_TYPE_DISABLE不带图片
        if (cfgTransferFmt(client, ENABLE_PUSH, FORMAT_JSON, IMAGE_TYPE_BOTH) < 0)
        {
            perror("cfg error!");
            sleep(2);
            continue;
        }
        
        printf("ready to recv image!\n");
        
        // sendCmd(client, triggerIVSResult);
        sendIOCtl(client,IO_OUT1, IO_OUT_SQUARE_HIGH);
        // 套接字循环接收数据
        socketLoop(client,&pLPRMng->connetFlag);

        // printf("recv error code :%d\n", getLastError());
        closeSocket(client);
        pLPRMng->m_clientSocket = -1;
        releaseWinsockIfNecessary();
        // getchar();
    }

    log_message(INFO,"LPRDeviceThread stop...");
	return nullptr;
}

// 构造函数初始变量
LPR_Mng::LPR_Mng()
{
    connetFlag = false;
    m_clientSocket = -1;
    initLPRMng();
    startLPRMng();
}
LPR_Mng::~LPR_Mng()
{
    stopLPRMng();
}
/*初始化车牌识别设备*/
void LPR_Mng::initLPRMng()
{
    m_connetServerIP = GetLPRServerHost();
    m_connetServerPort = GetLPRServerPort();
    m_coilThreadFlag = GetCoilThreadFlag();

    // 如果开启线圈线程，则启动GPIO
    if(m_coilThreadFlag){
        int coilGpioNum = GetCoilGpioNum();
        m_frontCoil.initGpio(coilGpioNum);
        m_isReceiveFlag = false;
    }
    
}
/*启动车牌识别设备*/
int  LPR_Mng::startLPRMng()
{
    connetFlag = true;
    t = new std::thread(LPRDeviceThread,this);
    // 如果线圈线程开关打开，则启动线圈线程
    if(m_coilThreadFlag){
        m_pCoilThread = new std::thread(CoilThread,this);
    }
        
    sleep(1);   // 延时以防设备启动未完成
    return 0;
}
/*停止车牌识别设备*/
void LPR_Mng::stopLPRMng()
{
    connetFlag = false;
    t->join();
    delete t;
    t = nullptr;
    // 同样只有线圈线程开启，才需要回收线程
    if(m_coilThreadFlag){
        m_pCoilThread->join();
        delete m_pCoilThread;
        m_pCoilThread = nullptr;
    }
}
/*获取上传牌识结果结构体*/
LPR_Info *LPR_Mng::getUploadInfo(void)
{
	return &m_uploadInfo;
}
/*获取上传牌识结果的互斥锁*/
mutex *LPR_Mng::getUploadMutex(void)
{
    return &m_uploadMutex;
}
/*获取上传牌识结果的条件变量*/
condition_variable *LPR_Mng::getUploadCV(void)
{
    return &m_uploadCV;
}
/*清空上传牌识结果结构体*/
void LPR_Mng::clearUploadInfo(void)
{   
	m_uploadInfo.LicenseNoU8.clear();     
	m_uploadInfo.LicenseColor = 9;       
	m_uploadInfo.BigLicenseLen = 0;     
	m_uploadInfo.SmaLicenseLen = 0;      
	m_uploadInfo.BigLicenseImage.clear();   
	m_uploadInfo.SmaLicenseImage.clear();    
	m_uploadInfo.LPRTime.clear();  
    m_uploadInfo.uploadTime = 0;
            
	m_uploadInfo.LPRResult = false;           
	// m_uploadInfo.CapturePictureData.clear(); 
	// m_uploadInfo.AdjustTimeResult = false;      
	// m_uploadInfo.SetOsdResult = false;      
	// m_uploadInfo.ClearOsdResult = false;     
	// m_uploadInfo.RtspUrl.clear();  
	// m_uploadInfo.RestartCameraResult = false;
}

/*发送手动触发车牌识别指令*/
void LPR_Mng::sendTriggerLPRCmd(void)
{
    if(m_clientSocket == -1){
        printf("sendCmd error:TCP client disconnect...\n");
        return ;
    }
        
    static const char trigger[] = "{\n"
						"\"cmd\":\"trigger\"\n"						
						"}";
    sendCmd(m_clientSocket, trigger);

}

/*上传车牌识别结果*/
void LPR_Mng::uploadLPRResult(char *jsonStr,char *bigImage,int bigImageSize,char *smallImage,int smallImageSize)
{
    // 接收到车牌识别结果，则马上将接收标志位改为真
    m_rFlagMutex.lock();
    m_isReceiveFlag = true;
    m_rFlagMutex.unlock();

    LPR_Info uploadInfo;

	// 判断JSON数据有无解析成功
    cJSON *json_root = cJSON_Parse(jsonStr);
    if (json_root == NULL) {
        // 解析失败
        log_message(ERROR, "JSON parsing failed!\n");
        return ;
    }

    // 抓拍时间
    cJSON *timeString = cJSON_GetObjectItem(json_root, "timeString");
    if (cJSON_IsString(timeString, "timeString")) {
        string strtmp = timeString->valuestring;    //2016-03-25 13:03:54
        strtmp[10] = 'T';                           //2016-03-25T13:03:54
        uploadInfo.LPRTime = strtmp;
        uploadInfo.uploadTime = time(NULL);
        // log_message(INFO, "uploadInfo.LPRTime:%s", uploadInfo.LPRTime.c_str());
    } else {
        clearUploadInfo();
        log_message(ERROR,"timeString isn't String");
        return ;
    }

    cJSON *PlateResult = cJSON_GetObjectItem(json_root, "PlateResult");
    if (cJSON_IsObject(PlateResult)) {
        // 车牌号码(2312要转UTF-8)
        cJSON *license = cJSON_GetObjectItem(PlateResult, "license");
        if (cJSON_IsString(license, "license")) {
			char LicenseNoU8buf[16] = {0};
            int iRet = charset_convert_GB2312_TO_UTF8(license->valuestring,\
            strlen(license->valuestring), LicenseNoU8buf, 16);
            if (iRet == -1) {
                log_message(ERROR, "license change UTF8 :%s error", license->valuestring);
                return ;
            }
			uploadInfo.LicenseNoU8 = LicenseNoU8buf;
            if(uploadInfo.LicenseNoU8 == "_无_"){
                uploadInfo.LicenseNoU8 = "默A00000";
            }
            // log_message(INFO, "uploadInfo.LicenseNoU8:%s", uploadInfo.LicenseNoU8.c_str());
        } else {
            clearUploadInfo();
            log_message(ERROR,"license isn't String");
            return ;
        }

        // 车牌颜色
        cJSON *colorType = cJSON_GetObjectItem(PlateResult, "colorType");
        if (cJSON_IsNumber(colorType, "colorType")) {
            switch (colorType->valueint) {
            case LC_BLUE:
                uploadInfo.LicenseColor = 0; // 蓝色
                break;
            case LC_YELLOW:
                uploadInfo.LicenseColor = 1; // 黄色
                break;
            case LC_BLACK:
                uploadInfo.LicenseColor = 2; // 黑色
                break;
            case LC_WHITE:
                uploadInfo.LicenseColor = 3; // 白色
                break;
            case LC_GREEN:
                uploadInfo.LicenseColor = 4; // 绿色
                break;
            case LC_YELLOW_GREEN:
                log_message(INFO,"车牌颜色：黄绿色（未处理）");
            //     uploadInfo.LicenseColor = 5; // 黄绿色
            //     break;
            default:
                uploadInfo.LicenseColor = 9; // 未确定
                break;
            }
        } else {
            clearUploadInfo();
            log_message(ERROR,"colorType isn't Number");
            return ;
        }
        // log_message(INFO, "uploadInfo.LicenseColor:%d", uploadInfo.LicenseColor);

        // 车牌识别可信度
        cJSON *confidence = cJSON_GetObjectItem(PlateResult, "confidence");
        if (cJSON_IsNumber(confidence, "confidence")){
            uploadInfo.confidence = confidence->valueint;
        }else {
            clearUploadInfo();
            log_message(ERROR,"confidence isn't Number");
            return ;
        }
        // log_message(INFO, "uploadInfo.confidence:%d", uploadInfo.confidence);
    }

    char *bigBase64Image = new char[bigImageSize*2];
    char *smallBase64Image = new char[smallImageSize*2];
    memset(bigBase64Image,0,bigImageSize*2);
    memset(smallBase64Image,0,smallImageSize*2);
    // printf("bigImageSize = %d,smallImageSize = %d\n",bigImageSize,smallImageSize);
    base64_encode(bigImage,bigBase64Image,bigImageSize);
    base64_encode(smallImage,smallBase64Image,smallImageSize);
    
    uploadInfo.BigLicenseImage = bigBase64Image;
    uploadInfo.SmaLicenseImage = smallBase64Image;
    uploadInfo.BigLicenseLen = strlen(bigBase64Image);
    uploadInfo.SmaLicenseLen = strlen(smallBase64Image);

    delete[] bigBase64Image;
    delete[] smallBase64Image;

    // log_message(INFO, "uploadInfo.BigLicenseLen:%d", uploadInfo.BigLicenseLen);
    // log_message(INFO, "uploadInfo.SmaLicenseLen:%d", uploadInfo.SmaLicenseLen);
    
    // if(smallImageSize != 0){
    //     unsigned long binImageSize = 500*1024;
    //     char *binImage = new char[500*1024];
    //     char *binImageBase64 = new char[500*1024*2];

    //     // 转二值化图片
    //     printf("%d\n",__LINE__);
    //     // genBinaryImg(smallImage,smallImageSize,binImage,&binImageSize);
    //     printf("binImageSize = %ld\n",binImageSize);
    //     // base64_encode(binImage,binImageBase64,binImageSize);
    //     printf("%d\n",__LINE__);
    //     // saveImage(binImage,binImageSize,"binImage");
    //     uploadInfo.SmaLicenseBinImage = binImageBase64;
    //     // log_message(INFO, "uploadInfo.SmaLicenseBinImageLen:%d", uploadInfo.SmaLicenseBinImage.length());

    //     delete[] binImage;
    //     delete[] binImageBase64;
    // }

    // 尝试保存图片
    // if(uploadInfo.BigLicenseImage.length() != 0){
    //     Encoded_WritePhotoFile("BigImge.jpg",uploadInfo.BigLicenseImage);
    // }
    // if(uploadInfo.SmaLicenseImage.length() != 0){
    //     Encoded_WritePhotoFile("SmaImge.jpg",uploadInfo.SmaLicenseImage);
    // }
    // if(uploadInfo.SmaLicenseBinImage.length() != 0){
    //     Encoded_WritePhotoFile("BinImge.jpg",uploadInfo.SmaLicenseBinImage);
    // }

    log_message(INFO,"recv vehPlateData: LicenseNoU8=%s, LicenseColor=%d, confidence=%lf,LPRTime=%s, BigLicenseLen=%d, SmaLicenseLen=%d",
    uploadInfo.LicenseNoU8.c_str(), uploadInfo.LicenseColor, uploadInfo.confidence, uploadInfo.LPRTime.c_str(), uploadInfo.BigLicenseLen, uploadInfo.SmaLicenseLen);
    
    // 设置车牌识别结果为成功
    uploadInfo.LPRResult = true;

	// 通知条件变量等待所有线程
    UploadHttpClient* upClient = UploadHttpClient::getInstance();
    
    upClient->PushLPRData1(uploadInfo);

    upClient->PushLPRData2(uploadInfo);

    upClient->PushLPRData3(uploadInfo);
    
	return ;
}