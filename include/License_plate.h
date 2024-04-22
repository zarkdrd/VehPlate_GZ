/*************************************************************************
    > File Name: include/License_plate.h
    > Author: ARTC
    > Descripttion:
    > Created Time: 2024-04-10
 ************************************************************************/

#ifndef _INCLUDE_LICENSE_PLATE_H_
#define _INCLUDE_LICENSE_PLATE_H_

#include <iostream>

/**车牌识别结构体**/
struct license_plate {
    int status;					//指令状态
    int plateColor;				//车牌颜色
	std::string image;			//车辆图片
	std::string regTime;        //抓拍时间
	std::string plateImage;     //车牌图片
	std::string plateNumber;    //车牌号码
	std::string plateBinImage;  //车牌二值化图片
};

/*************************************************************************
    > explain:		手动触发牌识
    > Output param: 识别结果
    > return:		成功：true 失败：false
    > Created Time: 2024-04-10
 ************************************************************************/
bool license_plate_trigger(struct license_plate *plate);

/*************************************************************************
    > explain:		图片抓拍
    > Output param:	jpg图片base64字符串
    > return:		成功：true 失败：false
    > Created Time: 2024-04-10
 ************************************************************************/
bool license_plate_capture(std::string &imgData);

/*************************************************************************
    > explain:		牌识校时
    > Input param:	校时时间，格式 [yyyy-MM-dd HH:mm:ss]
    > return:		成功：true 失败：false
    > Created Time: 2024-04-10
 ************************************************************************/
bool license_plate_adjust_time(std::string license_plate_time);

/*************************************************************************
    > explain:		设置相机字符叠加内容
    > Input param:	行号 [1 ~ 6]
    > Input param:	叠加内容
    > return:		成功：true 失败：false
    > Created Time: 2024-04-10
 ************************************************************************/
bool license_plate_set_osd(int lineNum, std::string &osdInfo);

/*************************************************************************
    > explain:		清除相机字符叠加内容
    > return:		成功：true 失败：false
    > Created Time: 2024-04-10
 ************************************************************************/
bool license_plate_clear_osd(void);

/*************************************************************************
    > explain:		获取rtsp视频流地址
    > Input param:	码流类型 [1、主码流 2、辅码流 3、第三码流]
    > Output param: rtsp视频流地址
    > return:		成功：true 失败：false
    > Created Time: 2024-04-10
 ************************************************************************/
bool license_plate_get_rtsp_url(int streamType, std::string &rtspUrl);

/*************************************************************************
    > explain:		重新启动相机
    > return:		成功：true 失败：false
    > Created Time: 2024-04-10
 ************************************************************************/
bool license_plate_restart_camera(void);

#endif //_INCLUDE_LICENSE_PLATE_H_
