#include "UploadHttpClient.h"
#include "Log_Message.h"

#define STATE_TI 5*60           // 状态上传时间间隔     单位（秒）
#define DELETE_CHECK_TI 10      // 检测删除数据时间间隔 单位（秒)
#define TIMEOUT_TI 60           // 判断数据超时时间间隔 单位（秒）

// 等待公共车牌结构体的条件变量通知
bool UploadHttpClient::waitingOneCV(void)
{
    LPR_Mng* pLPR_Mng = LPR_Mng::getInstance();
    mutex* pUploadMutex = pLPR_Mng->getUploadMutex();
    condition_variable *pUploadCV = pLPR_Mng->getUploadCV();

	std::unique_lock<mutex> lock(*pUploadMutex);
	std::cv_status status = pUploadCV->wait_for(lock,std::chrono::milliseconds(1*1000));  // 等待1秒
	if(status == std::cv_status::timeout){
		// log_message(ERROR,"条件变量等待超时");
		return false;
    }
	return true;
}
// 上传流水和图片数据线程
void LPRDataThreadFun(UploadHttpClient* upClient)
{
	log_message(INFO,"LPRDataThreadFun start!");
	bool ret;
	LPR_Mng* pLPR_Mng = LPR_Mng::getInstance();
	LPR_Info* pLPR_Info = pLPR_Mng->getUploadInfo();
	while(upClient->uploadFlag)
	{
		if(pLPR_Info->LPRResult == true){
			upClient->UploadOneLPRData();
			continue;
		}
		// log_message(INFO,"waitingOneCV...");
		// // true则等到了，false则等待超时
		ret = upClient->waitingOneCV();

		if(ret){
			// 等待到了条件变量，则发送当前车型数据
			upClient->UploadOneLPRData();
		}
		else{
			// 等待条件变量超时，则判断为空闲，空闲时间将积压的车型数据上传
			upClient->UploadStockLPRData();
		}
	}
	log_message(INFO,"LPRDataThreadFun stop...");
}
// 定时上传状态信息线程
void StateThreadFun(UploadHttpClient* upClient)
{
	log_message(INFO,"StateThreadFun start!");
	time_t time_now,time_pre;
	if(upClient->SendBaseInfo()==false){
		log_message(ERROR,"First SendBaseInfo failed!");
	}
	if(upClient->SendState()==false)
	{
		log_message(ERROR,"First SendState failed!");
	}
	time_pre = time(NULL);
	while(upClient->uploadFlag)
	{
		sleep(1);
		time_now = time(NULL);
		if(time_now %86400 <2)	//每天零点上传基础数据
		{
			upClient->SendBaseInfo();
		}
		if(time_now-time_pre > STATE_TI)	// 单位秒
		{
			upClient->SendState();
			time_pre = time_now;
		}

	}
	log_message(INFO,"StateThreadFun stop...");
}
// 定时遍历容器，删除超时数据线程
void DeleteThreadFun(UploadHttpClient* upClient)
{
	log_message(INFO,"DeleteThreadFun start!");
	time_t time_now,time_pre;
	time_pre = time(NULL);
	usleep(500*1000);
	while(upClient->uploadFlag)
	{
		usleep(1000*1000);
		time_now = time(NULL);
		if(time_now-time_pre > DELETE_CHECK_TI)	// 单位秒
		{
			upClient->ClearTimeoutData();
			time_pre = time_now;
		}
	}
	log_message(INFO,"DeleteThreadFun stop...");
}
// 上传当前接收到的车牌数据给车道系统
void UploadHttpClient::UploadOneLPRData()
{
	printf("UploadOneLPRData\n");
	bool ret;
	LPR_Mng* pLPR_Mng = LPR_Mng::getInstance();
	string picId = GetPicId();
	mutex* pUploadMute = pLPR_Mng->getUploadMutex(); 
	std::lock_guard<std::mutex> lock(*pUploadMute);
	LPR_Info* pLPR_Info = pLPR_Mng->getUploadInfo();
	
	ret = SendFlowingInfo(picId,pLPR_Info);
	if(ret){
		ret = SendImgInfo(picId,pLPR_Info);
	}
	// 三次发送失败，判断为网络连接失败/发送超时，然后存储
	if(!ret)
		PushVehData(*pLPR_Info);
	// printf("%s:%d\n",__FILE__,__LINE__);
	pLPR_Mng->clearUploadInfo();
	return ;
}
// 上传积压的车牌数据给车道系统
void UploadHttpClient::UploadStockLPRData()
{
	bool ret;
	string picId = GetPicId();
	std::lock_guard<std::mutex> lock(vectorMutex);
	if(LPR_Vector.empty())
		return;

	log_message(INFO,"UploadStockLPRData");
	LPR_Info* pLPR_Info = &(LPR_Vector.back());
	ret = SendFlowingInfo(picId,pLPR_Info);
	if(ret){
		ret = SendImgInfo(picId,pLPR_Info);
	}
	// 如果发送成功则从容器中删除
	if(ret)
		LPR_Vector.pop_back();

	return ;
}
// 清除超时数据
void UploadHttpClient::ClearTimeoutData()
{
	std::lock_guard<std::mutex> lock(vectorMutex);
	// log_message(INFO,"ClearTimeoutData start. LPR_Vector.size：%d",LPR_Vector.size());
	time_t curTime = time(NULL);
    for (vector<LPR_Info>::iterator iter = LPR_Vector.begin(); iter != LPR_Vector.end();) {
        if (curTime - iter->uploadTime > TIMEOUT_TI) { // 单位秒
			log_message(INFO,"ClearTimeoutData:%s",iter->LicenseNoU8.c_str());
            iter = LPR_Vector.erase(iter);
        } else {
            iter++;
        }
    }
	// log_message(INFO,"结束遍历清除超时数据,容器元素数量：%d",vehVector.size());
} 
// 上传车牌数据到容器
bool UploadHttpClient::PushVehData(const LPR_Info& vehData)
{
	std::lock_guard<std::mutex> lock(vectorMutex);
	LPR_Vector.push_back(vehData);
	// printf("%s:%d\n",__FILE__,__LINE__);
	return true;
}
