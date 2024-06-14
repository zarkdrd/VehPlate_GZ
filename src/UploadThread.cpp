#include "UploadHttpClient.h"
#include "Log_Message.h"

#define STATE_TI 5*60           // 状态上传时间间隔     单位（秒）
#define DELETE_CHECK_TI 10      // 检测删除数据时间间隔 单位（秒)

// 等待条件变量通知
bool UploadHttpClient::waitingCV1(void)
{
	std::unique_lock<mutex> lock(vectorMutex1);
	std::cv_status status = LPR_CV1.wait_for(lock,std::chrono::milliseconds(1*1000));  // 等待1秒
	if(status == std::cv_status::timeout){
		// log_message(ERROR,"条件变量等待超时");
		return false;
    }
	return true;
}
bool UploadHttpClient::waitingCV2(void)
{
	std::unique_lock<mutex> lock(vectorMutex2);
	std::cv_status status = LPR_CV2.wait_for(lock,std::chrono::milliseconds(1*1000));  // 等待1秒
	if(status == std::cv_status::timeout){
		// log_message(ERROR,"条件变量等待超时");
		return false;
    }
	return true;
}
bool UploadHttpClient::waitingCV3(void)
{
	std::unique_lock<mutex> lock(vectorMutex3);
	std::cv_status status = LPR_CV3.wait_for(lock,std::chrono::milliseconds(1*1000));  // 等待1秒
	if(status == std::cv_status::timeout){
		// log_message(ERROR,"条件变量等待超时");
		return false;
    }
	return true;
}
// 上传数据给服务器1线程
void LPRDataThreadFun1(UploadHttpClient* upClient)
{
	log_message(INFO,"LPRDataThreadFun1 start!");
	bool ret;
	time_t time_now,time_pre;
	upClient->SendReqInit(upClient->m_RemoteHost1);		// 循环发送初始化
	if(upClient->threadFlag && upClient->SendBaseInfo(upClient->m_RemoteHost1)==false){
		log_message(WARN,"First SendBaseInfo to %s failed!",upClient->m_RemoteHost1.c_str());
	}
	if(upClient->threadFlag && upClient->SendState(upClient->m_RemoteHost1)==false){
		log_message(WARN,"First SendState to %s failed!",upClient->m_RemoteHost1.c_str());
	}else if(upClient->threadFlag){
		log_message(INFO,"First SendState to %s success!",upClient->m_RemoteHost1.c_str());
	}
	
	time_pre = time(NULL);
	while(upClient->threadFlag)
	{
		// log_message(INFO,"waitingOneCV...");
		// // true则等到了，false则等待超时
		ret = upClient->waitingCV1();
		upClient->UploadLPRDataToServer1();

		time_now = time(NULL);
		if(time_now %86400 <2)	//每天零点上传基础数据
		{
			upClient->SendBaseInfo(upClient->m_RemoteHost1);
		}
		if(time_now-time_pre > STATE_TI)	// 单位秒
		{
			upClient->SendState(upClient->m_RemoteHost1);
			time_pre = time_now;
		}
	}
	log_message(INFO,"LPRDataThreadFun1 stop...");
}
// 上传数据给服务器2线程
void LPRDataThreadFun2(UploadHttpClient* upClient)
{
	log_message(INFO,"LPRDataThreadFun2 start!");
	bool ret;
	time_t time_now,time_pre;
	upClient->SendReqInit(upClient->m_RemoteHost2);		// 循环发送初始化
	if(upClient->threadFlag && upClient->SendBaseInfo(upClient->m_RemoteHost2)==false){
		log_message(WARN,"First SendBaseInfo to %s failed!",upClient->m_RemoteHost2.c_str());
	}
	if(upClient->threadFlag && upClient->SendState(upClient->m_RemoteHost2)==false){
		log_message(WARN,"First SendState to %s failed!",upClient->m_RemoteHost2.c_str());
	}else if(upClient->threadFlag){
		log_message(INFO,"First SendState to %s success!",upClient->m_RemoteHost2.c_str());
	}

	time_pre = time(NULL);
	while(upClient->threadFlag)
	{
		// log_message(INFO,"waitingOneCV...");
		// // true则等到了，false则等待超时
		ret = upClient->waitingCV2();
		upClient->UploadLPRDataToServer2();

		time_now = time(NULL);
		if(time_now %86400 <2)	//每天零点上传基础数据
		{
			upClient->SendBaseInfo(upClient->m_RemoteHost2);
		}
		if(time_now-time_pre > STATE_TI)	// 单位秒
		{
			upClient->SendState(upClient->m_RemoteHost2);
			time_pre = time_now;
		}
	}
	log_message(INFO,"LPRDataThreadFun2 stop...");
}
// 上传数据给服务器3线程
void LPRDataThreadFun3(UploadHttpClient* upClient)
{
	log_message(INFO,"LPRDataThreadFun3 start!");
	bool ret;
	time_t time_now,time_pre;
	upClient->SendReqInit(upClient->m_RemoteHost3);		// 循环发送初始化
	if(upClient->threadFlag && upClient->SendBaseInfo(upClient->m_RemoteHost3)==false){
		log_message(WARN,"First SendBaseInfo to %s failed!",upClient->m_RemoteHost3.c_str());
	}
	if(upClient->threadFlag && upClient->SendState(upClient->m_RemoteHost3)==false){
		log_message(WARN,"First SendState to %s failed!",upClient->m_RemoteHost3.c_str());
	}else if(upClient->threadFlag){
		log_message(INFO,"First SendState to %s success!",upClient->m_RemoteHost3.c_str());
	}

	time_pre = time(NULL);
	while(upClient->threadFlag)
	{
		// log_message(INFO,"waitingOneCV...");
		// // true则等到了，false则等待超时
		ret = upClient->waitingCV3();
		upClient->UploadLPRDataToServer3();

		time_now = time(NULL);
		if(time_now %86400 <2)	//每天零点上传基础数据
		{
			upClient->SendBaseInfo(upClient->m_RemoteHost3);
		}
		if(time_now-time_pre > STATE_TI)	// 单位秒
		{
			upClient->SendState(upClient->m_RemoteHost3);
			time_pre = time_now;
		}
	}
	log_message(INFO,"LPRDataThreadFun3 stop...");
}

