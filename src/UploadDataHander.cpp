#include "Poco/JSON/Parser.h"
#include "Log_Message.h"
#include "Get_Time.h"
#include <openssl/md5.h>
#include "UploadHttpClient.h"

// 封装设备初始化的Json数据
void UploadHttpClient::EncodeReqInit(string &bodyStr,string& filenameStr)
{
	map<string,string> sortMap;	// 用于保存与排序键值对
	Poco::JSON::Object obj;		// 最外层对象
	Poco::JSON::Object item;	// 第二层对象
	
	time_t timestampNum = time(NULL);
	char timestampCtr[32] = {0};	// YYYY-MM-DDTHH:mm:ss
	UnixToChrTime2(timestampNum,timestampCtr);
	string timestampStr = timestampCtr;
	
	// 在最外层对象插入键值对
	obj.set("signType","MD5");
	obj.set("encryptType","NONE");
	obj.set("timestamp",timestampStr);
	obj.set("version","1.0");
	// 将键值对存进map容器进行排序
	sortMap["signType"] = "MD5";
	sortMap["encryptType"] = "NONE";
	sortMap["timestamp"] = timestampStr;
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
	char timestampCtr[32] = {0};	// YYYY-MM-DDTHH:mm:ss
	UnixToChrTime2(timestampNum,timestampCtr);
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
	sortMap["timestamp"] = timestampStr;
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
	char timestampCtr[32] = {0};	// YYYY-MM-DDTHH:mm:ss
	UnixToChrTime2(timestampNum,timestampCtr);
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
	sortMap["timestamp"] = timestampStr;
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
	char timestampCtr[32] = {0};	// YYYY-MM-DDTHH:mm:ss
	UnixToChrTime2(timestampNum,timestampCtr);
	string timestampStr = timestampCtr;

	obj.set("signType","MD5");
	obj.set("encryptType","NONE");
	obj.set("timestamp",timestampStr);
	obj.set("version","1.0");

	sortMap["signType"] = "MD5";
	sortMap["encryptType"] = "NONE";
	sortMap["timestamp"] = timestampStr;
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
	char timestampCtr[32] = {0};	// YYYY-MM-DDTHH:mm:ss
	UnixToChrTime2(timestampNum,timestampCtr);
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
	sortMap["timestamp"] = timestampStr;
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
    int statusCode;		// 网关返回码
	string errorMsg;	// 网关返回值描述
	string sign;	    // 返回的签名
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
		log_message(ERROR,"响应失败:statusCode:%d,errorMsg:%s",statusCode,errorMsg.c_str());
		return false;
	}
	if(objParser->get("sign").isString()){
		sign = objParser->getValue<string>("sign");
	}else{
		log_message(ERROR,"sign is not String");
		return false;
	}

	Poco::JSON::Object::Ptr pBizObjParser;
	if(!objParser->isObject("bizContent")){
		log_message(ERROR,"未找到业务响应内容:bizContent is not Object");
		return false;
	}
	pBizObjParser = objParser->getObject("bizContent");

// 验证响应签名
#if 1
	map<string,string> sortMap;	// 用于保存与排序键值对
	sortMap["statusCode"] = std::to_string(statusCode);
	sortMap["errorMsg"] = errorMsg;
	for (const auto& pair : *pBizObjParser)  
	{  
		// std::cout << "Key: " << pair.first << ", Value: " << pair.second.toString() << std::endl; 
		if(pair.second.isString()){
			sortMap[pair.first] = pair.second.toString();
		}
		else if(pair.second.isNumeric()){
			sortMap[pair.first] = pair.second.toString();
		}
	}
	string stringSignTemp,encodeStr,encodeHexStr,filenameNull;
	filenameNull.clear();
	stringSignTemp = GetStringSignTemp(sortMap,filenameNull);
	ToMD5Hex(stringSignTemp,encodeStr,encodeHexStr);
	if(encodeHexStr != sign){
		log_message(ERROR,"响应签名校验失败: sign:%s, mysign:%s",sign.c_str(),encodeHexStr.c_str());
		return false;
	}
#endif 

	string receiveTime;
	int subCode;
	string bizErrorMsg;
	if(pBizObjParser->get("receiveTime").isString()){
		receiveTime = pBizObjParser->get("receiveTime").toString();
	}else{
		log_message(ERROR,"receiveTime is not String");
		return false;
	}
	if(pBizObjParser->get("subCode").isNumeric()){
		subCode = pBizObjParser->getValue<int>("subCode");
	}else{
		log_message(ERROR,"subCode is not Numeric");
		return false;
	}
	if(pBizObjParser->get("errorMsg").isString()){
		bizErrorMsg = pBizObjParser->get("errorMsg").toString();
	}else{
		log_message(ERROR,"errorMsg is not String");
		return false;
	}
	if(subCode != 0){
		log_message(ERROR,"响应失败: subCode:%d,errorMsg:%s",subCode,bizErrorMsg.c_str());
		return false;
	}

	// 如果是初始化设备的响应，则做附加处理
	if(type == ReqType::INIT){
		if(pBizObjParser->get("gantryHex").isString()){
			m_gantryHex = pBizObjParser->get("gantryHex").toString();
		}else{
			log_message(ERROR,"gantryHex is not String");
			return false;
		}
		if(pBizObjParser->get("gantryOrderNum").isNumeric()){
			m_gantryOrderNum = pBizObjParser->getValue<int>("gantryOrderNum");
		}else{
			log_message(ERROR,"gantryOrderNum is not Numeric");
			return false;
		}
		if(pBizObjParser->get("driveDir").isNumeric()){
			m_driveDir = pBizObjParser->getValue<int>("driveDir");
		}else{
			log_message(ERROR,"driveDir is not Numeric");
			return false;
		}
		// 更新系统时间
        receiveTime[10] = ' ';
		std::cout<<"receiveTime:"<<receiveTime<<std::endl;
		for(int i=0; i<3; i++){		 
			if(System_SetTime(receiveTime.c_str())<0){
				printf("同步时间失败\n");
				log_message(ERROR,"同步时间失败");
			}else{
				log_message(INFO,"同步时间成功");
				system("date");
				break;
			}
		}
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
    if(filenameStr.empty()){
        stringSignTemp.resize(stringSignTemp.length()-1);
    }else{
        string new_filename = ChangeFilename(filenameStr);
	    stringSignTemp += "filname="+new_filename;
    }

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

