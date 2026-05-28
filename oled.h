// oled.h
#ifndef OLED_H
#define OLED_H

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_GFX.h>
#include "config.h"

// 前向声明
class Sensors;
class Actuators;

class OLED {
public:
  // 构造函数和初始化
  OLED();
  bool init();
  
  // 设置传感器和执行器引用
  void setSensorsReference(Sensors* sensors);
  void setActuatorsReference(Actuators* actuators);
  
  // 主要显示函数
  void showWelcomeScreen();
  void showNormalMode();
  void showSecurityMode();
  void showCloudMode();
  void showManualMode();
  
  // 更新显示（根据当前模式）
  void updateDisplay();
  
  // 设置当前模式
  void setCurrentMode(SystemMode mode);
  
  // 设置手动模式下的选中执行器
  void setManualSelectedActuator(int selectedIndex);
  
  // 显示报警状态
  void showAlarm(bool show);
  
  // 显示特定消息
  void showMessage(const String& message, int duration = 2000);
  
  // 清屏
  void clear();
  
  // 显示测试模式
  void showTestPattern();
  
private:
  // OLED对象
  Adafruit_SSD1306 display;
  
  // 引用
  Sensors* sensorsRef;
  Actuators* actuatorsRef;
  
  // 当前模式
  SystemMode currentMode;
  
  // 手动模式选中的执行器索引
  int manualSelectedIndex;
  
  // 报警状态
  bool alarmActive;
  
  // 内部显示函数
  void drawNormalScreen();
  void drawSecurityScreen();
  void drawCloudScreen();
  void drawManualScreen();
  
  // 通用绘制函数
  void drawCommonScreen(const String& modeName);
  
  // 绘制符号函数
  void drawOnSymbol(int x, int y);
  void drawOffSymbol(int x, int y);
  void drawArrow(int x, int y);
  
  // 显示设备状态缩写
  String getDeviceStatusAbbr(ActuatorType type);
  
  // 上次更新时间
  unsigned long lastUpdateTime;
  const unsigned long updateInterval = 1000; // 1秒更新一次
  
  // 显示尺寸常量
  static const int SCREEN_WIDTH = 128;
  static const int SCREEN_HEIGHT = 64;
  static const int CHAR_WIDTH = 6;
  static const int CHAR_HEIGHT = 8;
  
  // 行位置常量（调整后）
  static const int LINE1 = 0;
  static const int LINE2 = 10;
  static const int LINE3 = 20;
  static const int LINE4 = 30;
  static const int LINE5 = 40;
  static const int LINE6 = 50;
};

#endif // OLED_H
