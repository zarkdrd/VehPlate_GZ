/*************************************************************************
    > File Name: HttpServer.cpp
    > Author: ARTC
    > Descripttion:
    > Created Time: 2023-10-08
 ************************************************************************/
#include "Poco/URI.h"
#include "Poco/Net/HTTPClientSession.h"
#include "Poco/Net/HTTPRequest.h"
#include "Poco/Net/HTTPResponse.h"
#include "Poco/StreamCopier.h"
#include "Poco/JSON/Parser.h"
#include "Log_Message.h"
#include "Get_Time.h"
#include "GetConfigParam.h"
#include "UploadHttpClient.h"
#include <openssl/md5.h>

// #include <sstream>  
// #include <iomanip>  
// string stringToHex(const string str)
// {
// 	std::stringstream ss;  
//     for (char c : str) {  
//         ss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(static_cast<unsigned char>(c));  
//     }  
//     return ss.str(); 
// }

void LPRDataThreadFun(UploadHttpClient* upClient);
void StateThreadFun(UploadHttpClient* upClient);
void DeleteThreadFun(UploadHttpClient* upClient);

UploadHttpClient* UploadHttpClient::getInstance()
{
	static UploadHttpClient uploadHttpClient;
	return &uploadHttpClient;
} 
UploadHttpClient::UploadHttpClient()
{
	m_RemoteHost = GetRemoteHost();
	m_RemotePort = GetRemotePort();
	m_gantryId  = GetGantryId();
	m_cameraNum = GetCameraNum();
	m_ipAddress = GetIpaddress();
	m_port 		= GetPort();
	m_laneNum   = GetLaneNum();
	m_shootPosition  = GetShootPosition();
	m_gantryOrderNum = 100;		

	m_startTime = time(NULL);
	UploadStart();
}
UploadHttpClient::~UploadHttpClient()
{
	UploadStop();
}
bool UploadHttpClient::UploadStart()
{
	// 测试部分功能
	PostReqInit();
	// Test();

	log_message(INFO,"UploadStart!");
	// 循环发送设备初始化请求，等待初始化成功
	// while(PostReqInit()==false){
	// 	sleep(1);
	// }
	
	uploadFlag = true;
	LPRDataThread = new thread(LPRDataThreadFun,this);
	stateThread = new thread(StateThreadFun,this);
	deleteThread = new thread(DeleteThreadFun,this);
}
bool UploadHttpClient::UploadStop()
{
	uploadFlag = false;
	LPRDataThread->join();
	stateThread->join();
	deleteThread->join();
	delete LPRDataThread;
	delete stateThread;
	delete deleteThread;
	LPRDataThread = nullptr;
	stateThread = nullptr;
	deleteThread = nullptr;
	log_message(INFO,"UploadStop...");
}

// 发送基础数据
bool UploadHttpClient::SendBaseInfo()
{
	for(int i=3;i>0;i--){
		if(PostReqBaseInfo())
			return true;
		sleep(1);
	}
	return false;
}
// 发送流水数据
bool UploadHttpClient::SendFlowingInfo(const string &picId,const LPR_Info *pLPR_Info)
{
	int ret,i;
	// 失败则尝试重发三次
	for(i=3;i>0;i--){
		ret = PostReqFlowingInfo(picId,pLPR_Info);
		// 发送成功且响应成功
		if(ret == 0){
			return true ;
		}
		sleep(1);		
	}
	log_message(INFO,"PostReqFlowingInfo failed three times");
	return false;
}
// 发送图片数据
bool UploadHttpClient::SendImgInfo(const string &picId,const LPR_Info *pLPR_Info)
{
	int ret,i;
	// 失败则尝试重发三次
	for(i=3;i>0;i--){
		ret = PostReqImgInfo(picId,pLPR_Info);
		// 发送成功且响应成功
		if(ret == 0){
			return true ;
		}
		sleep(1);		
	}
	log_message(INFO,"PostReqImgInfo failed three times");
	return false;
}
// 发送状态信息
bool UploadHttpClient::SendState()
{
	for(int i=3;i>0;i--){
		if(PostReqState())
			return true;
		sleep(1);
	}
	return false;
}

