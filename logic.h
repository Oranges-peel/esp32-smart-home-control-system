// logic.h
#ifndef LOGIC_H
#define LOGIC_H

#include <Arduino.h>
#include "config.h"

// 前向声明
class Actuators;
class Sensors;
class ModeManager;

class AutoLogic {
public:
  // 构造函数
  AutoLogic();
  
  // 初始化，设置模块引用
  void init(Actuators* actuators, Sensors* sensors, ModeManager* modeManager);
  
  // 更新自动控制逻辑（需在loop中定期调用）
  void update();
  
  // 启用/禁用自动控制
  void enable();
  void disable();
  bool isEnabled() const;
  
  // 离家模式管理
  void enterAwayMode();      // 进入离家模式
  void exitAwayMode();       // 退出离家模式
  bool isAwayMode() const;   // 是否在离家模式
  
  // 重置状态
  void reset();
  
  // 获取控制状态
  String getControlStatus() const;
  
  // 应用锁管理（防止自动控制与手动控制冲突）
  void lockAllControls();    // 锁定所有自动控制
  void unlockAllControls();  // 解锁所有自动控制
  bool isLocked() const;     // 是否被锁定
  
private:
  // 模块引用
  Actuators* actuatorsRef;
  Sensors* sensorsRef;
  ModeManager* modeManagerRef;
  
  // 控制状态
  bool enabled;              // 自动控制是否启用
  bool awayMode;             // 是否在离家模式
  bool controlsLocked;       // 控制是否被锁定
  
  // 光照控制状态 - 重新设计
  struct {
    bool curtainOpenForLight;    // 窗帘是否因光照不足而打开
    bool lightOnForLight;        // 灯是否因光照不足而打开
    bool lastPersonState;        // 上次人员状态（仅用于离家模式）
    unsigned long lastPersonChangeTime; // 上次人员状态变化时间
    unsigned long lastCheckTime; // 上次检查时间
    unsigned long lastActionTime; // 上次执行动作时间
    bool waitingForStabilization; // 是否在等待稳定
    unsigned long stabilizationStartTime; // 稳定等待开始时间
    LightControlState currentState; // 当前状态（用于特殊流程）
  } lightControl;
  
  // 温度控制状态
  struct {
    bool fanRunning;             // 风扇是否在运行
    bool heatLightOn;            // 暖灯是否打开
    unsigned long lastCheckTime; // 上次检查时间
  } tempControl;
  
  // 湿度控制状态
  struct {
    bool windowOpened;           // 窗户是否打开
    bool fanRunningForHumidity;  // 是否因湿度而运行风扇
    bool humidifierRunning;      // 加湿器是否运行
    unsigned long humidityHighStartTime; // 湿度过高开始时间（0表示未开始）
    bool humidityAlarmTriggered; // 湿度报警是否已触发
    unsigned long lastCheckTime; // 上次检查时间
  } humidityControl;
  
  // 上次更新时间
  unsigned long lastUpdateTime;
  
  // 控制间隔（毫秒）
  const unsigned long lightCheckInterval = 1000;    // 光照检查间隔：1秒
  const unsigned long tempCheckInterval = 5000;     // 温度检查间隔：5秒
  const unsigned long humidityCheckInterval = 10000; // 湿度检查间隔：10秒
  const unsigned long awayModeCheckInterval = 600000; // 离家模式检查间隔：10分钟
  
  // 湿度报警相关常量
  const unsigned long humidityAlarmDelay = 600000;  // 湿度报警延迟：10分钟（600000毫秒）
  
  // 内部控制函数
  void controlLight();      // 光照控制
  void controlTemperature(); // 温度控制
  void controlHumidity();   // 湿度控制
  void checkAwayMode();     // 检查是否需要进入离家模式
  
  // 光照控制辅助函数
  void evaluateLightConditions();     // 评估光照条件
  void handleLightInsufficient();     // 处理光照不足
  void handleLightExcessive();        // 处理光照过强
  void updateLightControlState();     // 更新光照控制状态
  bool isLightStabilized() const;     // 检查光照是否稳定
  
  // 特殊光照控制流程（用于需要等待的情况）
  void startLightAdjustmentProcess(bool isOpeningCurtain);
  void updateLightAdjustmentProcess();
  void completeLightAdjustmentProcess();
  
  // 设备控制辅助函数
  void closeAllDevicesForAwayMode();  // 离家模式时关闭所有设备
  
  // 状态重置函数
  void resetLightControlState();
  void resetTemperatureControlState();
  void resetHumidityControlState();
  
  // 时间检查
  bool checkTimeInterval(unsigned long lastTime, unsigned long interval) const;
  
  // 安全检查
  bool isSafeToControl() const;
};

#endif // LOGIC_H