// 定时遍历容器，删除超时数据线程
void DeleteThreadFun(UploadHttpClient* upClient)
{
	log_message(INFO,"DeleteThreadFun start!");
	time_t time_now,time_pre;
	time_pre = time(NULL);
	usleep(300*1000);
	while(upClient->threadFlag)
	{
		usleep(1000*1000);
		time_now = time(NULL);
		if(time_now-time_pre > DELETE_CHECK_TI)	// 单位秒
		{
			upClient->ClearTimeoutData(upClient->m_RemoteHost1);
			upClient->ClearTimeoutData(upClient->m_RemoteHost2);
			upClient->ClearTimeoutData(upClient->m_RemoteHost3);
			time_pre = time_now;
		}
	}
	log_message(INFO,"DeleteThreadFun stop...");
}
// 上传容器的车牌数据给车道系统
void UploadHttpClient::UploadLPRDataToServer1()
{
	bool ret;
	vectorMutex1.lock();
	if(LPR_Vector1.empty()){
		vectorMutex1.unlock();
		return;
	}

	LPR_Info LPR_Info_Tmp = LPR_Vector1.back();
	vectorMutex1.unlock();

	string picId = GetPicId(m_RemoteHost1);
	log_message(INFO,"send to %s's picId:%s",m_RemoteHost1.c_str(),picId.c_str());

	// log_message(INFO,"UploadLPRDataToServer1 %s",LPR_Info_Tmp.LicenseNoU8.c_str());
	ret = SendFlowingInfo(m_RemoteHost1,picId,&LPR_Info_Tmp);
	if(ret){
		ret = SendImgInfo(m_RemoteHost1,picId,&LPR_Info_Tmp);
	}

	// 如果发送成功则从容器中删除
	if(ret){
		vectorMutex1.lock();
		LPR_Vector1.pop_back();
		vectorMutex1.unlock();
	}
		
	return ;
}
void UploadHttpClient::UploadLPRDataToServer2()
{
	bool ret;

	vectorMutex2.lock();
	if(LPR_Vector2.empty()){
		vectorMutex2.unlock();
		return;
	}
	LPR_Info LPR_Info_Tmp = LPR_Vector2.back();
	vectorMutex2.unlock();

	string picId = GetPicId(m_RemoteHost2);
	log_message(INFO,"send to %s's picId:%s",m_RemoteHost2.c_str(),picId.c_str());

	// log_message(INFO,"UploadLPRDataToServer2 %s",LPR_Info_Tmp.LicenseNoU8.c_str());
	ret = SendFlowingInfo(m_RemoteHost2,picId,&LPR_Info_Tmp);
	if(ret){
		ret = SendImgInfo(m_RemoteHost2,picId,&LPR_Info_Tmp);
	}

	// 如果发送成功则从容器中删除
	if(ret){
		vectorMutex2.lock();
		LPR_Vector2.pop_back();
		vectorMutex2.unlock();
	}
		
	return ;
}
void UploadHttpClient::UploadLPRDataToServer3()
{
	bool ret;

	vectorMutex3.lock();
	if(LPR_Vector3.empty()){
		vectorMutex3.unlock();
		return;
	}
	LPR_Info LPR_Info_Tmp = LPR_Vector3.back();
	vectorMutex3.unlock();

	string picId = GetPicId(m_RemoteHost3);
	log_message(INFO,"send to %s's picId:%s",m_RemoteHost3.c_str(),picId.c_str());
	
	// log_message(INFO,"UploadLPRDataToServer3 %s",LPR_Info_Tmp.LicenseNoU8.c_str());
	ret = SendFlowingInfo(m_RemoteHost3,picId,&LPR_Info_Tmp);
	if(ret){
		ret = SendImgInfo(m_RemoteHost3,picId,&LPR_Info_Tmp);
	}

	// 如果发送成功则从容器中删除
	if(ret){
		vectorMutex3.lock();
		LPR_Vector3.pop_back();
		vectorMutex3.unlock();
	}
		
	return ;
}

