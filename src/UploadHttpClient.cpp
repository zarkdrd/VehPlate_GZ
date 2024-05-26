/*************************************************************************
    > File Name: HttpServer.cpp
    > Author: ARTC
    > Descripttion:
    > Created Time: 2023-10-08
 ************************************************************************/
#include <iostream>
#include <sstream>
#include <string>
#include "Poco/URI.h"
#include "Poco/Net/HTTPClientSession.h"
#include "Poco/Net/HTTPRequest.h"
#include "Poco/Net/HTTPResponse.h"
#include "Poco/StreamCopier.h"
#include "GetConfigParam.h"
#include "Log_Message.h"
#include "UploadHttpClient.h"

#define TEST 0

extern void LPRDataThreadFun1(UploadHttpClient* upClient);
extern void LPRDataThreadFun2(UploadHttpClient* upClient);
extern void LPRDataThreadFun3(UploadHttpClient* upClient);

extern void DeleteThreadFun(UploadHttpClient* upClient);

UploadHttpClient* UploadHttpClient::getInstance()
{
	static UploadHttpClient uploadHttpClient;
	return &uploadHttpClient;
} 
UploadHttpClient::UploadHttpClient()
{
	m_RemoteHost1 = GetRemoteHost1();
	m_RemoteHost2 = GetRemoteHost2();
	m_RemoteHost3 = GetRemoteHost3();
	m_RemotePort = GetRemotePort();
	m_gantryId  = GetGantryId();
	m_cameraNum = GetCameraNum();
	m_ipAddress = GetIpaddress();
	m_port 		= GetPort();
	m_laneNum   = GetLaneNum();
	m_shootPosition  = GetShootPosition();
	m_gantryOrderNum = GetGantryOrderNum();		

	m_startTime = time(NULL);
	UploadStart();
}
UploadHttpClient::~UploadHttpClient()
{
	UploadStop();
}
bool UploadHttpClient::UploadStart()
{
	// log_message(INFO,"UploadStart!");
	threadFlag = true;
	LPRDataThread1 = new thread(LPRDataThreadFun1,this);
	LPRDataThread2 = new thread(LPRDataThreadFun2,this);
	LPRDataThread3 = new thread(LPRDataThreadFun3,this);
	deleteThread = new thread(DeleteThreadFun,this);
	return true;
}
bool UploadHttpClient::UploadStop()
{
	threadFlag = false;
	if(LPRDataThread1 != nullptr){
		LPRDataThread1->join();
		delete LPRDataThread1;
		LPRDataThread1 = nullptr;
	}
	if(LPRDataThread2 != nullptr){
		LPRDataThread2->join();
		delete LPRDataThread2;
		LPRDataThread2 = nullptr;
	}
	if(LPRDataThread3 != nullptr){
		LPRDataThread3->join();
		delete LPRDataThread3;
		LPRDataThread3 = nullptr;
	}
	if(deleteThread != nullptr){
		deleteThread->join();	
		delete deleteThread;
		deleteThread = nullptr;
	}

	// log_message(INFO,"UploadStop...");
	return true;
}
// 发送初始化数据
void UploadHttpClient::SendReqInit(string& remoteHost)
{
	// 循环发送设备初始化请求，等待初始化成功
#if TEST
	// 测试用
	int count = 3;
	while(count--){
		if(PostReqInit(remoteHost)==false){
			if( count == 0)
				log_message(WARN,"PostReqInit to %s failed!",remoteHost.c_str());
		}
	}
	if(count>0)
		log_message(INFO,"PostReqInit to %s success",remoteHost.c_str());
#else if	
	int count = 0;
	while(threadFlag){
		if(PostReqInit(remoteHost)==true){
			log_message(INFO,"SendReqInit to %s success",remoteHost.c_str());
			break;
		}
		if(count < 1){
			log_message(WARN,"SendReqInit to %s failed",remoteHost.c_str());
			count = 1;
		}
		sleep(1);
	}
	
	count = 0;
#endif
}
// 发送基础数据
bool UploadHttpClient::SendBaseInfo(string& remoteHost)
{
	// log_message(INFO,"SendBaseInfo");
	for(int i=3;i>0;i--){
		if(PostReqBaseInfo(remoteHost)){
			log_message(INFO,"SendBaseInfo to %s success",remoteHost.c_str());
			return true;
		}
		sleep(1);
	}
	log_message(WARN,"SendBaseInfo to %s failed!",remoteHost.c_str());
	return false;
}
// 发送流水数据
bool UploadHttpClient::SendFlowingInfo(string& remoteHost,const string &picId,const LPR_Info *pLPR_Info)
{
	int ret,i;
	// log_message(INFO,"SendFlowingInfo:%s",pLPR_Info->LicenseNoU8.c_str());
	// 失败则尝试重发三次
	for(i=3;i>0;i--){
		ret = PostReqFlowingInfo(remoteHost,picId,pLPR_Info);
		// 发送成功且响应成功
		if(ret == 0){
			log_message(INFO,"SendFlowingInfo to %s %s success",remoteHost.c_str(),pLPR_Info->LicenseNoU8.c_str());
			return true ;
		}
		sleep(1);		
	}
	log_message(WARN,"SendFlowingInfo to %s %s failed!",remoteHost.c_str(),pLPR_Info->LicenseNoU8.c_str());
	return false;
}
// 发送图片数据
bool UploadHttpClient::SendImgInfo(string& remoteHost,const string &picId,const LPR_Info *pLPR_Info)
{
	int ret,i;
	// log_message(INFO,"SendImgInfo:%s",pLPR_Info->LicenseNoU8.c_str());
	// 失败则尝试重发三次
	for(i=3;i>0;i--){
		ret = PostReqImgInfo(remoteHost,picId,pLPR_Info);
		// 发送成功且响应成功
		if(ret == 0){
			log_message(INFO,"SendImgInfo to %s %s success",remoteHost.c_str(),pLPR_Info->LicenseNoU8.c_str());
			return true ;
		}
		sleep(1);		
	}
	log_message(WARN,"SendFlowingInfo to %s %s failed!",remoteHost.c_str(),pLPR_Info->LicenseNoU8.c_str());
	return false;
}
// 发送状态信息
bool UploadHttpClient::SendState(string& remoteHost)
{
	// log_message(INFO,"SendState");
	static int count = 0;
	for(int i=3;i>0;i--){
		if(PostReqState(remoteHost)){
			log_message(INFO,"SendState to %s success",remoteHost.c_str());
			count = 0;
			return true;
		}
		sleep(1);
	}
	if(count < 1){
		log_message(WARN,"SendState to %s failed!",remoteHost.c_str());
		count = 1;
	}
	
	return false;
}

