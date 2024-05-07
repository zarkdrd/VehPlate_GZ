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

LPR_Mng LPR_Mng::instance;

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
            printf("cfg error!\n");
        }
        
        printf("ready to recv image!\n");
        
        // sendCmd(client, triggerIVSResult);
        sendIOCtl(client,IO_OUT1, IO_OUT_SQUARE_HIGH);
        // 套接字循环接收数据
        socketLoop(client,&pLPRMng->connetFlag);

        printf("recv error code :%d\n", getLastError());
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
}
/*启动车牌识别设备*/
int  LPR_Mng::startLPRMng()
{
    connetFlag = true;
    t = new std::thread(LPRDeviceThread,this);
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
    
	m_uploadInfo.LPRResult = false;           
	m_uploadInfo.CapturePictureData.clear();
	m_uploadInfo.AdjustTimeResult = false;   
	m_uploadInfo.SetOsdResult = false;       
	m_uploadInfo.ClearOsdResult = false;     
	m_uploadInfo.RtspUrl.clear();          
	m_uploadInfo.RestartCameraResult = false;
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
// /*发送触发图片抓拍指令*/
// void LPR_Mng::sendCaptureCmd(void)
// {
//     if(m_clientSocket == -1)
//         printf("sendCmd error:TCP client disconnect...\n");
//     static const char get_snapshot[] = "{\n"
// 						"\"cmd\":\"get_snapshot\",\n"
//                         "\"id\":\"123456\"\n"						
// 						"}";
//     sendCmd(m_clientSocket, get_snapshot);

// }
// /*发送校时指令*/
// void LPR_Mng::sendAdjustTimeCmd(string timeStr)
// {
//     if(m_clientSocket == -1)
//         printf("sendCmd error:TCP client disconnect...\n");
//     char set_time[128] = {0};
//     snprintf(set_time,sizeof(set_time),"{\n"
// 						"\"cmd\":\"set_time\",\n"
//                         "\"id\":\"132156\",\n"
//                         "\"timestring\":\"%s\"\n"						
// 						"}",timeStr.c_str());
//     sendCmd(m_clientSocket, set_time);

// }
// /*发送设置相机字符叠加内容指令*/
// void LPR_Mng::sendSetOsdCmd(int lineNum, std::string &osdInfo)
// {
//     if(m_clientSocket == -1)
//         printf("sendCmd error:TCP client disconnect...\n");
//     if(osdInfo.length()>256){
//         printf("osdInfo too loog: osdInfo.length()=%d\n",osdInfo.length());
//         return ;
//     }
//     static string osdBsae64_1,osdBsae64_2,osdBsae64_3,osdBsae64_4/*,osdBsae64_5,osdBsae64_6*/;
//     char set_osd_para[2048] = {0};
//     char osdInfoBsae64[512] = {0};
//     base64_encode((char *)osdInfo.c_str(),osdInfoBsae64,osdInfo.length());

//     switch (lineNum)
//     {
//     case 1:
//         osdBsae64_1 = osdInfoBsae64;    break;
//     case 2:
//         osdBsae64_2 = osdInfoBsae64;    break;
//     case 3:
//         osdBsae64_3 = osdInfoBsae64;    break;
//     case 4:
//         osdBsae64_4 = osdInfoBsae64;    break;
//     // case 5:
//     //     osdBsae64_5 = osdInfoBsae64;    break;
//     // case 6:
//     //     osdBsae64_6 = osdInfoBsae64;    break;
//     default:
//         break;
//     }

//     snprintf(set_osd_para,sizeof(set_osd_para),"{"
//                         "\"cmd\": \"set_osd_para\","
//                         "\"body\": {"
//                             "\"osd_type\": 1,"
//                             "\"user_osd\": {"
//                             "\"user_osd_param\": ["
//                                 "{"
//                                 "\"id\": 1,"
//                                 "\"display\": 1,"
//                                 "\"color\": 0,"
//                                 "\"front_size\": 3,"
//                                 "\"text\": \"%s\""
//                                 "},"
//                                 "{"
//                                 "\"id\": 2,"
//                                 "\"display\": 1,"
//                                 "\"color\": 0,"
//                                 "\"front_size\": 3,"
//                                 "\"text\": \"%s\""
//                                 "},"
//                                 "{"
//                                 "\"id\": 3,"
//                                 "\"display\": 1,"
//                                 "\"color\": 0,"
//                                 "\"front_size\": 3,"
//                                 "\"text\": \"%s\""
//                                 "},"
//                                 "{"
//                                 "\"id\": 4,"
//                                 "\"display\": 1,"
//                                 "\"color\": 0,"
//                                 "\"front_size\": 3,"
//                                 "\"text\": \"%s\""
//                                 "}"
//                                 // "{"
//                                 // "\"id\": 4,"
//                                 // "\"display\": 1,"
//                                 // "\"color\": 0,"
//                                 // "\"front_size\": 3,"
//                                 // "\"text\": \"%s\""
//                                 // "},"
//                                 // "{"
//                                 // "\"id\": 5,"
//                                 // "\"display\": 1,"
//                                 // "\"color\": 0,"
//                                 // "\"front_size\": 3,"
//                                 // "\"text\": \"%s\""
//                                 // "}"
//                             "],"
//                             "\"x_pos\": 20,"
//                             "\"y_pos\": 50"
//                             "}"
//                         "}"
//                     "}",osdBsae64_1.c_str(),osdBsae64_2.c_str(),osdBsae64_3.c_str(),\
//                     osdBsae64_4.c_str());

//     // printf("%s\n",set_osd_para);
//     sendCmd(m_clientSocket, set_osd_para);
// }
// /*发送清除相机字符叠加内容指令*/
// void LPR_Mng::sendClearOsdCmd(void)
// {
//     if(m_clientSocket == -1)
//         printf("sendCmd error:TCP client disconnect...\n");
//     char set_osd_para[512] = {0};
//     snprintf(set_osd_para,sizeof(set_osd_para),"{"
//                         "\"cmd\": \"set_osd_para\","
//                         "\"body\": {"
//                             "\"osd_type\": 1,"
//                             "\"user_osd\": {"
//                             "\"user_osd_param\": ["
//                               "{"
//                                 "\"id\": 0,"
//                                 "\"display\": 0,"
//                                 "\"color\": 0,"
//                                 "\"front_size\": 3,"
//                                 "\"text\": \"\""
//                               "},"
//                               "{"
//                                 "\"id\": 1,"
//                                 "\"display\": 0,"
//                                 "\"color\": 0,"
//                                 "\"front_size\": 3,"
//                                 "\"text\": \"\""
//                               "},"
//                               "{"
//                                 "\"id\": 2,"
//                                 "\"display\": 0,"
//                                 "\"color\": 0,"
//                                 "\"front_size\": 3,"
//                                 "\"text\": \"\""
//                               "},"
//                               "{"
//                                 "\"id\": 3,"
//                                 "\"display\": 0,"
//                                 "\"color\": 0,"
//                                 "\"front_size\": 3,"
//                                 "\"text\": \"\""
//                               "}"
//                             //   "{"
//                             //     "\"id\": 4,"
//                             //     "\"display\": 0,"
//                             //     "\"color\": 0,"
//                             //     "\"front_size\": 3,"
//                             //     "\"text\": \"\""
//                             //   "}"
//                             "],"
//                             "\"x_pos\": 10,"
//                             "\"y_pos\": 10"
//                             "}"
//                         "}"
//                     "}");
//     sendCmd(m_clientSocket, set_osd_para);
// }
// /*发送获取rtsp视频流URL地址指令*/
// void LPR_Mng::sendGetRtspUrlCmd(void)
// {
//     if(m_clientSocket == -1)
//         printf("sendCmd error:TCP client disconnect...\n");
//     static const char get_rtsp_uri[] = "{\n"
// 						"\"cmd\":\"get_rtsp_uri\",\n"
//                         "\"id\":\"132156\"\n"						
// 						"}";
//     sendCmd(m_clientSocket, get_rtsp_uri);
// }
// /*发送重新启动相机指令*/
// void LPR_Mng::sendRestartCameraCmd(void)
// {
//     if(m_clientSocket == -1)
//         printf("sendCmd error:TCP client disconnect...\n");
//     static const char reboot_dev[] = "{\n"
// 						"\"cmd\":\"reboot_dev\",\n"		
//                         "\"id\":\"132156\"\n"				
// 						"}";
//     sendCmd(m_clientSocket, reboot_dev);
// }

/*上传车牌识别结果*/
void LPR_Mng::uploadLPRResult(char *jsonStr,char *bigImage,int bigImageSize,char *smallImage,int smallImageSize)
{
	// 自动管理锁，出作用域解锁
    std::unique_lock<mutex> lck(m_uploadMutex);
	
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
        m_uploadInfo.LPRTime = strtmp;
        // log_message(INFO, "m_uploadInfo.LPRTime:%s", m_uploadInfo.LPRTime.c_str());
    } else {
        clearUploadInfo();
        log_message(ERROR,"timeString isn't String");
        return ;
    }

    cJSON *PlateResult = cJSON_GetObjectItem(json_root, "PlateResult");
    if (cJSON_IsObject(PlateResult)) {
        // 车牌号码(2312要转UTF-8发websocket)
        cJSON *license = cJSON_GetObjectItem(PlateResult, "license");
        if (cJSON_IsString(license, "license")) {
			char LicenseNoU8buf[16] = {0};
            int iRet = charset_convert_GB2312_TO_UTF8(license->valuestring,\
            strlen(license->valuestring), LicenseNoU8buf, 16);
            if (iRet == -1) {
                log_message(ERROR, "license change UTF8 :%s error", license->valuestring);
                return ;
            }
			m_uploadInfo.LicenseNoU8 = LicenseNoU8buf;
            // log_message(INFO, "m_uploadInfo.LicenseNoU8:%s", m_uploadInfo.LicenseNoU8.c_str());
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
                m_uploadInfo.LicenseColor = 0; // 蓝色
                break;
            case LC_YELLOW:
                m_uploadInfo.LicenseColor = 1; // 黄色
                break;
            case LC_BLACK:
                m_uploadInfo.LicenseColor = 2; // 黑色
                break;
            case LC_WHITE:
                m_uploadInfo.LicenseColor = 3; // 白色
                break;
            case LC_GREEN:
                m_uploadInfo.LicenseColor = 4; // 绿色
                break;
            // case LC_YELLOW_GREEN:
            //     m_uploadInfo.LicenseColor = 5; // 黄绿色
            //     break;
            default:
                m_uploadInfo.LicenseColor = 9; // 未确定
                break;
            }
        } else {
            clearUploadInfo();
            log_message(ERROR,"colorType isn't Number");
            return ;
        }
        // log_message(INFO, "m_uploadInfo.LicenseColor:%d", m_uploadInfo.LicenseColor);

        // 车牌识别可信度
        cJSON *confidence = cJSON_GetObjectItem(PlateResult, "confidence");
        if (cJSON_IsNumber(confidence, "confidence")){
            m_uploadInfo.confidence = confidence->valueint;
        }else {
            clearUploadInfo();
            log_message(ERROR,"confidence isn't Number");
            return ;
        }
        // log_message(INFO, "m_uploadInfo.confidence:%d", m_uploadInfo.confidence);
    }

    char *bigBase64Image = new char[1000*1024];
    char *smallBase64Image = new char[500*1024];
    printf("bigImageSize = %d,smallImageSize = %d\n",bigImageSize,smallImageSize);
    base64_encode(bigImage,bigBase64Image,bigImageSize);
    base64_encode(smallImage,smallBase64Image,smallImageSize);

    m_uploadInfo.BigLicenseImage = bigBase64Image;
    m_uploadInfo.SmaLicenseImage = smallBase64Image;
    m_uploadInfo.BigLicenseLen = strlen(bigBase64Image);
    m_uploadInfo.SmaLicenseLen = strlen(smallBase64Image);

    // log_message(INFO, "m_uploadInfo.BigLicenseLen:%d", m_uploadInfo.BigLicenseLen);
    // log_message(INFO, "m_uploadInfo.SmaLicenseLen:%d", m_uploadInfo.SmaLicenseLen);

    delete[] bigBase64Image;
    delete[] smallBase64Image;
    
    if(smallImageSize != 0){
        unsigned long binImageSize = 500*1024;
        char *binImage = new char[500*1024];
        char *binImageBase64 = new char[500*1024*2];

        // 转二值化图片
        genBinaryImg(smallImage,smallImageSize,binImage,&binImageSize);
        // printf("binImageSize = %ld\n",binImageSize);
        base64_encode(binImage,binImageBase64,binImageSize);

        // saveImage(binImage,binImageSize,"binImage");
        m_uploadInfo.SmaLicenseBinImage = binImageBase64;
        // log_message(INFO, "m_uploadInfo.SmaLicenseBinImageLen:%d", m_uploadInfo.SmaLicenseBinImage.length());

        delete[] binImage;
        delete[] binImageBase64;
    }

    // 尝试保存图片
    if(m_uploadInfo.BigLicenseImage.length() != 0){
        Encoded_WritePhotoFile("BigImge.jpg",m_uploadInfo.BigLicenseImage);
    }
    if(m_uploadInfo.SmaLicenseImage.length() != 0){
        Encoded_WritePhotoFile("SmaImge.jpg",m_uploadInfo.SmaLicenseImage);
    }
    if(m_uploadInfo.SmaLicenseBinImage.length() != 0){
        Encoded_WritePhotoFile("BinImge.jpg",m_uploadInfo.SmaLicenseBinImage);
    }
    // 设置车牌识别结果为成功
    m_uploadInfo.LPRResult = true;

	// 通知条件变量等待所有线程
    printf("m_uploadCV.notify_all()\n");
	m_uploadCV.notify_all();

	return ;
}
// /*上传抓拍图片数据*/
// void LPR_Mng::uploadCapturePicture(char *jsonStr)
// {
//     // printf("%s:%d\n",__FILE__,__LINE__);
//     // 自动管理锁，出作用域解锁
//     std::unique_lock<mutex> lck(m_uploadMutex);