// Post发送请求数据
bool UploadHttpClient::PostRequest(string& bodyStr, string& resultStr,const string& filenameStr)
{
	try{
		//指定服务器地址和访问路径
		std::string path = "/";
		Poco::URI uri;
		uri.setScheme("http");
		uri.setHost(m_RemoteHost);
		uri.setPort(m_RemotePort);
		uri.setPath(path);
		//添加请求参数
        uri.addQueryParameter("filename", filenameStr);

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
		return true;
	}catch (Poco::Exception& exc){
		log_message(ERROR, "Http Post出错: code = %d, %s", exc.code(), exc.displayText().c_str());
	}catch (std::exception& exc){
		log_message(ERROR, "Http Post出错: %s", exc.what());
	}catch (...){
		log_message(ERROR, "Http Post出错: 未知错误类型");
	}

	return false;
}
// 设备初始化Post
bool UploadHttpClient::PostReqInit()
{
	string bodyStr,respStr,filenameStr;
	// 封装JSON数据
	EncodeReqInit(bodyStr,filenameStr);

	log_message(INFO,"PostReqInit:%s",filenameStr.c_str());
	// post发送数据
	if(PostRequest(bodyStr,respStr,filenameStr)==false){
		// log_message(ERROR,"body:%s",bodyStr.c_str());
		return false;
	}
	// 解析响应数据
	if(DecodeResponse(respStr,ReqType::INIT) == false){
		log_message(ERROR,"respStr:%s",respStr.c_str());
		return false;
	}
	return true;
}                  
// 基础数据上传Post
bool UploadHttpClient::PostReqBaseInfo()
{
	string bodyStr,respStr,filenameStr;
	// 封装JSON数据
	EncodeReqBaseInfo(bodyStr,filenameStr);

	log_message(INFO,"PostReqBaseInfo:%s",filenameStr.c_str());
	// post发送数据
	if(PostRequest(bodyStr,respStr,filenameStr)==false){
		// log_message(ERROR,"body:%s",bodyStr.c_str());
		return false;
	}
	// 解析响应数据
	if(DecodeResponse(respStr,ReqType::BASE_INFO) == false){
		log_message(ERROR,"respStr:%s",respStr.c_str());
		return false;
	}
	return true;
}     
// 图片流水数据上传Post
int UploadHttpClient::PostReqFlowingInfo(const string &picId,const LPR_Info *pLPR_Info)
{
	string bodyStr,respStr,filenameStr;
	// 封装JSON数据
	EncodeReqFlowingInfo(bodyStr,filenameStr,picId,pLPR_Info);

	log_message(INFO,"PostReqFlowingInfo:%s",filenameStr.c_str());
	// post发送数据
	if(PostRequest(bodyStr,respStr,filenameStr)==false){
		// log_message(ERROR,"body:%s",bodyStr.c_str());
		return -1;
	}
	// 解析响应数据
	if(DecodeResponse(respStr,ReqType::FLOWING_INFO) == false){
		log_message(ERROR,"respStr:%s",respStr.c_str());
		return -2;
	}
	return 0;
}              
// 图片上传Post
int UploadHttpClient::PostReqImgInfo(const string &picId,const LPR_Info *pLPR_Info)
{
	string bodyStr,respStr,filenameStr;
	// 封装JSON数据
	EncodeReqImgInfo(bodyStr,filenameStr,picId,pLPR_Info);

	log_message(INFO,"PostReqImgInfo:%s",filenameStr.c_str());
	// post发送数据
	if(PostRequest(bodyStr,respStr,filenameStr)==false){
		// log_message(ERROR,"body:%s",bodyStr.c_str());
		return -1;
	}
	// 解析响应数据
	if(DecodeResponse(respStr,ReqType::IMG_INFO) == false){
		log_message(ERROR,"respStr:%s",respStr.c_str());
		return -2;
	}
	return 0;
}      
// 状态信息上传Post
bool UploadHttpClient::PostReqState()
{
	string bodyStr,respStr,filenameStr;
	// 封装JSON数据
	EncodeReqState(bodyStr,filenameStr);

	log_message(INFO,"PostReqState:%s",filenameStr.c_str());
	// post发送数据
	if(PostRequest(bodyStr,respStr,filenameStr)==false){
		// log_message(ERROR,"body:%s",bodyStr.c_str());
		return false;
	}
	// 解析响应数据
	if(DecodeResponse(respStr,ReqType::STATE) == false){
		log_message(ERROR,"respStr:%s",respStr.c_str());
		return false;
	}
	return true;
}

