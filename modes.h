// modes.h
#ifndef MODES_H
#define MODES_H

#include <Arduino.h>
#include "config.h"

// 前向声明
class Actuators;
class Sensors;
class OLED;
class Buttons;
class AutoLogic;

class ModeManager {
public:
  // 构造函数
  ModeManager();
  
  // 初始化，设置其他模块引用
  void init(Actuators* actuators, Sensors* sensors, OLED* oled, 
            Buttons* buttons, AutoLogic* autoLogic);
  
  // 电源管理
  bool isSystemOn() const;           // 检查系统是否开启
  void turnOnSystem();               // 开启系统
  void turnOffSystem();              // 关闭系统（进入待机）
  void toggleSystemPower();          // 切换系统电源状态
  
  // 模式管理
  SystemMode getCurrentMode() const; // 获取当前模式
  void setMode(SystemMode mode);     // 设置模式
  void switchToNextMode();           // 切换到下一个模式
  
  // 手动模式管理
  int getSelectedActuator() const;   // 获取选中的执行器索引
  void selectNextActuator();         // 选择下一个执行器
  void toggleSelectedActuator();     // 切换选中执行器的开关状态
  
  // 手动调整功能
  void startManualAdjustment();      // 开始手动调整
  void stopManualAdjustment();       // 停止手动调整
  void updateManualAdjustment();     // 更新手动调整
  bool isAdjusting() const;          // 是否正在调整
  
  // 报警管理
  void triggerAlarm(AlarmType alarmType); // 触发报警
  void clearAlarm();                     // 清除报警
  bool isAlarmActive() const;            // 检查是否有报警
  
  // 云端模式
  void enterCloudMode();                 // 进入云端模式
  void exitCloudMode();                  // 退出云端模式
  bool isInCloudMode() const;            // 是否在云端模式
  
  // 更新函数（需要在主循环中调用）
  void update();
  
  // 获取系统状态字符串（用于显示）
  String getModeString() const;                         // 获取当前模式字符串
  String getModeString(SystemMode mode) const;          // 获取指定模式字符串
  String getAlarmString() const;                        // 获取报警字符串
  
private:
  // 引用其他模块
  Actuators* actuatorsRef;
  Sensors* sensorsRef;
  OLED* oledRef;
  Buttons* buttonsRef;
  AutoLogic* autoLogicRef;
  
  // 系统状态
  bool systemPower;           // 系统电源状态（true=开启，false=关闭）
  SystemMode currentMode;     // 当前模式
  AlarmType activeAlarm;      // 当前报警类型
  bool alarmActive;           // 报警是否激活
  unsigned long alarmStartTime; // 报警开始时间
  
  // 手动模式状态
  int selectedActuator;       // 当前选中的执行器索引（0-5）
  
  // 手动调整状态
  struct {
    bool isAdjusting;         // 是否正在调整
    bool adjustDirection;     // 调整方向：true=增加，false=减少
    bool lastWasIncreasing;   // 上一次调整是增加方向
    unsigned long adjustStartTime; // 调整开始时间
    unsigned long lastAdjustTime;  // 上次调整时间
  } manualAdjustState;
  
  // 上次更新时间
  unsigned long lastUpdateTime;
  unsigned long lastSensorUpdateTime;
  
  // 云端模式状态
  bool cloudModeActive;
  
  // 内部函数
  void handleSystemOn();      // 系统开启处理
  void handleSystemOff();     // 系统关闭处理
  void handleModeChange(SystemMode oldMode, SystemMode newMode); // 模式切换处理
  
  // 模式特定的处理函数
  void processNormalMode();   // 常态模式处理
  void processSecurityMode(); // 布防模式处理
  void processManualMode();   // 手动模式处理
  void processCloudMode();    // 云端模式处理
  
  // 报警处理
  void processAlarm();        // 报警处理
  void autoClearAlarm();      // 自动清除报警（条件满足时）
  
  // 设备控制
  void turnOffAllDevices();   // 关闭所有设备
  void applySecurityModeSettings(); // 应用布防模式设置
  void exitSecurityModeSettings();  // 退出布防模式设置
  
  // 手动调整辅助函数
  int getCurrentActuatorPercent() const;
  void setCurrentActuatorPercent(int percent);
  bool determineAdjustDirection();
  
  // 时间检查
  bool checkTimeInterval(unsigned long lastTime, unsigned long interval);
};

#endif // MODES_H
