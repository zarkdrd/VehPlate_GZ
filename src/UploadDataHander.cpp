#include "Poco/JSON/Parser.h"
#include "Poco/JSON/Stringifier.h"
#include "Log_Message.h"
#include "Get_Time.h"
#include <openssl/md5.h>
#include "auto_version.h"
#include "convert.h"
#include "UploadHttpClient.h"
#include <iostream>  
#include <iomanip>  
#include <sstream> 
#include <errno.h> 

std::string doubleToString(double value, int precision) {  
    std::ostringstream out;  
    out << std::fixed << std::setprecision(precision) << value;  
    return out.str();  
} 

std::string md5_string(const std::string& s) {  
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
	obj.set("version",VERSION);
	// 将键值对存进map容器进行排序
	sortMap["signType"] = "MD5";
	sortMap["encryptType"] = "NONE";
	sortMap["timestamp"] = timestampStr;
	sortMap["version"] = VERSION;
	// 在第二层对象插入键值对
	item.set("gantryId",m_gantryId);
	item.set("cameraNum",m_cameraNum);
	item.set("ipAddress",m_ipAddress);

	// Poco::JSON::Array  array;	// 第二层对象里的数组
	// array.add(item);
	std::ostringstream tmpOst; 	// 创建一个 Stringifier 对象来将 JSON 对象转换成字符串  
    item.stringify(tmpOst);		// 获取转换后的字符串 
	string bizObjStr = tmpOst.str();

	obj.set("bizContent",bizObjStr);
	sortMap["bizContent"]=bizObjStr;

	// 签名编码
	string stringSignTemp,sign,signHex;
	filenameStr = GetFilename(ReqType::INIT);
	stringSignTemp = GetStringSignTemp(sortMap,filenameStr);

	// std::cout<<"stringSignTemp:"<<stringSignTemp<<std::endl;

	signHex = md5_string(stringSignTemp);
	// std::cout<<"signHex:"<<signHex<<std::endl;
	obj.set("sign",signHex);
	
	std::ostringstream bodyStream;
	obj.stringify(bodyStream);
	bodyStr = bodyStream.str();
	// std::cout<<"bodyStr:"<<bodyStr<<std::endl;
}
// 封装基础数据上传的JSON数据
void UploadHttpClient::EncodeReqBaseInfo(string &bodyStr,string& filenameStr,string& remoteHost)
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
	string picBaseId = GetPicBaseId(remoteHost);
	int cameraNum = atoi(m_cameraNum.c_str());

	obj.set("signType","MD5");
	obj.set("encryptType","NONE");
	obj.set("timestamp",timestampStr);
	obj.set("version",VERSION);

	sortMap["signType"] = "MD5";
	sortMap["encryptType"] = "NONE";
	sortMap["timestamp"] = timestampStr;
	sortMap["version"] = VERSION;

	item2.set("picBaseId",picBaseId);		// 流水号
	item2.set("gantryId",m_gantryId);		// 门架编号
	item2.set("createTime",createTimeStr);	// 状态数据生成时间
	item2.set("cameraNum",cameraNum);		// 相机编号
	item2.set("laneNum",m_laneNum);			// 车道编号
	item2.set("brand","埃特斯");			 // 厂家名称
	item2.set("ipAddress",m_ipAddress);		// IP地址
	item2.set("port",std::to_string(m_port));// 端口号
	item2.set("pixel","500");				// 像素（万）
	item2.set("resonlution","1024*768");	// 分辨率
	item2.set("shootPosition",m_shootPosition);	// 拍摄位置，1-车头，2-车尾
	item2.set("status","1");				// 使用状态，0-停用，1-启用
	
	array.add(item2);

	std::ostringstream viuStream;
	array.stringify(viuStream);
	string viuStr = viuStream.str();
	string bizStr ="{\"viuBaseInfoList\":"+viuStr+"}";

	sortMap["bizContent"]=bizStr;
	obj.set("bizContent",bizStr);

	// 签名编码
	string stringSignTemp,sign,signHex;
	filenameStr = GetFilename(ReqType::BASE_INFO);
	stringSignTemp = GetStringSignTemp(sortMap,filenameStr);
	ToMD5Hex(stringSignTemp,sign,signHex);

	obj.set("sign",signHex);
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
	string confidenceStr = doubleToString(pLPR_Info->confidence,2); //保留两位小数转字符串
	// std::cout<<"hourBatchNo:"<<hourBatchNo<<std::endl;

	obj.set("signType","MD5");
	obj.set("encryptType","NONE");
	obj.set("timestamp",timestampStr);
	obj.set("version",VERSION);

	sortMap["signType"] = "MD5";
	sortMap["encryptType"] = "NONE";
	sortMap["timestamp"] = timestampStr;
	sortMap["version"] = VERSION;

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
	item2.set("reliability",confidenceStr);	// 车牌可信度
	item2.set("verifyCode","0");					// 校验码，不存在时填0
	item2.set("imageSize",pLPR_Info->BigLicenseLen);// 图片大小
	// item2.set("licenseImageSize",pLPR_Info->SmaLicenseLen);// 车牌图片大小，非必填
	// item2.set("binImageSize",pLPR_Info->SmaLicenseLen);	// 二值化图片大小，非必填
	
	array.add(item2);
	std::ostringstream picStream;
	array.stringify(picStream);
	string picStr = picStream.str();
	// std::cout<<"picInfoList:"<<picStr<<std::endl;
	string bizStr = "{\"picInfoList\":" + picStr + "}";

	sortMap["bizContent"] = bizStr;
	obj.set("bizContent", bizStr);

	// 签名编码
	string stringSignTemp,sign,signHex;
	filenameStr = GetFilename(ReqType::FLOWING_INFO);
	stringSignTemp = GetStringSignTemp(sortMap,filenameStr);
	ToMD5Hex(stringSignTemp,sign,signHex);

	obj.set("sign",signHex);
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
	obj.set("version",VERSION);

	sortMap["signType"] = "MD5";
	sortMap["encryptType"] = "NONE";
	sortMap["timestamp"] = timestampStr;
	sortMap["version"] = VERSION;

	item2.set("picId",picId);							// 流水号
	item2.set("gantryId",m_gantryId);					// 门架编号
	item2.set("picTime",pLPR_Info->LPRTime);			// 抓拍时间
	item2.set("licenseCode",pLPR_Info->LicenseNoU8);	// 车牌号码
	item2.set("licenseColor",pLPR_Info->LicenseColor);	// 车牌颜色
	item2.set("image",pLPR_Info->BigLicenseImage);		// 抓拍图片
	// item2.set("licenseImage",pLPR_Info->SmaLicenseImage);// 车牌图片
	// item2.set("binImage",pLPR_Info->SmaLicenseBinImage);// 二值化图片
	
	array.add(item2);
	std::ostringstream picStream;
	array.stringify(picStream);
	string picStr = picStream.str();
	// std::cout<<"picInfoList:"<<picStr<<std::endl;
	string bizStr ="{\"picInfoList\":" + picStr + "}";

	sortMap["bizContent"] = bizStr;
	obj.set("bizContent", bizStr);

	string stringSignTemp,sign,signHex;
	filenameStr = GetFilename(ReqType::IMG_INFO);
	stringSignTemp = GetStringSignTemp(sortMap,filenameStr);
	ToMD5Hex(stringSignTemp,sign,signHex);

	obj.set("sign",signHex);
	std::ostringstream bodyStream;
	obj.stringify(bodyStream);
	bodyStr = bodyStream.str();
	// std::cout<<"bodyStr:"<<bodyStr<<std::endl;
}
// 封装状态信息上传的JSON数据
void UploadHttpClient::EncodeReqState(string &bodyStr,string& filenameStr,string& remoteHost)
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
	string stateId = GetStateId(remoteHost);

	string ImageJourCount;
	if(remoteHost == m_RemoteHost1){
		ImageJourCount = std::to_string(LPR_Vector1.size());
	}else if(remoteHost == m_RemoteHost2){
		ImageJourCount = std::to_string(LPR_Vector2.size());
	}else{
		ImageJourCount = std::to_string(LPR_Vector3.size());
	}
	
	int cameraNum = atoi(m_cameraNum.c_str());
	unsigned long runningTimeNum = time(NULL) - m_startTime;

	obj.set("signType","MD5");
	obj.set("encryptType","NONE");
	obj.set("timestamp",timestampStr);
	obj.set("version",VERSION);

	sortMap["signType"] = "MD5";
	sortMap["encryptType"] = "NONE";
	sortMap["timestamp"] = timestampStr;
	sortMap["version"] = VERSION;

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
	item2.set("brand","埃特斯");			// 厂商名称
	item2.set("statusCode","0");			// 状态码
	item2.set("statusMsg","正常");			// 状态描述

	array.add(item2);

	std::ostringstream viuStream;
	array.stringify(viuStream);
	string viuStr = viuStream.str();
	// std::cout<<"viustateInfoList:"<<viuStr<<std::endl;
	string bizStr ="{\"viustateInfoList\":"+viuStr+"}";

	sortMap["bizContent"]=bizStr;
	obj.set("bizContent",bizStr);

	string stringSignTemp,sign,signHex;
	filenameStr = GetFilename(ReqType::STATE);
	stringSignTemp = GetStringSignTemp(sortMap,filenameStr);
	ToMD5Hex(stringSignTemp,sign,signHex);

	obj.set("sign",signHex);
	std::ostringstream bodyStream;
	obj.stringify(bodyStream);
	bodyStr = bodyStream.str();
	// std::cout<<"stateBodyStr:"<<bodyStr<<std::endl;
}