// 封装设备初始化的Json数据
void UploadHttpClient::EncodeReqInit(string &bodyStr,string& filenameStr)
{
	map<string,string> sortMap;	// 用于保存与排序键值对
	Poco::JSON::Object obj;		// 最外层对象
	Poco::JSON::Object item;	// 第二层对象
	
	time_t timestampNum = time(NULL);
	char timestampCtr[32] = {0};	// YYYY-MM-DD HH:mm:ss
	UnixToChrTime(timestampNum,timestampCtr);
	string timestampStr = timestampCtr;
	
	// 在最外层对象插入键值对
	obj.set("signType","MD5");
	obj.set("encryptType","NONE");
	obj.set("timestamp",timestampStr);
	obj.set("version","1.0");
	// 将键值对存进map容器进行排序
	sortMap["signType"] = "MD5";
	sortMap["encryptType"] = "NONE";
	sortMap["timestamp"] = "timestampStr";
	sortMap["version"] = "1.0";
	// 在第二层对象插入键值对
	item.set("gantryId",m_gantryId);
	item.set("cameraNum",m_cameraNum);
	item.set("ipAddress",m_ipAddress);
	// 将键值对存进map容器进行排序
	sortMap["gantryId"]  = m_gantryId;
	sortMap["cameraNum"] = m_cameraNum;
	sortMap["ipAddress"] = m_ipAddress;

	// 签名编码
	string stringSignTemp,sign,signHex;
	filenameStr = GetFilename(ReqType::INIT);
	stringSignTemp = GetStringSignTemp(sortMap,filenameStr);
	ToMD5Hex(stringSignTemp,sign,signHex);

	obj.set("sign",signHex);
	obj.set("bizContent",item);
	std::ostringstream bodyStream;
	obj.stringify(bodyStream);
	bodyStr = bodyStream.str();
	// std::cout<<"bodyStr:"<<bodyStr<<std::endl;
}
// 封装基础数据上传的JSON数据
void UploadHttpClient::EncodeReqBaseInfo(string &bodyStr,string& filenameStr)
{
	map<string,string> sortMap;	// 用于保存与排序键值对
	Poco::JSON::Object obj;		// 最外层对象
	Poco::JSON::Object item;	// 第二层对象
	Poco::JSON::Array  array;	// 第二层对象里的数组
	Poco::JSON::Object item2;	// 数组里的对象

	time_t timestampNum = time(NULL);
	char timestampCtr[32] = {0};	// YYYY-MM-DD HH:mm:ss
	UnixToChrTime(timestampNum,timestampCtr);
	string timestampStr = timestampCtr;
	string createTimeStr = timestampCtr;
	string picBaseId = GetPicBaseId();
	int cameraNum = atoi(m_cameraNum.c_str());

	obj.set("signType","MD5");
	obj.set("encryptType","NONE");
	obj.set("timestamp",timestampStr);
	obj.set("version","1.0");

	sortMap["signType"] = "MD5";
	sortMap["encryptType"] = "NONE";
	sortMap["timestamp"] = "timestampStr";
	sortMap["version"] = "1.0";

	item2.set("picBaseId",picBaseId);		// 流水号
	item2.set("gantryId",m_gantryId);		// 门架编号
	item2.set("createTime",createTimeStr);	// 状态数据生成时间
	item2.set("cameraNum",cameraNum);		// 相机编号
	item2.set("laneNum",m_laneNum);			// 车道编号
	item2.set("brand","信路威");			 // 厂家名称
	item2.set("ipAddress",m_ipAddress);		// IP地址
	item2.set("port",std::to_string(m_port));// 端口号
	item2.set("pixel","500");				// 像素（万）
	item2.set("resonlution","1024*768");	// 分辨率
	item2.set("shootPosition",m_shootPosition);	// 拍摄位置，1-车头，2-车尾
	item2.set("status","1");				// 使用状态，0-停用，1-启用
	
	sortMap["picBaseId"] = picBaseId;
	sortMap["gantryId"] = m_gantryId;
	sortMap["createTime"] = createTimeStr;
	sortMap["cameraNum"] = m_cameraNum;
	sortMap["laneNum"] = m_laneNum;
	sortMap["brand"] = "信路威";
	sortMap["ipAddress"] = m_ipAddress;
	sortMap["port"] = std::to_string(m_port);
	sortMap["pixel"] = "500";
	sortMap["resonlution"] = "1024*768";
	sortMap["shootPosition"] = m_shootPosition;
	sortMap["status"] = "1";

	array.add(item2);
	item.set("viuBaseInfoList",array);

	// 签名编码
	string stringSignTemp,sign,signHex;
	filenameStr = GetFilename(ReqType::BASE_INFO);
	stringSignTemp = GetStringSignTemp(sortMap,filenameStr);
	ToMD5Hex(stringSignTemp,sign,signHex);

	obj.set("sign",signHex);
	obj.set("bizContent",item);
	std::ostringstream bodyStream;
	obj.stringify(bodyStream);
	bodyStr = bodyStream.str();
	// std::cout<<"bodyStr:"<<bodyStr<<std::endl;
}  
// 封装图片流水上传的Json数据
void UploadHttpClient::EncodeReqFlowingInfo(string &bodyStr,string& filenameStr,const string &picId,const LPR_Info *pLPR_Info)
{
	map<string,string> sortMap;	// 用于保存与排序键值对
	Poco::JSON::Object obj;		// 最外层对象
	Poco::JSON::Object item;	// 第二层对象
	Poco::JSON::Array  array;	// 第二层对象里的数组
	Poco::JSON::Object item2;	// 数组里的对象

	time_t timestampNum = time(NULL);
	char timestampCtr[32] = {0};	// YYYY-MM-DD HH:mm:ss
	UnixToChrTime(timestampNum,timestampCtr);
	string timestampStr = timestampCtr;
	string createTimeStr = timestampCtr;
	int cameraNum = atoi(m_cameraNum.c_str());
	string hourBatchNo = picId.substr(22,10);
	std::cout<<"hourBatchNo:"<<hourBatchNo<<std::endl;

	obj.set("signType","MD5");
	obj.set("encryptType","NONE");
	obj.set("timestamp",timestampStr);
	obj.set("version","1.0");

	sortMap["signType"] = "MD5";
	sortMap["encryptType"] = "NONE";
	sortMap["timestamp"] = "timestampStr";
	sortMap["version"] = "1.0";

	item2.set("picId",picId);						// 流水号
	item2.set("hourBatchNo",hourBatchNo);			// 批次号
	item2.set("gantryId",m_gantryId);				// 门架编号
	item2.set("gantryHex",m_gantryHex);				// ETC门架的Hex值
	item2.set("gantryOrderNum",m_gantryOrderNum);	// 门架序号
	item2.set("driveDir",m_gantryOrderNum/100);		// 行驶方向
	item2.set("cameraNum",cameraNum);				// 相机编号
	item2.set("picTime",pLPR_Info->LPRTime);		// 抓牌时间
	item2.set("shootPosition",atoi(m_shootPosition.c_str()));// 拍摄位置			
	item2.set("laneNum",m_laneNum);					// 车道编号
	item2.set("licenseCode",pLPR_Info->LicenseNoU8);// 车牌号码
	item2.set("licenseColor",pLPR_Info->LicenseColor);// 车牌颜色
	item2.set("reliability",pLPR_Info->confidence);	// 车牌可信度
	item2.set("verifyCode","0");					// 校验码，不存在时填0
	item2.set("imageSize",pLPR_Info->BigLicenseLen);// 图片大小
	// item2.set("licenseImageSize",pLPR_Info->SmaLicenseLen);// 车牌图片大小，非必填
	// item2.set("binImageSize",pLPR_Info->SmaLicenseLen);	// 二值化图片大小，非必填

	sortMap["picId"] = picId;
	sortMap["hourBatchNo"] = hourBatchNo;
	sortMap["gantryId"] = m_gantryId;
	sortMap["gantryHex"] = m_gantryHex;
	sortMap["gantryOrderNum"] = std::to_string(m_gantryOrderNum);
	sortMap["driveDir"] = std::to_string(m_gantryOrderNum/100);
	sortMap["cameraNum"] = m_cameraNum;
	sortMap["picTime"] = pLPR_Info->LPRTime;
	sortMap["shootPosition"] = m_shootPosition;
	sortMap["laneNum"] = m_laneNum;
	sortMap["licenseCode"] = pLPR_Info->LicenseNoU8;
	sortMap["licenseColor"] = std::to_string(pLPR_Info->LicenseColor);
	sortMap["reliability"] = std::to_string(pLPR_Info->confidence);
	sortMap["verifyCode"] = "0";
	sortMap["imageSize"] = std::to_string(pLPR_Info->BigLicenseLen);
	// sortMap["licenseImageSize"] = std::to_string(pLPR_Info->SmaLicenseLen);
	// sortMap["binImageSize"] = std::to_string(pLPR_Info->SmaLicenseLen);;

	array.add(item2);
	item.set("picInfoList",array);

	// 签名编码
	string stringSignTemp,sign,signHex;
	filenameStr = GetFilename(ReqType::FLOWING_INFO);
	stringSignTemp = GetStringSignTemp(sortMap,filenameStr);
	ToMD5Hex(stringSignTemp,sign,signHex);

	obj.set("sign",signHex);
	obj.set("bizContent",item);
	std::ostringstream bodyStream;
	obj.stringify(bodyStream);
	bodyStr = bodyStream.str();
	// std::cout<<"bodyStr:"<<bodyStr<<std::endl;

}
// 封装图片上传的JSON数据
void UploadHttpClient::EncodeReqImgInfo(string &bodyStr,string& filenameStr,const string &picId,const LPR_Info *pLPR_Info)
{
	map<string,string> sortMap;	// 用于保存与排序键值对
	Poco::JSON::Object obj;		// 最外层对象
	Poco::JSON::Object item;	// 第二层对象
	Poco::JSON::Array  array;	// 第二层对象里的数组
	Poco::JSON::Object item2;	// 数组里的对象

	time_t timestampNum = time(NULL);
	char timestampCtr[32] = {0};	// YYYY-MM-DD HH:mm:ss
	UnixToChrTime(timestampNum,timestampCtr);
	string timestampStr = timestampCtr;

	obj.set("signType","MD5");
	obj.set("encryptType","NONE");
	obj.set("timestamp",timestampStr);
	obj.set("version","1.0");

	sortMap["signType"] = "MD5";
	sortMap["encryptType"] = "NONE";
	sortMap["timestamp"] = "timestampStr";
	sortMap["version"] = "1.0";

	item2.set("picId",picId);							// 流水号
	item2.set("gantryId",m_gantryId);					// 门架编号
	item2.set("picTime",pLPR_Info->LPRTime);			// 抓拍时间
	item2.set("licenseCode",pLPR_Info->LicenseNoU8);	// 车牌号码
	item2.set("licenseColor",pLPR_Info->LicenseColor);	// 车牌颜色
	item2.set("image",pLPR_Info->BigLicenseImage);		// 抓拍图片
	// item2.set("licenseImage",pLPR_Info->SmaLicenseImage);// 车牌图片
	// item2.set("binImage",pLPR_Info->SmaLicenseBinImage);// 二值化图片
	
	sortMap["picId"] = picId;
	sortMap["gantryId"] = m_gantryId;
	sortMap["picTime"] = pLPR_Info->LPRTime;
	sortMap["licenseCode"] = pLPR_Info->LicenseNoU8;
	sortMap["licenseColor"] = std::to_string(pLPR_Info->LicenseColor);
	sortMap["image"] = pLPR_Info->BigLicenseImage;
	// sortMap["licenseImage"] = pLPR_Info->SmaLicenseImage;
	// sortMap["binImage"] = pLPR_Info->SmaLicenseBinImage;

	array.add(item2);
	item.set("picInfoList",array);

	string stringSignTemp,sign,signHex;
	filenameStr = GetFilename(ReqType::IMG_INFO);
	stringSignTemp = GetStringSignTemp(sortMap,filenameStr);
	ToMD5Hex(stringSignTemp,sign,signHex);

	obj.set("sign",signHex);
	obj.set("bizContent",item);
	std::ostringstream bodyStream;
	obj.stringify(bodyStream);
	bodyStr = bodyStream.str();
	// std::cout<<"bodyStr:"<<bodyStr<<std::endl;
}
// 封装状态信息上传的JSON数据
void UploadHttpClient::EncodeReqState(string &bodyStr,string& filenameStr)
{
	map<string,string> sortMap;	// 用于保存与排序键值对
	Poco::JSON::Object obj;		// 最外层对象
	Poco::JSON::Object item;	// 第二层对象
	Poco::JSON::Array  array;	// 第二层对象里的数组
	Poco::JSON::Object item2;	// 数组里的对象

	time_t timestampNum = time(NULL);
	char timestampCtr[32] = {0};	// YYYY-MM-DD HH:mm:ss
	UnixToChrTime(timestampNum,timestampCtr);
	string timestampStr = timestampCtr;
	string stateTimeStr = timestampCtr;
	string stateId = GetStateId();
	string ImageJourCount = std::to_string(LPR_Vector.size());
	int cameraNum = atoi(m_cameraNum.c_str());
	unsigned long runningTimeNum = time(NULL) - m_startTime;

	obj.set("signType","MD5");
	obj.set("encryptType","NONE");
	obj.set("timestamp",timestampStr);
	obj.set("version","1.0");

	sortMap["signType"] = "MD5";
	sortMap["encryptType"] = "NONE";
	sortMap["timestamp"] = "timestampStr";
	sortMap["version"] = "1.0";

	item2.set("picStateId",stateId);		// 流水号
	item2.set("gantryId",m_gantryId);		// 门架编号
	item2.set("picStateTime",stateTimeStr); // 状态采集时间
	item2.set("overstockImageJourCount",ImageJourCount);// 积压图片流水数
	item2.set("overstockImageCount",ImageJourCount);	// 积压图片数
	item2.set("cameraNum",cameraNum);		// 相机编号
	item2.set("laneNum",m_laneNum);			// 车道编号
	item2.set("connectStatus","1");			// 连接状态，0-断开，1-连接
	item2.set("workStatus","1");			// 工作状态，0-关闭，1-工作
	item2.set("lightWorkStatus","1");		// 补光灯的工作状态
	item2.set("hardwareVersion","1.0");		// 固件版本
	item2.set("softwareVersion","1.0");		// 软件版本
	item2.set("runningTime",runningTimeNum);// 设备开机到现在的运行时间（秒）
	item2.set("brand","信路威");			// 厂商名称
	item2.set("statusCode","0");			// 状态码
	item2.set("statusMsg","正常");			// 状态描述
	
	sortMap["picStateId"] = stateId;
	sortMap["gantryId"] = m_gantryId;
	sortMap["picStateTime"] = stateTimeStr;
	sortMap["overstockImageJourCount"] = ImageJourCount;
	sortMap["overstockImageCount"] = ImageJourCount;
	sortMap["cameraNum"] = m_cameraNum;
	sortMap["laneNum"] = m_laneNum;
	sortMap["connectStatus"] = "1";
	sortMap["workStatus"] = "1";
	sortMap["lightWorkStatus"] = "1";
	sortMap["hardwareVersion"] = "1.0";
	sortMap["softwareVersion"] = "1.0";
	sortMap["runningTime"] = std::to_string(runningTimeNum);
	sortMap["brand"] = "信路威";
	sortMap["statusCode"] = "0";
	sortMap["statusMsg"] = "正常";

	array.add(item2);
	item.set("viustateInfoList",array);

	string stringSignTemp,sign,signHex;
	filenameStr = GetFilename(ReqType::STATE);
	stringSignTemp = GetStringSignTemp(sortMap,filenameStr);
	ToMD5Hex(stringSignTemp,sign,signHex);

	obj.set("sign",signHex);
	obj.set("bizContent",item);
	std::ostringstream bodyStream;
	obj.stringify(bodyStream);
	bodyStr = bodyStream.str();
	// std::cout<<"bodyStr:"<<bodyStr<<std::endl;
}
// 解析响应数据
bool UploadHttpClient::DecodeResponse(const string& respStr,enum ReqType type)
{
	std::cout<<"response:"<<respStr<<std::endl;
	if(respStr.empty()){
		log_message(ERROR,"响应为空");
		return false;
	}
	Poco::JSON::Parser jsonParser;
    Poco::JSON::Object::Ptr objParser = jsonParser.parse(respStr).extract<Poco::JSON::Object::Ptr>();
	map<string,string> sortMap;	// 用于保存与排序键值对
    int statusCode;		// 网关返回码
	string errorMsg;	// 网关返回值描述
	string signRecv;	// 返回的签名
	string sign;
	if(objParser->get("statusCode").isNumeric()){
		statusCode = objParser->getValue<int>("statusCode");
	}else{
		log_message(ERROR,"statusCode is not Numeric");
		return false;
	}
	if(objParser->get("errorMsg").isString()){
		errorMsg = objParser->getValue<string>("errorMsg");
	}else{
		log_message(ERROR,"errorMsg is not String");
		return false;
	}
	if(statusCode != 0){
		log_message(ERROR,"响应失败：网关返回码为%d，描述：%s",statusCode,errorMsg.c_str());
		return false;
	}
	if(objParser->get("sign").isString()){
		signRecv = objParser->getValue<string>("sign");
	}else{
		log_message(ERROR,"sign is not String");
		return false;
	}
	Poco::JSON::Object::Ptr bizObjParser;
	
	if(!objParser->isObject("bizContent")){
		log_message(ERROR,"bizContent is not Object:未找到业务响应内容");
		return false;
	}
	bizObjParser = objParser->getObject("bizContent");

	string receiveTime;
	int subCode;
	string bizErrorMsg;
	if(bizObjParser->get("receiveTime").isString()){
		receiveTime = bizObjParser->get("receiveTime").toString();
	}else{
		log_message(ERROR,"receiveTime is not String");
		return false;
	}
	if(bizObjParser->get("subCode").isNumeric()){
		subCode = bizObjParser->getValue<int>("subCode");
	}else{
		log_message(ERROR,"subCode is not Numeric");
		return false;
	}
	if(bizObjParser->get("errorMsg").isString()){
		bizErrorMsg = bizObjParser->get("errorMsg").toString();
	}else{
		log_message(ERROR,"errorMsg is not String");
		return false;
	}
	if(subCode != 0){
		log_message(ERROR,"响应失败：subCode%d，描述：%s",subCode,bizErrorMsg.c_str());
		return false;
	}

	// 如果是初始化设备的响应，则做附加处理
	if(type == ReqType::INIT){
		if(bizObjParser->get("gantryHex").isString()){
			m_gantryHex = bizObjParser->get("gantryHex").toString();
		}else{
			log_message(ERROR,"gantryHex is not String");
			return false;
		}
		if(bizObjParser->get("gantryOrderNum").isNumeric()){
			m_gantryOrderNum = bizObjParser->getValue<int>("gantryOrderNum");
		}else{
			log_message(ERROR,"gantryOrderNum is not Numeric");
			return false;
		}
		if(bizObjParser->get("driveDir").isNumeric()){
			m_driveDir = bizObjParser->getValue<int>("driveDir");
		}else{
			log_message(ERROR,"driveDir is not Numeric");
			return false;
		}
		// 更新系统时间
		System_SetTime(receiveTime.c_str());
	}
		
	return true;
}

