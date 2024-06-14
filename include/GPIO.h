#ifndef GPIO_H
#define GPIO_H

class GPIO{
public:
    void initGpio(int _gpioNum);
    int  setGpioDirection(const char * direction);
    int  setGpioValue(int value);
    int  getGpioValue(void);
private:
    int m_gpioNum;
};
#endif