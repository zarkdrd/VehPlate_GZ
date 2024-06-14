#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include "GPIO.h"

/*创建gpio文件*/
void GPIO::initGpio(int _gpioNum)   //n是管脚编号
{
    m_gpioNum = _gpioNum;
    FILE * fp = fopen("/sys/class/gpio/export","w");
    if (fp == NULL)
        perror("export open filed");
    else
        fprintf(fp,"%d",m_gpioNum);
    
    fclose(fp);
}

/*设置gpio方向*/
int GPIO::setGpioDirection(const char * direction) //n是管脚编号，direction选"in"/"out"
{
    char path[100] = {0};
    sprintf(path,"/sys/class/gpio/gpio%d/direction",m_gpioNum);
    FILE * fp = fopen(path,"w");
    if(fp == NULL)
        perror("direction open filed");
    else
        fprintf(fp,"%s",direction);
    fclose(fp);
    return 0;
}

/*设置gpio电平*/
int GPIO::setGpioValue(int value)
{
    char path[64]={0};
    snprintf(path,sizeof(path),"/sys/class/gpio/gpio%d/value",m_gpioNum);
    FILE * fp =fopen(path,"w");
    if(fp == NULL)
        perror("value open filed");
    else
        fprintf(fp,"%d",value);
    fclose(fp);
    return 0;
}

/*获取gpio电平*/
int GPIO::getGpioValue()
{
    char path[64]={0};
    char value_str[3]={0};
    int fd;

    snprintf(path,sizeof(path),"/sys/class/gpio/gpio%d/value",m_gpioNum);
    fd = open(path,O_RDONLY);
    if(fd < 0){
        perror("Failed to open gpio value for reading!");
        return -1;
    }

    if(read(fd,value_str,3) < 0){
        perror("Failed to read value!");
        return -1;
    }

    close(fd);
    return (atoi(value_str));
}