// 文件名拼接处理    
string UploadHttpClient::GetFilename(enum ReqType reqType)
{
	string prefixStr;
	if(reqType == ReqType::INIT){
		prefixStr = "INIT_VIUINIT_REQ";
	}else if(reqType == ReqType::BASE_INFO){
		prefixStr = "MON_BVIUBASEINFO_REQ";
	}else if(reqType == ReqType::FLOWING_INFO){
		prefixStr = "TRC_BVIU_REQ";
	}else if(reqType == ReqType::IMG_INFO){
		prefixStr = "TRC_BVIPU_REQ";
	}else if(reqType == ReqType::STATE){
		prefixStr = "MON_BVIUSTATE_REQ";
	}else {
		log_message(ERROR,"请检查传参");
		return nullptr;
	}

	string senderStr = m_gantryId+m_cameraNum;
	// 获取时间戳字符
	unsigned char timestr[18] = {0};
	Getchr_Localtime(timestr);
	string timeStr = (char*)timestr;
	// 拼接文件名
	string FileNameStr = prefixStr+"_"+senderStr+"_"+timeStr+"@_@json";
	return FileNameStr;
}
// 基础数据上传流水号处理    
string UploadHttpClient::GetPicBaseId()
{
	// 批次内序号
	int baseBatchNum;
	// 用于读取接收批次号+批次内序号
	char rBuf[14] = {0};
	// 文件描述符与接收返回值
	int fd, ret;

	// 打开文件，没有则创建
	fd = open("PicBaseId.txt",O_RDWR|O_CREAT);
	if(fd < 0){
		log_message(ERROR,"open error");
		return nullptr;
	}

	ret = read(fd,rBuf,sizeof(rBuf));
	// printf("ret = %d,rBuf = %s\n",ret,rBuf);
	if(ret == -1){
		log_message(ERROR,"read error");
		close(fd); 
		return nullptr;
	}else if(ret == 14){
		char batchNumBuf[4] = {0};
		memcpy(batchNumBuf,rBuf+10,3);
		baseBatchNum = atoi(batchNumBuf);
		if(baseBatchNum == 0){
			// printf("atoi error\n");
			log_message(ERROR,"atoi error");
		}
		baseBatchNum ++;
		// printf("baseBatchNum = %d\n",baseBatchNum);
		if(baseBatchNum > 999)
			baseBatchNum = 1;
	}

	// 获取年月日时作为批次号
	char timestr[11] = {0};
	GetLocalHHTime(timestr);

	// 对比年月日时是否不一样
	if(strncmp(rBuf,timestr,10) != 0){
		memcpy(rBuf,timestr,10);
		// printf("timestr = %s\n",timestr);
		baseBatchNum = 1;
	}
	char IdBuf[56] = {0};
	snprintf(IdBuf,sizeof(IdBuf),"%s%s%s%03d\0",m_gantryId.c_str(),\
	m_cameraNum.c_str(),timestr,baseBatchNum);
	// printf("IdBuf = %s\n",IdBuf);

	char wBuf[14] = {0};
	memcpy(wBuf,timestr,10);
	// 将数字转成3位字符串，并写入文件
	wBuf[10] = (baseBatchNum/100)+'0';
	wBuf[11] = (baseBatchNum/10)%10+'0';
	wBuf[12] = (baseBatchNum/1)%10+'0';

	// 将文件写指针偏移到最开始
	off_t offset = 0; // 文件偏移量，设置为0表示文件开始
	if (lseek(fd, offset, SEEK_SET) == -1) {  
        perror("lseek");  
        close(fd);  
        return nullptr;  
    }
	if(write(fd,wBuf,sizeof(wBuf)) == -1){
		perror("write");  
		close(fd);  
		return nullptr;  
	}
	close(fd); 
	return IdBuf;
} 
// 图片上传流水编号处理   
string UploadHttpClient::GetPicId()
{
	// 批次内序号
	int baseBatchNum;
	// 用于读取接收批次号+批次内序号
	char rBuf[17] = {0};
	// 文件描述符与接收返回值
	int fd, ret;

	// 打开文件，没有则创建
	fd = open("PicId.txt",O_RDWR|O_CREAT);
	if(fd < 0){
		log_message(ERROR,"open error");
		return nullptr;
	}

	ret = read(fd,rBuf,sizeof(rBuf));
	// printf("ret = %d,rBuf = %s\n",ret,rBuf);
	if(ret == -1){
		log_message(ERROR,"read error");
		close(fd); 
		return nullptr;
	}else if(ret == 17){
		char batchNumBuf[7] = {0};
		memcpy(batchNumBuf,rBuf+10,6);
		baseBatchNum = atoi(batchNumBuf);
		if(baseBatchNum == 0){
			printf("atoi error\n");
			log_message(ERROR,"atoi error");
		}
		baseBatchNum ++;
		if(baseBatchNum > 999999)
			baseBatchNum = 1;
	}

	// 获取年月日时作为批次号
	char timestr[11] = {0};
	GetLocalHHTime(timestr);

	// 对比年月日时是否不一样
	if(strncmp(rBuf,timestr,10) != 0){
		memcpy(rBuf,timestr,10);
		// printf("timestr = %s\n",timestr);
		baseBatchNum = 1;
	}
	char IdBuf[56] = {0};
	snprintf(IdBuf,sizeof(IdBuf),"%s%s%s%06d\0",m_gantryId.c_str(),\
	m_cameraNum.c_str(),timestr,baseBatchNum);
	// printf("IdBuf = %s\n",IdBuf);

	char wBuf[17] = {0};
	memcpy(wBuf,timestr,10);
	// 将数字转成3位字符串，并写入文件
	wBuf[10] = (baseBatchNum/100000)+'0';
	wBuf[11] = (baseBatchNum/10000)%10+'0';
	wBuf[12] = (baseBatchNum/1000)%10+'0';
	wBuf[13] = (baseBatchNum/100)%10+'0';
	wBuf[14] = (baseBatchNum/10)%10+'0';
	wBuf[15] = (baseBatchNum/1)%10+'0';

	// 将文件写指针偏移到最开始
	off_t offset = 0; // 文件偏移量，设置为0表示文件开始
	if (lseek(fd, offset, SEEK_SET) == -1) {  
        perror("lseek");  
        close(fd);  
        return nullptr;  
    }
	if(write(fd,wBuf,sizeof(wBuf)) == -1){
		perror("write");  
		close(fd);  
		return nullptr;  
	}
	close(fd); 
	return IdBuf;
}   
// 状态信息上传流水号处理    
string UploadHttpClient::GetStateId()
{
	// 批次内序号
	int batchNum;
	// 用于读取接收批次号+批次内序号
	char rBuf[14] = {0};
	// 文件描述符与接收返回值
	int fd, ret;

	// 打开文件，没有则创建
	fd = open("StateId.txt",O_RDWR|O_CREAT);
	if(fd < 0){
		log_message(ERROR,"open error");
		return nullptr;
	}

	ret = read(fd,rBuf,sizeof(rBuf));
	// printf("ret = %d,rBuf = %s\n",ret,rBuf);
	if(ret == -1){
		log_message(ERROR,"read error");
		close(fd); 
		return nullptr;
	}else if(ret == 14){
		char batchNumBuf[4] = {0};
		memcpy(batchNumBuf,rBuf+10,3);
		batchNum = atoi(batchNumBuf);
		if(batchNum == 0){
			// printf("atoi error\n");
			log_message(ERROR,"atoi error");
		}
		batchNum ++;
		// printf("baseBatchNum = %d\n",baseBatchNum);
		if(batchNum > 999)
			batchNum = 1;
	}

	// 获取年月日时作为批次号
	char timestr[11] = {0};
	GetLocalHHTime(timestr);

	// 对比年月日时是否不一样
	if(strncmp(rBuf,timestr,10) != 0){
		memcpy(rBuf,timestr,10);
		// printf("timestr = %s\n",timestr);
		batchNum = 1;
	}
	char IdBuf[56] = {0};
	snprintf(IdBuf,sizeof(IdBuf),"%s%s%s%03d\0",m_gantryId.c_str(),\
	m_cameraNum.c_str(),timestr,batchNum);
	// printf("IdBuf = %s\n",IdBuf);

	char wBuf[14] = {0};
	memcpy(wBuf,timestr,10);
	// 将数字转成3位字符串，并写入文件
	wBuf[10] = (batchNum/100)+'0';
	wBuf[11] = (batchNum/10)%10+'0';
	wBuf[12] = (batchNum/1)%10+'0';

	// printf("wBuf:%s\n",wBuf);
	// 将文件写指针偏移到最开始
	off_t offset = 0; // 文件偏移量，设置为0表示文件开始
	if (lseek(fd, offset, SEEK_SET) == -1) {  
        perror("lseek");  
        close(fd);  
        return nullptr;  
    }
	if(write(fd,wBuf,sizeof(wBuf)) == -1){
		perror("write");  
		close(fd);  
		return nullptr;  
	}
	close(fd); 
	return IdBuf;
} 
// 将filename中的'@_@'替换成'.'
string ChangeFilename(const string&filenameStr)
{
	int pos;
	string old_subStr = "@_@";
	string new_subStr = ".";
	string new_filename;

	new_filename = filenameStr;
	pos = new_filename.find(old_subStr);
	new_filename.replace(pos,old_subStr.size(),new_subStr);
	return new_filename;
}
// 键值对按ASCLL码表小到大排序拼接,最后加上文件名，例如 appId=123456&content=test&filename=xxx.json
string UploadHttpClient::GetStringSignTemp(map<string,string> &sortMap,const string &filenameStr)
{
	string stringSignTemp;
	for(auto it=sortMap.begin(); it!=sortMap.end();++it){
		stringSignTemp += it->first+"="+it->second+"&";
	}
	string new_filename = ChangeFilename(filenameStr);
	stringSignTemp += "filname="+new_filename;
	// std::cout<<stringSignTemp<<std::endl;
	return stringSignTemp;
}
/*MD5计算并转二进制大写*/
void UploadHttpClient::ToMD5Hex(const string &srcStr, string &encodedStr, string &encodedHexStr)
{
	unsigned char mdStr[33] = { 0 };
	MD5((const unsigned char *)srcStr.c_str(), srcStr.length(), mdStr);
	encodedStr = string((const char *)mdStr);
	char buf[65] = { 0 };
	char tmp[3] = { 0 };
	for (int i = 0; i < 32; i++){
		sprintf(tmp, "%02X", mdStr[i]);
		strcat(buf, tmp);
	}
	buf[32] = '\0';
	encodedHexStr = string(buf);
}

