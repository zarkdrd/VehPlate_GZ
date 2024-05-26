/*************************************************************************
    > File Name: src/main.cpp
    > Author: ARTC
    > Descripttion:
    > Created Time: 2023-10-30
 ************************************************************************/

#if 1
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
	
	// 第一次初始化即启动 上传车牌识别数据设备
	UploadHttpClient* pUploadClient = UploadHttpClient::getInstance();

	while(1){
		sleep(10);
	}

	pLPR_Mng->stopLPRMng();
	return 0;
}
#else

#include <iostream>  
#include <iomanip>  
#include <sstream>  
#include <openssl/md5.h>  
  
std::string md5_string2(const std::string& s) {  
    // 创建一个MD5_CTX上下文  
    MD5_CTX c;  
    // 初始化MD5上下文  
    MD5_Init(&c);  
    // 更新需要加密的数据  
    MD5_Update(&c, s.c_str(), s.length());  
    // 完成MD5计算，获取结果  
    unsigned char md[MD5_DIGEST_LENGTH];  
    MD5_Final(md, &c);  
  
    // 将结果转换为32位大写字符串  
    std::stringstream ss;  
    for(int i = 0; i < MD5_DIGEST_LENGTH; i++) {  
        ss << std::hex << std::uppercase << std::setw(2) << std::setfill('0') << (int)md[i];  
    }  
    return ss.str();  
}  

int main() {  
	std::string input = R"(bizContent=[{"cameraNum":"101","gantryId":"2005001","ipAddress":"192.168.1.56"}]&encryptType=NONE&signType=MD5&timestamp=2023-03-29T04:15:50&version=V1.00&filname=INIT_VIUINIT_REQ_2005001101_20230329041550167.json)";
	std::string md5_hash = md5_string2(input);
	std::cout << "MD5 Hash of \"" << input << "\": " << md5_hash << std::endl;  
    return 0;  
}

#endif