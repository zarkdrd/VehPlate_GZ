/*************************************************************************
    > File Name: GetConfigParam.h
    > Author: ARTC
    > Description: 读取配置文件参数
    > Created Time: 2024-09-22
 ************************************************************************/
#pragma once
#ifndef _GETCONFIGPARAM_H_
#define _GETCONFIGPARAM_H_

#include <string>

using std::string;

// 读取车牌相机设备数据的TCP服务器IP
string GetLPRServerHost(void);
// 读取车牌相机设备数据的TCP服务器端口
int GetLPRServerPort(void);
// 读取收费系统的HTTP服务器1的IP
string GetRemoteHost1(void);
// 
string GetRemoteHost2(void);
// 
string GetRemoteHost3(void);
// 读取收费系统的HTTP服务器端口号
int GetRemotePort(void);
// 读取门架编号
string GetGantryId(void);
// 读取相机编号
string GetCameraNum(void);
// 读取相机IP地址（猜）
string GetIpaddress(void);
// 读取相机端口号(猜)
int GetPort(void);
// 读取车道编号
string GetLaneNum(void);
// 读取拍摄位置
string GetShootPosition(void);
// 读取门架顺序号
int GetGantryOrderNum(void);
// 读取日志路径
string GetLogPath(void);
//
int GetDeleteTI(void);

int GetCoilGpioNum(void);

int GetCoilThreadFlag(void);

#endif // _GETCONFIGPARAM_H_
