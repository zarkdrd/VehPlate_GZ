/*************************************************************************
    > File Name: src/GetConfigParam.cpp
    > Author: ARTC
    > Descripttion:
    > Created Time: 2024-04-10
 ************************************************************************/

#include "GetConfigParam.h"
#include "Log_Message.h"
#include "Config.h"

using inifile::IniFile;
IniFile g_config("Config.ini");

// 读取车牌相机设备数据的TCP服务器IP
string GetLPRServerHost(void)
{
    string LPRServerHost;
    try{
        LPRServerHost = g_config.GetStringValue("TCP","LPRServerHost","0.0.0.0");
    }catch(string Msg){
        log_message(ERROR,"读取配置文件失败，原因是：%s",Msg.c_str());
        return nullptr;
    }
    catch(...){
        log_message(ERROR,"读取配置文件失败，原因未知");
        return nullptr;
    }
    log_message(INFO,"读取到配置文件信息，[TCP.LPRServerHost]:%s",LPRServerHost.c_str());

    return LPRServerHost;
}
// 读取车牌相机设备数据的TCP服务器端口
int GetLPRServerPort(void)
{
    int LPRServerPort;
    try{
        LPRServerPort = g_config.GetIntValue("TCP","LPRServerPort",8888);
    }catch(string Msg){
        log_message(ERROR,"读取配置文件失败，原因是：%s",Msg.c_str());
        return -1;
    }
    catch(...){
        log_message(ERROR,"读取配置文件失败，原因未知");
        return -1;
    }
    log_message(INFO,"读取到配置文件信息，[TCP.LPRServerPort]:%d",LPRServerPort);

    return LPRServerPort;
}
// 读取收费系统的服务器IP
string GetRemoteHost1(void)
{
    string RemoteHost1;
    try{
        RemoteHost1 = g_config.GetStringValue("HTTP","RemoteHost1","0.0.0.0");
    }catch(string Msg){
        log_message(ERROR,"读取配置文件失败，原因是：%s",Msg.c_str());
        return "";
    }
    catch(...){
        log_message(ERROR,"读取配置文件失败，原因未知");
        return "";
    }
    log_message(INFO,"读取到配置文件信息，[HTTP.RemoteHost1]:%s",RemoteHost1.c_str());

    return RemoteHost1;
}
string GetRemoteHost2(void)
{
    string RemoteHost2;
    try{
        RemoteHost2 = g_config.GetStringValue("HTTP","RemoteHost2","0.0.0.0");
    }catch(string Msg){
        log_message(ERROR,"读取配置文件失败，原因是：%s",Msg.c_str());
        return "";
    }
    catch(...){
        log_message(ERROR,"读取配置文件失败，原因未知");
        return "";
    }
    log_message(INFO,"读取到配置文件信息，[HTTP.RemoteHost2]:%s",RemoteHost2.c_str());

    return RemoteHost2;
}
string GetRemoteHost3(void)
{
    string RemoteHost3;
    try{
        RemoteHost3 = g_config.GetStringValue("HTTP","RemoteHost3","0.0.0.0");
    }catch(string Msg){
        log_message(ERROR,"读取配置文件失败，原因是：%s",Msg.c_str());
        return "";
    }
    catch(...){
        log_message(ERROR,"读取配置文件失败，原因未知");
        return "";
    }
    log_message(INFO,"读取到配置文件信息，[HTTP.RemoteHost3]:%s",RemoteHost3.c_str());

    return RemoteHost3;
}
// 读取收费系统的服务器端口号
int GetRemotePort(void)
{
    int RemotePort;
    try{
        RemotePort = g_config.GetIntValue("HTTP","RemotePort",0);
    }catch(string Msg){
        log_message(ERROR,"读取配置文件失败，原因是：%s",Msg.c_str());
        return -1;
    }
    catch(...){
        log_message(ERROR,"读取配置文件失败，原因未知");
        return -1;
    }
    log_message(INFO,"读取到配置文件信息，[HTTP.RemotePort]:%d",RemotePort);

    return RemotePort;

}
// 读取门架编号
string GetGantryId(void)
{
    string gantryId;
    try{
        gantryId = g_config.GetStringValue("BASE_INFO","gantryId","0000");
    }catch(string Msg){
        log_message(ERROR,"读取配置文件失败，原因是：%s",Msg.c_str());
        return nullptr;
    }
    catch(...){
        log_message(ERROR,"读取配置文件失败，原因未知");
        return nullptr;
    }
    log_message(INFO,"读取到配置文件信息，[BASE_INFO.gantryId]:%s",gantryId.c_str());

    return gantryId;

}
// 读取相机编号
string GetCameraNum(void)
{
    string cameraNum;
    try{
        cameraNum = g_config.GetStringValue("BASE_INFO","cameraNum","0000");
    }catch(string Msg){
        log_message(ERROR,"读取配置文件失败，原因是：%s",Msg.c_str());
        return nullptr;
    }
    catch(...){
        log_message(ERROR,"读取配置文件失败，原因未知");
        return nullptr;
    }
    log_message(INFO,"读取到配置文件信息，[BASE_INFO.cameraNum]:%s",cameraNum.c_str());

    return cameraNum;
}
// 读取相机IP地址（猜）
string GetIpaddress(void)
{
    string ipAddress;
    try{
        ipAddress = g_config.GetStringValue("BASE_INFO","ipAddress","0000");
    }catch(string Msg){
        log_message(ERROR,"读取配置文件失败，原因是：%s",Msg.c_str());
        return nullptr;
    }
    catch(...){
        log_message(ERROR,"读取配置文件失败，原因未知");
        return nullptr;
    }
    log_message(INFO,"读取到配置文件信息，[BASE_INFO.ipAddress]:%s",ipAddress.c_str());

    return ipAddress;
}
// 读取相机端口号(猜)
int GetPort(void)
{
    int port;
    try{
        port = g_config.GetIntValue("BASE_INFO","port",0);
    }catch(string Msg){
        log_message(ERROR,"读取配置文件失败，原因是：%s",Msg.c_str());
        return -1;
    }
    catch(...){
        log_message(ERROR,"读取配置文件失败，原因未知");
        return -1;
    }
    log_message(INFO,"读取到配置文件信息，[BASE_INFO.port]:%d",port);

    return port;

}
// 读取车道编号
string GetLaneNum(void)
{
    string laneNum;
    try{
        laneNum = g_config.GetStringValue("BASE_INFO","laneNum","0000");
    }catch(string Msg){
        log_message(ERROR,"读取配置文件失败，原因是：%s",Msg.c_str());
        return nullptr;
    }
    catch(...){
        log_message(ERROR,"读取配置文件失败，原因未知");
        return nullptr;
    }
    log_message(INFO,"读取到配置文件信息，[BASE_INFO.laneNum]:%s",laneNum.c_str());

    return laneNum;
}
// 读取拍摄位置
string GetShootPosition(void)
{
    string shootPosition;
    try{
        shootPosition = g_config.GetStringValue("BASE_INFO","shootPosition","0");
    }catch(string Msg){
        log_message(ERROR,"读取配置文件失败，原因是：%s",Msg.c_str());
        return nullptr;
    }
    catch(...){
        log_message(ERROR,"读取配置文件失败，原因未知");
        return nullptr;
    }
    log_message(INFO,"读取到配置文件信息，[BASE_INFO.shootPosition]:%s",shootPosition.c_str());

    return shootPosition;
}
// 读取门架顺序号
int GetGantryOrderNum(void)
{
    int gantryOrderNum;
    try{
        gantryOrderNum = g_config.GetIntValue("BASE_INFO","gantryOrderNum",0);
    }catch(string Msg){
        log_message(ERROR,"读取配置文件失败，原因是：%s",Msg.c_str());
        return -1;
    }
    catch(...){
        log_message(ERROR,"读取配置文件失败，原因未知");
        return -1;
    }
    log_message(INFO,"读取到配置文件信息，[BASE_INFO.gantryOrderNum]:%d",gantryOrderNum);

    return gantryOrderNum;
}
// 读取日志存放路径
string GetLogPath(void)
{
    string LogPath;
    try{
        LogPath = g_config.GetStringValue("INFO","LogPath","./log");
    }catch(string Msg){
        log_message(ERROR,"读取配置文件失败，原因是：%s",Msg.c_str());
        return nullptr;
    }
    catch(...){
        log_message(ERROR,"读取配置文件失败，原因未知");
        return nullptr;
    }
    log_message(INFO,"读取到配置文件信息，[INFO.LogPath]:%s",LogPath.c_str());

    return LogPath;
}
// 读取删除容器中过时数据的时间间隔
int GetDeleteTI(void)
{
    int DeleteTI;
    try{
        DeleteTI = g_config.GetIntValue("INFO","DeleteTI",0);
    }catch(string Msg){
        log_message(ERROR,"读取配置文件失败，原因是：%s",Msg.c_str());
        return -1;
    }
    catch(...){
        log_message(ERROR,"读取配置文件失败，原因未知");
        return -1;
    }
    log_message(INFO,"读取到配置文件信息，[INFO.DeleteTI]:%d",DeleteTI);

    return DeleteTI;
}

// 读取线圈的gpio编号
int GetCoilGpioNum(void)
{
    int CoilGpioNum;
    try{
        CoilGpioNum = g_config.GetIntValue("INFO","CoilGpioNum",0);
    }catch(string Msg){
        log_message(ERROR,"读取配置文件失败，原因是：%s",Msg.c_str());
        return -1;
    }
    catch(...){
        log_message(ERROR,"读取配置文件失败，原因未知");
        return -1;
    }
    log_message(INFO,"读取到配置文件信息，[INFO.CoilGpioNum]:%d",CoilGpioNum);

    return CoilGpioNum;
}

// 读取监测线圈线程启动开关
int GetCoilThreadFlag(void)
{
    int CoilThreadFlag;
    try{
        CoilThreadFlag = g_config.GetIntValue("INFO","CoilThreadFlag",0);
    }catch(string Msg){
        log_message(ERROR,"读取配置文件失败，原因是：%s",Msg.c_str());
        return -1;
    }
    catch(...){
        log_message(ERROR,"读取配置文件失败，原因未知");
        return -1;
    }
    log_message(INFO,"读取到配置文件信息，[INFO.CoilThreadFlag]:%d",CoilThreadFlag);

    return CoilThreadFlag;
}