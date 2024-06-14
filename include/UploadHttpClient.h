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
    void UploadLPRDataToServer1();
    void UploadLPRDataToServer2();
    void UploadLPRDataToServer3();
    bool PushLPRData1(const LPR_Info& vehData);
    bool PushLPRData2(const LPR_Info& vehData);
    bool PushLPRData3(const LPR_Info& vehData);
private:
    UploadHttpClient();
    ~UploadHttpClient();
    void SendReqInit(string& remoteHost);
    bool SendBaseInfo(string& remoteHost);
    bool SendFlowingInfo(string& remoteHost,const string &picId,const LPR_Info *pLPR_Info);
    bool SendImgInfo(string& remoteHost,const string &picId,const LPR_Info *pLPR_Info);
    bool SendState(string& remoteHost);
    bool PostRequest(string& remoteHost,string& bodyStr, string& resultStr,const string& filenameStr);
    bool PostReqInit(string& remoteHost);                                                    
    bool PostReqBaseInfo(string& remoteHost);                                                
    int  PostReqFlowingInfo(string& remoteHost,const string &picId,const LPR_Info *pLPR_Info); 
    int  PostReqImgInfo(string& remoteHost,const string &picId,const LPR_Info *pLPR_Info);     
    bool PostReqState(string& remoteHost);                                                   
    void EncodeReqInit(string &bodyStr,string& filenameStr);
    void EncodeReqBaseInfo(string &bodyStr,string& filenameStr,string& remoteHost);
    void EncodeReqFlowingInfo(string &bodyStr,string& filenameStr,const string &picId,const LPR_Info *pLPR_Info);
    void EncodeReqImgInfo(string &bodyStr,string& filenameStr,const string &picId,const LPR_Info *pLPR_Info);
    void EncodeReqState(string &bodyStr,string& filenameStr,string& remoteHost);
    bool DecodeResponse(const string& respStr,enum ReqType type);
    string GetFilename(enum ReqType);              
    string GetPicBaseId(string& remoteHost);                         
    string GetPicId(string& remoteHost);                             
    string GetStateId(string& remoteHost);                            
    string GetStringSignTemp(map<string,string> &sortMap,const string &filenameStr="");
    void ToMD5Hex(const string &srcStr, string &encodedStr, string &encodedHexStr);
    
    void ClearTimeoutData(string& remoteHost);    
    bool waitingCV1(void);  
    bool waitingCV2(void);
    bool waitingCV3(void);                 
    friend void LPRDataThreadFun1(UploadHttpClient* upClient);
    friend void LPRDataThreadFun2(UploadHttpClient* upClient);
    friend void LPRDataThreadFun3(UploadHttpClient* upClient);
    friend void DeleteThreadFun(UploadHttpClient* upClient);
    // 删除拷贝构造函数和赋值运算符，防止复制实例
    UploadHttpClient(const UploadHttpClient&) = delete;
    UploadHttpClient& operator=(const UploadHttpClient&) = delete;
private:
    string m_RemoteHost1;           // 对方上位机服务器1的ip
    string m_RemoteHost2;           // 对方上位机服务器1的ip
    string m_RemoteHost3;           // 对方上位机服务器1的ip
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
    int m_deleteTI;                 // 删除容器中过时数据的时间间隔

    thread* LPRDataThread1;         // 用于上传车牌数据的线程
    thread* LPRDataThread2;
    thread* LPRDataThread3;
    thread* deleteThread;           // 用于定时删除过时车牌数据线程
    bool threadFlag;                // 上传线程标志位，用于控制线程结束

    vector<LPR_Info> LPR_Vector1;    // 用于存放车牌数据的容器
    mutex vectorMutex1;              // 用于保护存放车牌数据容器的互斥锁
    condition_variable LPR_CV1;      // 通知上传数据给服务器的条件变量

    vector<LPR_Info> LPR_Vector2;    // 用于存放车牌数据的容器
    mutex vectorMutex2;              // 用于保护存放车牌数据容器的互斥锁
    condition_variable LPR_CV2;      // 通知上传数据给服务器的条件变量

    vector<LPR_Info> LPR_Vector3;    // 用于存放车牌数据的容器
    mutex vectorMutex3;              // 用于保护存放车牌数据容器的互斥锁
    condition_variable LPR_CV3;      // 通知上传数据给服务器的条件变量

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