// 等待公共车牌结构体的条件变量通知
bool UploadHttpClient::waitingOneCV(void)
{
    LPR_Mng* pLPR_Mng = LPR_Mng::getInstance();
    mutex* pUploadMutex = pLPR_Mng->getUploadMutex();
    condition_variable *pUploadCV = pLPR_Mng->getUploadCV();
	printf("%s:%d\n",__FILE__,__LINE__);

	std::unique_lock<mutex> lock(*pUploadMutex);
	std::cv_status status = pUploadCV->wait_for(lock,std::chrono::milliseconds(8*1000));  // 等待8秒
	if(status == std::cv_status::timeout){
		// log_message(ERROR,"条件变量等待超时");
		return false;
    }
	printf("%s:%d\n",__FILE__,__LINE__);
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
		if(pLPR_Info->LicenseNoU8.empty() == false){
			upClient->UploadOneLPRData();
			continue;
		}
		log_message(INFO,"waitingOneCV...");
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
	upClient->SendBaseInfo();
	upClient->SendState();
	time_pre = time(NULL);
	while(upClient->uploadFlag)
	{
		sleep(1);
		time_now = time(NULL);
		// if(time_now %86400 <2)	//每天零点上传基础数据
		// {
		// 		upClient->SendBaseInfo();
		// }
		if(time_now-time_pre > 60)	// 单位秒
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
		if(time_now-time_pre > 10)	// 单位秒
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
	log_message(INFO,"ClearTimeoutData start. LPR_Vector.size：%d",LPR_Vector.size());
	time_t curTime = time(NULL);
    for (vector<LPR_Info>::iterator iter = LPR_Vector.begin(); iter != LPR_Vector.end();) {
        if (curTime - iter->uploadTime > 15) { // 单位秒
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
	return true;
}

void UploadHttpClient::Test()
{
	string str;
	str = GetFilename(ReqType::INIT);
	std::cout<<str<<std::endl;
	str = GetFilename(ReqType::BASE_INFO);
	std::cout<<str<<std::endl;
	str = GetFilename(ReqType::FLOWING_INFO);
	std::cout<<str<<std::endl;
	str = GetFilename(ReqType::IMG_INFO);
	std::cout<<str<<std::endl;
	str = GetFilename(ReqType::STATE);
	std::cout<<str<<std::endl;

	str = GetPicBaseId();
	std::cout<<str<<std::endl;
	// sleep(1);
	str = GetPicBaseId();
	std::cout<<str<<std::endl;
	// sleep(1);
	str = GetPicBaseId();
	std::cout<<str<<std::endl;

	str = GetPicId();
	std::cout<<str<<std::endl;
	str = GetPicId();
	std::cout<<str<<std::endl;
	str = GetPicId();
	std::cout<<str<<std::endl;

	str = GetStateId();
	std::cout<<str<<std::endl;
	str = GetStateId();
	std::cout<<str<<std::endl;
	str = GetStateId();
	std::cout<<str<<std::endl;

	map<string,string> sortMap;
	string filenameStr = GetFilename(ReqType::BASE_INFO);
	std::cout<<filenameStr<<std::endl;
	sortMap["cpp"]="124";
	sortMap["Cpp"]="122";
	sortMap["Bannn"]="121";
	sortMap["Ban"]="120";
	sortMap["asdjgkasdhgla"]="123";
	string signTemp = GetStringSignTemp(sortMap,filenameStr);
	std::cout<<signTemp<<std::endl;
	// string MD5SignTemp;
	// string MD5HexSignTemp;
	// ToMD5Hex(signTemp,MD5SignTemp,MD5HexSignTemp);
	// // std::cout<<MD5SignTemp<<std::endl;
	// std::cout<<MD5HexSignTemp<<std::endl;

}