//     // 判断JSON数据有无解析成功
//     cJSON *json_root = cJSON_Parse(jsonStr);
//     if (json_root == NULL) {
//         // 解析失败
//         log_message(ERROR, "JSON parsing failed!");
//         return ;
//     }

//     cJSON *state_code = cJSON_GetObjectItem(json_root,"state_code");
//     if(cJSON_IsNumber(state_code,"state_code")){
//         if(state_code->valueint != 200){
//             log_message(ERROR, "抓拍图片指令响应结果失败!");
//             return ;
//         }      
//     }else{
//         return ;
//     }

//     cJSON *imgdata = cJSON_GetObjectItem(json_root,"imgdata");
//     if(cJSON_IsString(imgdata,"imgdata")){
//         m_uploadInfo.CapturePictureData = imgdata->valuestring;
//     }else{
//         return ;
//     }

//     if(m_uploadInfo.CapturePictureData.length() != 0){
//         Encoded_WritePhotoFile("CaptureImage.jpg",m_uploadInfo.CapturePictureData);
//     }
// 	//通知条件变量等待所有线程
// 	m_uploadCV.notify_all();
// }
// /*上传校时结果*/
// void LPR_Mng::uploadAdjustTimeResult(char *jsonStr)
// {

//     // 自动管理锁，出作用域解锁
//     std::unique_lock<mutex> lck(m_uploadMutex);