// 清除超时数据
void UploadHttpClient::ClearTimeoutData(string& remoteHost)
{
	std::vector<LPR_Info>* pLPR_Vector;
	std::mutex* pVectorMutex;
	if(remoteHost == m_RemoteHost1){
		pLPR_Vector = &LPR_Vector1;
		pVectorMutex = &vectorMutex1;
	}else if(remoteHost == m_RemoteHost2){
		pLPR_Vector = &LPR_Vector2;
		pVectorMutex = &vectorMutex2;
	}else{
		pLPR_Vector = &LPR_Vector3;
		pVectorMutex = &vectorMutex3;
	}
	std::lock_guard<std::mutex> lock(*pVectorMutex);
	// log_message(INFO,"ClearTimeoutData start. LPR_Vector.size：%d",LPR_Vector.size());
	time_t curTime = time(NULL);
    for (vector<LPR_Info>::iterator iter = pLPR_Vector->begin(); iter != pLPR_Vector->end();) {
        if (curTime - iter->uploadTime > m_deleteTI) { // 单位秒
			log_message(INFO,"%s ClearTimeoutData:%s",remoteHost.c_str(),iter->LicenseNoU8.c_str());
            iter = pLPR_Vector->erase(iter);
        } else {
            iter++;
        }
    }
	// log_message(INFO,"结束遍历清除超时数据,容器元素数量：%d",vehVector.size());
} 
// 上传车牌数据到容器
bool UploadHttpClient::PushLPRData1(const LPR_Info& LPRData)
{
	try{
		std::lock_guard<std::mutex> lock(vectorMutex1);
		LPR_Vector1.push_back(LPRData);
		LPR_CV1.notify_all();
	}catch(string Msg){
		log_message(ERROR,"PushLPRData1 %s error: %s",LPRData.LicenseNoU8.c_str(),Msg.c_str());
		return false;
	}catch(...){
        log_message(ERROR,"PushLPRData1 %s error: Unknown reason");
		return false;
    }
	return true;
}
bool UploadHttpClient::PushLPRData2(const LPR_Info& LPRData)
{
	try{
		std::lock_guard<std::mutex> lock(vectorMutex2);
		LPR_Vector2.push_back(LPRData);
		LPR_CV2.notify_all();
	}catch(string Msg){
		log_message(ERROR,"PushLPRData2 %s error: %s",LPRData.LicenseNoU8.c_str(),Msg.c_str());
		return false;
	}catch(...){
        log_message(ERROR,"PushLPRData2 %s error: Unknown reason");
		return false;
    }
	return true;
}
bool UploadHttpClient::PushLPRData3(const LPR_Info& LPRData)
{
	try{
		std::lock_guard<std::mutex> lock(vectorMutex3);
		LPR_Vector3.push_back(LPRData);
		LPR_CV3.notify_all();
	}catch(string Msg){
		log_message(ERROR,"PushLPRData3 %s error: %s",LPRData.LicenseNoU8.c_str(),Msg.c_str());
		return false;
	}catch(...){
        log_message(ERROR,"PushLPRData3 %s error: Unknown reason");
		return false;
    }
	return true;
}