// 解析响应数据
bool UploadHttpClient::DecodeResponse(const string& respStr,enum ReqType type)
{
	// std::cout<<"response:"<<respStr<<std::endl;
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

	if(!objParser->get("bizContent").isString()){
		log_message(INFO,"bizContent is not String");
		return false;
	}
	string bizStr = objParser->get("bizContent").toString();
	
// 验证响应签名
#if 1
	map<string,string> sortMap;	// 用于保存与排序键值对
	sortMap["statusCode"] = std::to_string(statusCode);
	sortMap["errorMsg"] = errorMsg;
	sortMap["bizContent"] = bizStr;
	string stringSignTemp,encodeStr,encodeHexStr;
	stringSignTemp = GetStringSignTemp(sortMap);
	ToMD5Hex(stringSignTemp,encodeStr,encodeHexStr);
	if(encodeHexStr != sign){
		log_message(ERROR,"响应签名校验失败: sign:%s, mysign:%s,myStringSign:%s",sign.c_str(),encodeHexStr.c_str(),stringSignTemp.c_str());
		return false;
	}
#endif

	Poco::JSON::Parser bizJsonParser;
    Poco::JSON::Object::Ptr pBizObjParser = bizJsonParser.parse(bizStr).extract<Poco::JSON::Object::Ptr>();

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
void CreateDir(const char * dirname)
{
	// 检查目录是否存在  
    if (access(dirname, F_OK) != 0) {  
        // 目录不存在，尝试创建它  
        if (mkdir(dirname, 0755) == -1) {  
            // 创建目录失败  
            perror("mkdir failed");
        } else {  
            printf("Directory '%s' created successfully.\n", dirname);  
        }  
    } else {  
        // 目录已经存在  
        // printf("Directory '%s' already exists.\n", dirname);  
    }  
}
// 基础数据上传流水号处理    
string UploadHttpClient::GetPicBaseId(string& remoteHost)
{
	// 批次内序号
	int batchNum = 0;
	// 用于读取接收批次号+批次内序号
	char rBuf[14] = {0};
	// 文件描述符与接收返回值
	int fd, ret;
	CreateDir("./IdTxt");
	string txtName;
	if(remoteHost == m_RemoteHost1){
		txtName = "./IdTxt/PicBaseId1.txt";
	}else if(remoteHost == m_RemoteHost2){
		txtName = "./IdTxt/PicBaseId2.txt";
	}else{
		txtName = "./IdTxt/PicBaseId3.txt";
	}

	mode_t mode = S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP | S_IROTH | S_IWOTH; // 0666  
  
	// 打开文件，没有则创建
	fd = open(txtName.c_str(),O_RDWR|O_CREAT, mode);
	if(fd < 0){
		log_message(ERROR,"open %s error: %s",txtName.c_str(),strerror(errno));
		return nullptr;
	}

	ret = read(fd,rBuf,sizeof(rBuf));
	// printf("ret = %d,rBuf = %s\n",ret,rBuf);
	if(ret == -1){
		log_message(ERROR,"read %s error",txtName.c_str());
		close(fd); 
		return nullptr;
	}else if(ret == 14){
		char batchNumBuf[4] = {0};
		memcpy(batchNumBuf,rBuf+10,3);
		batchNum = atoi(batchNumBuf);
		if(batchNum == 0){
			// printf("atoi error\n");
			log_message(ERROR,"atoi error. %s rBuf:%s",txtName.c_str(),rBuf);
		}
		batchNum ++;
		// printf("baseBatchNum = %d\n",baseBatchNum);
		if(batchNum > 999)
			batchNum = 1;
	}else{
		log_message(ERROR,"read %s error. ret:%d, rBuf:%s",txtName.c_str(),ret,rBuf);	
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
string UploadHttpClient::GetPicId(string& remoteHost)
{
	// 批次内序号
	int batchNum = 0;
	// 用于读取接收批次号+批次内序号
	char rBuf[17] = {0};
	// 文件描述符与接收返回值
	int fd, ret;
	string txtName;
	if(remoteHost == m_RemoteHost1){
		txtName = "./IdTxt/PicId1.txt";
	}else if(remoteHost == m_RemoteHost2){
		txtName = "./IdTxt/PicId2.txt";
	}else{
		txtName = "./IdTxt/PicId3.txt";
	}
	
	mode_t mode = S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP | S_IROTH | S_IWOTH; // 0666  
  
	// 打开文件，没有则创建
	fd = open(txtName.c_str(),O_RDWR|O_CREAT, mode);
	if(fd < 0){
		log_message(ERROR,"open %s error: %s",txtName.c_str(),strerror(errno));
		return nullptr;
	}

	ret = read(fd,rBuf,sizeof(rBuf));
	// printf("ret = %d,rBuf = %s\n",ret,rBuf);
	if(ret == -1){
		log_message(ERROR,"read %s error",txtName.c_str());
		close(fd); 
		return nullptr;
	}else if(ret == 17){
		char batchNumBuf[7] = {0};
		memcpy(batchNumBuf,rBuf+10,6);
		batchNum = atoi(batchNumBuf);
		if(batchNum == 0){
			printf("atoi error\n");
			log_message(ERROR,"atoi error. %s rBuf:%s",txtName.c_str(),rBuf);
		}
		batchNum ++;
		if(batchNum > 999999)
			batchNum = 1;
	}else{
		log_message(ERROR,"read %s error. ret:%d, rBuf:%s",txtName.c_str(),ret,rBuf);	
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
	snprintf(IdBuf,sizeof(IdBuf),"%s%s%s%06d\0",m_gantryId.c_str(),\
	m_cameraNum.c_str(),timestr,batchNum);
	// printf("IdBuf = %s\n",IdBuf);

	char wBuf[17] = {0};
	memcpy(wBuf,timestr,10);
	// 将数字转成6位字符串，并写入文件
	wBuf[10] = (batchNum/100000)+'0';
	wBuf[11] = (batchNum/10000)%10+'0';
	wBuf[12] = (batchNum/1000)%10+'0';
	wBuf[13] = (batchNum/100)%10+'0';
	wBuf[14] = (batchNum/10)%10+'0';
	wBuf[15] = (batchNum/1)%10+'0';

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
string UploadHttpClient::GetStateId(string& remoteHost)
{
	// 批次内序号
	int batchNum = 0;
	// 用于读取接收批次号+批次内序号
	char rBuf[14] = {0};
	// 文件描述符与接收返回值
	int fd, ret;
	string txtName;
	if(remoteHost == m_RemoteHost1){
		txtName = "./IdTxt/StateId1.txt";
	}else if(remoteHost == m_RemoteHost2){
		txtName = "./IdTxt/StateId2.txt";
	}else{
		txtName = "./IdTxt/StateId3.txt";
	}

	mode_t mode = S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP | S_IROTH | S_IWOTH; // 0666  
  
	// 打开文件，没有则创建
	fd = open(txtName.c_str(),O_RDWR|O_CREAT, mode);
	if(fd < 0){
		log_message(ERROR,"open %s error: %s",txtName.c_str(),strerror(errno));
		return nullptr;
	}

	ret = read(fd,rBuf,sizeof(rBuf));
	// printf("ret = %d,rBuf = %s\n",ret,rBuf);
	if(ret == -1){
		log_message(ERROR,"read %s error",txtName.c_str());
		close(fd); 
		return nullptr;
	}else if(ret == 14){
		char batchNumBuf[4] = {0};
		memcpy(batchNumBuf,rBuf+10,3);
		batchNum = atoi(batchNumBuf);
		if(batchNum == 0){
			// printf("atoi error\n");
			log_message(ERROR,"atoi error. %s rBuf:%s",rBuf);
		}
		batchNum ++;
		// printf("batchNum = %d\n",batchNum);
		if(batchNum > 999)
			batchNum = 1;
	}else{
		log_message(ERROR,"read %s error. ret:%d, rBuf:%s",txtName.c_str(),ret,rBuf);	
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
	    stringSignTemp += "filename="+new_filename;
    }

	// std::cout<<"stringSignTemp:"<<stringSignTemp<<std::endl;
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