//     // 判断JSON数据有无解析成功
//     cJSON *json_root = cJSON_Parse(jsonStr);
//     if (json_root == NULL) {
//         // 解析失败
//         log_message(ERROR, "JSON parsing failed!");
//         return ;
//     }

//     cJSON *state_code = cJSON_GetObjectItem(json_root,"state_code");
//     if(cJSON_IsNumber(state_code,"state_code")){
//         if(state_code->valueint != 200){
//             log_message(ERROR, "校时指令响应结果--失败!");
//             return ;
//         }else{
//             m_uploadInfo.AdjustTimeResult = true;
//         }      
//     }else{
//         return ;
//     }

// 	//通知条件变量等待所有线程
// 	m_uploadCV.notify_all();
// }
// /*上传设置相机字符叠加内容结果*/
// void LPR_Mng::uploadSetOsdResult(char *jsonStr)
// {
//     // 自动管理锁，出作用域解锁
//     std::unique_lock<mutex> lck(m_uploadMutex);

//     // 判断JSON数据有无解析成功
//     cJSON *json_root = cJSON_Parse(jsonStr);
//     if (json_root == NULL) {
//         // 解析失败
//         log_message(ERROR, "JSON parsing failed!");
//         return ;
//     }

//     cJSON *state_code = cJSON_GetObjectItem(json_root,"state_code");
//     if(cJSON_IsNumber(state_code,"state_code")){
//         if(state_code->valueint != 200){
//             log_message(ERROR, "设置相机字符叠加内容指令响应结果--失败!");
//             return ;
//         }else{
//             m_uploadInfo.SetOsdResult = true;
//             m_uploadInfo.ClearOsdResult = true;
//         }      
//     }else{
//         return ;
//     }

