/*************************************************************************
    > File Name: UploadHttpClient.h
    > Author: ARTC
    > Descripttion:
    > Created Time: 2024-04-16
 ************************************************************************/

#ifndef _UPLOAD_HTTPCLIENT_H_
#define _UPLOAD_HTTPCLIENT_H_

#include <iostream>
#include <string>
#include <map>
#include <vector>
#include <thread>
#include <mutex>
#include <condition_variable>
#include "LPR_Mng.h"

using std::string;
using std::map;
using std::vector;
using std::thread;
using std::mutex;
using std::condition_variable;

class UploadHttpClient
{
public:
    enum ReqType{INIT,BASE_INFO,FLOWING_INFO,IMG_INFO,STATE};
    static UploadHttpClient* getInstance();
    bool UploadStart();
    bool UploadStop();
    void UploadOneLPRData();
    void UploadStockLPRData();
    bool PushVehData(const LPR_Info& vehData);
private:
    UploadHttpClient();
    ~UploadHttpClient();
    void SendReqInit();
    bool SendBaseInfo();
    bool SendFlowingInfo(const string &picId,const LPR_Info *pLPR_Info);
    bool SendImgInfo(const string &picId,const LPR_Info *pLPR_Info);
    bool SendState();
    bool PostRequest(string& bodyStr, string& resultStr,const string& filenameStr);
    bool PostReqInit();                                                    
    bool PostReqBaseInfo();                                                
    int  PostReqFlowingInfo(const string &picId,const LPR_Info *pLPR_Info); 
    int  PostReqImgInfo(const string &picId,const LPR_Info *pLPR_Info);     
    bool PostReqState();                                                   
    void EncodeReqInit(string &bodyStr,string& filenameStr);
    void EncodeReqBaseInfo(string &bodyStr,string& filenameStr);
    void EncodeReqFlowingInfo(string &bodyStr,string& filenameStr,const string &picId,const LPR_Info *pLPR_Info);
    void EncodeReqImgInfo(string &bodyStr,string& filenameStr,const string &picId,const LPR_Info *pLPR_Info);
    void EncodeReqState(string &bodyStr,string& filenameStr);
    bool DecodeResponse(const string& respStr,enum ReqType type);
    string GetFilename(enum ReqType);              
    string GetPicBaseId();                         
    string GetPicId();                             
    string GetStateId();                            
    string GetStringSignTemp(map<string,string> &sortMap,const string &filenameStr="");
    void ToMD5Hex(const string &srcStr, string &encodedStr, string &encodedHexStr);
    
    void ClearTimeoutData();    
    bool waitingOneCV(void);                   
    friend void LPRDataThreadFun(UploadHttpClient* upClient);
    friend void StateThreadFun(UploadHttpClient* upClient);
    friend void DeleteThreadFun(UploadHttpClient* upClient);
    // 删除拷贝构造函数和赋值运算符，防止复制实例
    UploadHttpClient(const UploadHttpClient&) = delete;
    UploadHttpClient& operator=(const UploadHttpClient&) = delete;
private:
    string m_RemoteHost;            // 对方上位机服务器ip
    unsigned short m_RemotePort;    // 对方上位机服务器端口号
    string m_gantryId;              // 门架编号
    string m_gantryHex;             // ETC门架Hex值
    int m_gantryOrderNum;           // 门架顺序号 三位数（1上行，2下行）+序号（2位）
    int m_driveDir;                 // 行驶方向
    string m_cameraNum;             // 相机编号
    string m_ipAddress;             // 猜是相机IP地址
    int m_port;                     // 猜是相机端口号
    string m_laneNum;               // 车道编号
    string m_shootPosition;         // 拍摄位置，1-车头，2-车尾
    time_t m_startTime;             // 开机时间
    thread* LPRDataThread;          // 用于上传车牌数据的线程
    thread* stateThread;            // 用于上传状态信息的线程
    thread* deleteThread;           // 用于定时删除过时车牌数据线程
    bool uploadFlag;                // 上传线程标志位，用于控制线程结束

    vector<LPR_Info> LPR_Vector;    // 用于存放车牌数据的容器
    mutex vectorMutex;              // 用于保护存放车牌数据容器的互斥锁

};

#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

/*URL百分号解码，将%E4%BA%ACA99999转成京A99999*/
// int percent_to_UTF_8(const char input[], char output[],int outLen);

#ifdef __cplusplus
}
#endif // __cplusplus
#endif // _UPLOAD_HTTPCLIENT_H_
