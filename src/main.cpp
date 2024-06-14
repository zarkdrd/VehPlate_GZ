/*************************************************************************
    > File Name: src/main.cpp
    > Author: ARTC
    > Descripttion:
    > Created Time: 2023-10-30
 ************************************************************************/

#include "Signal.h"
#include "Log_Message.h"
#include "auto_version.h"
#include "LPR_Mng.h"
#include "UploadHttpClient.h"
#include "GetConfigParam.h"

int main(void)
{
    string logPath = GetLogPath();
	LOG_INIT(logPath.c_str());
    
	create_signal_capture();
	log_message(INFO, "============= Soft version:%s  Compile Time: %s =============", VERSION, COMPILEDATE);

	// 第一次初始化即启动 接收车牌识别数据设备
	LPR_Mng* pLPR_Mng = LPR_Mng::getInstance();
	
	// 第一次初始化即启动 上传车牌识别数据客户端
	UploadHttpClient* pUploadClient = UploadHttpClient::getInstance();

	while(1){
		sleep(10);
	}

	pLPR_Mng->stopLPRMng();
	return 0;
}