// 	//通知条件变量等待所有线程
// 	m_uploadCV.notify_all();
// }
// // /*上传清除相机字符叠加内容结果*/
// // void LPR_Mng::uploadClearOsdResult(char *jsonStr)
// // {
// //     // 自动管理锁，出作用域解锁
// //     std::unique_lock<mutex> lck(m_uploadMutex);
// //     // 判断JSON数据有无解析成功
// //     cJSON *json_root = cJSON_Parse(jsonStr);
// //     if (json_root == NULL) {
// //         // 解析失败
// //         log_message(ERROR, "JSON parsing failed!");
// //         return ;
// //     }
// // 
// //     cJSON *state_code = cJSON_GetObjectItem(json_root,"state_code");
// //     if(cJSON_IsNumber(state_code,"state_code")){
// //         if(state_code->valueint != 200){
// //             log_message(ERROR, "清除相机字符叠加内容指令响应结果--失败!");
// //             return ;
// //         }else{
// //             m_uploadInfo.ClearOsdResult = true;
// //         }      
// //     }else{
// //         return ;
// //     }
// // 	//通知条件变量等待所有线程
// // 	m_uploadCV.notify_all();
// // }
// /*上传RTSP视频流地址*/
// void LPR_Mng::uploadRtspUrl(char *jsonStr)
// {
//     // 自动管理锁，出作用域解锁
//     std::unique_lock<mutex> lck(m_uploadMutex);
//     // 判断JSON数据有无解析成功
//     cJSON *json_root = cJSON_Parse(jsonStr);
//     if (json_root == NULL) {
//         // 解析失败
//         log_message(ERROR, "JSON parsing failed!");
//         return ;
//     }