// Post发送请求数据
bool UploadHttpClient::PostRequest(string& remoteHost,string& bodyStr, string& resultStr,const string& filenameStr)
{
	static int count1 = 0;
	static int count2 = 0;
	static int count3 = 0;
	try{
		//指定服务器地址和访问路径
		std::string path = "/etcdfs/api/"+m_gantryId+"/json/";
		path.append(filenameStr);
		// printf("path:%s\n",path.c_str());
		Poco::URI uri;
		uri.setScheme("http");
		uri.setHost(remoteHost);
		uri.setPort(m_RemotePort);
		uri.setPath(path);

		//定义客户端
		Poco::Net::HTTPClientSession* http_session = new Poco::Net::HTTPClientSession();
		http_session->setHost(uri.getHost());
		http_session->setPort(uri.getPort());
		http_session->setKeepAlive(true);
		//定义POST请求
		Poco::Net::HTTPRequest request(Poco::Net::HTTPRequest::HTTP_POST, uri.getPathAndQuery(), Poco::Net::HTTPMessage::HTTP_1_1);
		request.add("Accept", "application/json");
		request.add("Content-type", "application/json;charset=UTF-8");
		request.setExpectContinue(true);
		request.add("Connection", "Keep-Alive");
		request.setContentLength(bodyStr.length());

		/**超时3s设置**/
		Poco::Timespan timeout(3*1000*1000);
		http_session->setTimeout(timeout);

		http_session->sendRequest(request) << bodyStr;

		Poco::Net::HTTPResponse response;
		std::istream &streamIn = http_session->receiveResponse(response);

		if (response.getStatus() != Poco::Net::HTTPResponse::HTTP_OK){
			delete http_session;
			http_session = nullptr;
			log_message(ERROR, "Http 校验返回结果错误: %d", response.getStatus());
			return false;
		}

		std::ostringstream responseStream;
		Poco::StreamCopier::copyStream(streamIn, responseStream);
		resultStr = responseStream.str();

		delete http_session;
		http_session = nullptr;

		if(remoteHost == m_RemoteHost1){
			count1 = 0;
		}else if(remoteHost == m_RemoteHost2){
			count2 = 0;
		}else{
			count3 = 0;
		}
		return true;
	}catch (Poco::Exception& exc){
		if(count1 < 1 && remoteHost == m_RemoteHost1){
			log_message(ERROR, "Http Post to %s 出错: code = %d, %s", remoteHost.c_str(), exc.code(), exc.displayText().c_str());
			count1 = 1;
		}else if(count2 < 1 && remoteHost == m_RemoteHost2){
			log_message(ERROR, "Http Post to %s 出错: code = %d, %s", remoteHost.c_str(), exc.code(), exc.displayText().c_str());
			count2 = 1;
		}else if(count3 < 1 && remoteHost == m_RemoteHost3){
			log_message(ERROR, "Http Post to %s 出错: code = %d, %s", remoteHost.c_str(), exc.code(), exc.displayText().c_str());
			count3 = 1;
		}
	}catch (std::exception& exc){
		log_message(ERROR, "Http Post出错: %s", exc.what());
	}catch (...){
		log_message(ERROR, "Http Post出错: 未知错误类型");
	}

	return false;
}
// 设备初始化Post
bool UploadHttpClient::PostReqInit(string& remoteHost)
{
	string bodyStr,respStr,filenameStr;
	// 封装JSON数据
	EncodeReqInit(bodyStr,filenameStr);

	// post发送数据
	if(PostRequest(remoteHost,bodyStr,respStr,filenameStr)==false){
		// printf("body:%s",bodyStr.c_str());
		return false;
	}
	// 解析响应数据
	if(DecodeResponse(respStr,ReqType::INIT) == false){
		// printf("reqbody:%s",bodyStr.c_str());
		std::string path = "/etcdfs/api/"+m_gantryId+"/json/";
		path.append(filenameStr);
		log_message(INFO,"myPath:%s",path.c_str());
		log_message(ERROR,"respStr:%s",respStr.c_str());
		return false;
	}
	return true;
}                  
// 基础数据上传Post
bool UploadHttpClient::PostReqBaseInfo(string& remoteHost)
{
	string bodyStr,respStr,filenameStr;
	// 封装JSON数据
	EncodeReqBaseInfo(bodyStr,filenameStr,remoteHost);

	// post发送数据
	if(PostRequest(remoteHost,bodyStr,respStr,filenameStr)==false){
		// printf("body:%s",bodyStr.c_str());
		return false;
	}
	// 解析响应数据
	if(DecodeResponse(respStr,ReqType::BASE_INFO) == false){
		// printf("reqbody:%s",bodyStr.c_str());
		std::string path = "/etcdfs/api/"+m_gantryId+"/json/";
		path.append(filenameStr);
		log_message(INFO,"myPath:%s",path.c_str());
		log_message(ERROR,"respStr:%s",respStr.c_str());
		return false;
	}
	return true;
}     
// 图片流水数据上传Post
int UploadHttpClient::PostReqFlowingInfo(string& remoteHost,const string &picId,const LPR_Info *pLPR_Info)
{
	string bodyStr,respStr,filenameStr;
	// 封装JSON数据
	EncodeReqFlowingInfo(bodyStr,filenameStr,picId,pLPR_Info);

	// log_message(INFO,"PostReqFlowingInfo:%s",pLPR_Info->LicenseNoU8.c_str());
	// post发送数据
	if(PostRequest(remoteHost,bodyStr,respStr,filenameStr)==false){
		// printf("body:%s",bodyStr.c_str());
		return -1;
	}
	// 解析响应数据
	if(DecodeResponse(respStr,ReqType::FLOWING_INFO) == false){
		// printf("reqbody:%s",bodyStr.c_str());
		std::string path = "/etcdfs/api/"+m_gantryId+"/json/";
		path.append(filenameStr);
		log_message(INFO,"myPath:%s",path.c_str());
		log_message(ERROR,"respStr:%s",respStr.c_str());
		return -2;
	}
	return 0;
}              
// 图片上传Post
int UploadHttpClient::PostReqImgInfo(string& remoteHost,const string &picId,const LPR_Info *pLPR_Info)
{
	string bodyStr,respStr,filenameStr;
	// 封装JSON数据
	EncodeReqImgInfo(bodyStr,filenameStr,picId,pLPR_Info);

	// log_message(INFO,"PostReqImgInfo:%s",pLPR_Info->LicenseNoU8.c_str());
	// post发送数据
	if(PostRequest(remoteHost,bodyStr,respStr,filenameStr)==false){
		// printf("body:%s",bodyStr.c_str());
		return -1;
	}
	// 解析响应数据
	if(DecodeResponse(respStr,ReqType::IMG_INFO) == false){
		// printf("reqbody:%s",bodyStr.c_str());
		std::string path = "/etcdfs/api/"+m_gantryId+"/json/";
		path.append(filenameStr);
		log_message(INFO,"myPath:%s",path.c_str());
		log_message(ERROR,"respStr:%s",respStr.c_str());
		return -2;
	}
	return 0;
}      
// 状态信息上传Post
bool UploadHttpClient::PostReqState(string& remoteHost)
{
	string bodyStr,respStr,filenameStr;
	// 封装JSON数据
	EncodeReqState(bodyStr,filenameStr,remoteHost);

	// log_message(INFO,"PostReqState:%s",filenameStr.c_str());
	// post发送数据
	if(PostRequest(remoteHost,bodyStr,respStr,filenameStr)==false){
		// printf("body:%s",bodyStr.c_str());
		return false;
	}
	// 解析响应数据
	if(DecodeResponse(respStr,ReqType::STATE) == false){
		// printf("reqbody:%s",bodyStr.c_str());
		std::string path = "/etcdfs/api/"+m_gantryId+"/json/";
		path.append(filenameStr);
		log_message(INFO,"myPath:%s",path.c_str());
		log_message(ERROR,"respStr:%s",respStr.c_str());
		return false;
	}
	return true;
}