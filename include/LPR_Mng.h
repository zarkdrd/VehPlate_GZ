#ifndef _LPR_MNG_H_
#define _LPR_MNG_H_

#include <string>
#include <thread>
#include <mutex>
#include <condition_variable>
#include "GPIO.h"

using std::string;
using std::thread;
using std::mutex;
using std::condition_variable;

// 牌识结果
typedef struct VIDEO_UPLOAD_PICTURE_JSON {
    string LicenseNoU8;         // 车牌号码UTF-8    String
    int LicenseColor;           // 车牌颜色	        Integer
    int BigLicenseLen;          // 大图大小	        Integer
    int SmaLicenseLen;          // 小图车牌大小     Integer
    string BigLicenseImage;     // 大图图片数据	    String base64
    string SmaLicenseImage;     // 小图车牌数据	    String base64
    string SmaLicenseBinImage;  // 车牌二值化数据   String base64
    string LPRTime;             // 识别时间%Y-%m-%dT%H:%M:%S
    double confidence;          // 可信度
    time_t uploadTime;          // 数据上传保存时间

    bool LPRResult;             // 车牌识别结果
    // string CapturePictureData;  // 抓拍图片数据
    // bool AdjustTimeResult;      // 校时结果
    // bool SetOsdResult;          // 设置相机字符叠加内容结果
    // bool ClearOsdResult;        // 清除相机字符叠加内容结果
    // string RtspUrl;             // RTSP视频流地址
    // bool RestartCameraResult;   // 重启相机结果

} LPR_Info;

/*车牌识别设备管理类*/
class LPR_Mng{
public:
    static LPR_Mng* getInstance(void)
    {
        static LPR_Mng instance;        // 车牌识别设备管理类单例
        return &instance;
    }
    void initLPRMng();
    int  startLPRMng();
    void stopLPRMng();
    friend void *LPRDeviceThread(void *arg);
    friend void *CoilThread(void *arg);

    void clearUploadInfo(void);
    LPR_Info *getUploadInfo(void);
    condition_variable *getUploadCV(void);
    mutex *getUploadMutex(void);
    
    void sendTriggerLPRCmd(void);
    // void sendCaptureCmd(void);
    // void sendAdjustTimeCmd(string timeStr);
    // void sendSetOsdCmd(int lineNum, std::string &osdInfo);
    // void sendClearOsdCmd(void);
    // void sendGetRtspUrlCmd(void);
    // void sendRestartCameraCmd(void);

    void uploadLPRResult(char *jsonStr,char *bigImageData,int bigImageSize,char *smallImageData,int smallImageSize);
    // void uploadCapturePicture(char *jsonStr);
    // void uploadAdjustTimeResult(char *jsonStr);
    // void uploadSetOsdResult(char *jsonStr);
    // void uploadRtspUrl(char *jsonStr);
    // void uploadRestartCameraResult(char *jsonStr);

    bool connetFlag;
private:
    LPR_Mng();                      // 私有化构造函数，禁止外部构造
    ~LPR_Mng();
    
    string m_connetServerIP;        // 连接车牌识别设备的服务器IP
    int m_connetServerPort;         // 连接车牌识别设备的服务器端口号

    int m_clientSocket;             // 车牌识别设备本地客户端套接字
    LPR_Info m_uploadInfo;          // 牌识结果结构体
    thread *t;                      // 车牌识别设备线程
    mutex m_uploadMutex;            // 保护上传牌识结果结构体的互斥锁
    condition_variable m_uploadCV;  // 控制等待上传完成的条件标量

    int m_coilThreadFlag;           // 监测线圈线程启动开关
    GPIO m_frontCoil;               // 车牌识别设备的前面线圈
    bool m_isReceiveFlag;           // 当线圈触发时是否接收到车牌数据
    mutex m_rFlagMutex;             // 保护公共变量m_isReceiveFlag的锁
    thread *m_pCoilThread;          // 监测实体线圈状态线程
};

#endif 
