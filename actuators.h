// actuators.h
#ifndef ACTUATORS_H
#define ACTUATORS_H

#include <Arduino.h>
#include "config.h"

class Actuators {
public:
  // 构造函数和初始化
  Actuators();
  void init();
  
  // 继电器控制
  void setFan(bool state);
  void setHumidifier(bool state);
  bool getFanState() const;
  bool getHumidifierState() const;
  
  // 舵机控制（百分比控制）
  void setCurtainPercent(int percent);  // 0-100%
  void setWindowPercent(int percent);   // 0-100%
  int getCurtainPercent() const;
  int getWindowPercent() const;
  
  // LED控制（注意：灌电流接法，反向逻辑！）
  void setRedLED(bool state);           // 红色LED - 电源指示
  void setGreenLED(bool state);         // 绿色LED - 布防指示
  void setBlueLED(bool state);          // 蓝色LED - 报警指示
  void setWarmLightPercent(int percent); // 暖灯亮度 0-100%
  void setMainLightPercent(int percent); // 主灯亮度 0-100%
  
  // 蜂鸣器控制
  void setBuzzer(bool state);
  void beepShort();                     // 短鸣一声
  void alarmBeep();                     // 报警鸣叫
  void fireAlarmBeep();                 // 火灾报警鸣叫
  
  // 获取设备状态
  bool getWarmLightState() const;
  bool getMainLightState() const;
  int getWarmLightPercent() const;
  int getMainLightPercent() const;
  bool getBlueLEDState() const;
  
  // 百分比转换函数
  static int percentToAngle(int percent, int minAngle, int maxAngle);
  static int angleToPercent(int angle, int minAngle, int maxAngle);
  
private:
  // 设备状态变量
  bool fanState;
  bool humidifierState;
  int curtainPercent;
  int windowPercent;
  bool redLEDState;
  bool greenLEDState;
  bool blueLEDState;
  int warmLightPercent;
  int mainLightPercent;
  
  // PWM通道设置
  void setupPWMChannels();
  
  // 设置LED亮度（内部函数，处理反向逻辑）
  void setLEDBrightness(int pin, int percent, int channel);
  
  // 设置舵机角度（内部函数）
  void setServoAngle(int pin, int angle, int channel);
};

#endif // ACTUATORS_H