//     cJSON *state_code = cJSON_GetObjectItem(json_root,"state_code");
//     if(cJSON_IsNumber(state_code,"state_code")){
//         if(state_code->valueint != 200){
//             log_message(ERROR, "获取RTSP视频流地址指令响应结果--失败!");
//             return ;
//         }      
//     }else{
//         return ;
//     }

//     cJSON *uri = cJSON_GetObjectItem(json_root,"uri");
//     if(cJSON_IsString(uri,"uri")){
//         m_uploadInfo.RtspUrl = uri->valuestring;
//         // log_message(INFO,"m_uploadInfo.RtspUrl:%s",m_uploadInfo.RtspUrl.c_str());
//     }else{
//         return ;
//     }

// 	//通知条件变量等待所有线程
// 	m_uploadCV.notify_all();
// }
// /*上传重启相机指令结果*/
// void LPR_Mng::uploadRestartCameraResult(char *jsonStr)
// {
//     // 自动管理锁，出作用域解锁
//     std::unique_lock<mutex> lck(m_uploadMutex);

//     // 判断JSON数据有无解析成功
//     cJSON *json_root = cJSON_Parse(jsonStr);
//     if (json_root == NULL) {
//         // 解析失败
//         log_message(ERROR, "JSON parsing failed!");
//         return ;
//     }

//     cJSON *state_code = cJSON_GetObjectItem(json_root,"state_code");
//     if(cJSON_IsNumber(state_code,"state_code")){
//         if(state_code->valueint != 200){
//             log_message(ERROR, "重启相机指令响应结果--失败!");
//             return ;
//         }else{
//             m_uploadInfo.RestartCameraResult = true;
//         }      
//     }else{
//         return ;
//     }

// 	//通知条件变量等待所有线程
// 	m_uploadCV.notify_all();
// }
