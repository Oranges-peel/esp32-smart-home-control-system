// logic.cpp
#include "logic.h"
#include "actuators.h"
#include "sensors.h"
#include "modes.h"

AutoLogic::AutoLogic() {
  // 初始化模块引用
  actuatorsRef = nullptr;
  sensorsRef = nullptr;
  modeManagerRef = nullptr;
  
  // 初始化状态
  enabled = true;
  awayMode = false;
  controlsLocked = false;
  lastUpdateTime = 0;
  
  // 初始化光照控制状态
  resetLightControlState();
  
  // 初始化温度控制状态
  resetTemperatureControlState();
  
  // 初始化湿度控制状态
  resetHumidityControlState();
}

void AutoLogic::init(Actuators* actuators, Sensors* sensors, ModeManager* modeManager) {
  actuatorsRef = actuators;
  sensorsRef = sensors;
  modeManagerRef = modeManager;
  
  Serial.println("自动控制模块初始化完成");
  Serial.print("自动控制状态: ");
  Serial.println(enabled ? "启用" : "禁用");
}

void AutoLogic::update() {
  if (!enabled || !isSafeToControl()) return;
  
  unsigned long currentTime = millis();
  
  // 控制更新间隔
  if (!checkTimeInterval(lastUpdateTime, 100)) { // 每100ms更新一次
    return;
  }
  
  lastUpdateTime = currentTime;
  
  // 检查是否需要进入离家模式
  checkAwayMode();
  
  // 离家模式下不执行自动控制
  if (awayMode) {
    return;
  }
  
  // 如果有特殊光照调整流程在进行，先处理它
  if (lightControl.currentState != LIGHT_IDLE) {
    updateLightAdjustmentProcess();
    // 如果在调整流程中，跳过常规光照控制
    if (lightControl.currentState != LIGHT_IDLE) {
      // 只执行温度和湿度控制
      controlTemperature();
      controlHumidity();
      return;
    }
  }
  
  // 执行各项控制
  controlLight();
  controlTemperature();
  controlHumidity();
}

void AutoLogic::enable() {
  if (enabled) return;
  
  enabled = true;
  Serial.println("自动控制已启用");
  
  // 重置状态，确保从干净状态开始
  reset();
}

void AutoLogic::disable() {
  if (!enabled) return;
  
  enabled = false;
  Serial.println("自动控制已禁用");
  
  // 重置状态
  reset();
}

bool AutoLogic::isEnabled() const {
  return enabled;
}

void AutoLogic::enterAwayMode() {
  if (awayMode) return;
  
  awayMode = true;
  Serial.println("进入离家模式");
  
  // 锁定所有控制
  lockAllControls();
  
  // 关闭所有设备
  closeAllDevicesForAwayMode();
  
  // 重置光照控制状态
  resetLightControlState();
}

void AutoLogic::exitAwayMode() {
  if (!awayMode) return;
  
  awayMode = false;
  Serial.println("退出离家模式");
  
  // 解锁所有控制
  unlockAllControls();
  
  // 重置所有控制状态
  reset();
}

bool AutoLogic::isAwayMode() const {
  return awayMode;
}

void AutoLogic::reset() {
  resetLightControlState();
  resetTemperatureControlState();
  resetHumidityControlState();
  
  Serial.println("自动控制状态已重置");
}

void AutoLogic::lockAllControls() {
  if (controlsLocked) return;
  
  controlsLocked = true;
  Serial.println("所有自动控制已锁定");
}

void AutoLogic::unlockAllControls() {
  if (!controlsLocked) return;
  
  controlsLocked = false;
  Serial.println("所有自动控制已解锁");
}

bool AutoLogic::isLocked() const {
  return controlsLocked;
}

String AutoLogic::getControlStatus() const {
  String status = "自动控制: ";
  status += enabled ? "启用" : "禁用";
  status += ", 离家模式: ";
  status += awayMode ? "是" : "否";
  status += ", 锁定: ";
  status += controlsLocked ? "是" : "否";
  
  if (enabled && !awayMode && !controlsLocked) {
    status += "\n光照控制: ";
    status += (lightControl.curtainOpenForLight ? "窗帘已开" : "窗帘关闭");
    status += ", ";
    status += (lightControl.lightOnForLight ? "灯已开" : "灯关闭");
    status += ", 状态: ";
    switch (lightControl.currentState) {
      case LIGHT_IDLE: status += "空闲"; break;
      case LIGHT_WAIT_FOR_CURTAIN: status += "等待窗帘"; break;
      case LIGHT_CHECK_AFTER_CURTAIN: status += "检查光照"; break;
      case LIGHT_WAIT_FOR_LIGHT_OFF: status += "等待关灯"; break;
      case LIGHT_CHECK_AFTER_LIGHT_OFF: status += "检查关窗帘"; break;
    }
    
    status += "\n温度控制: ";
    status += (tempControl.fanRunning ? "风扇开" : "风扇关");
    status += ", ";
    status += (tempControl.heatLightOn ? "暖灯开" : "暖灯关");
    
    status += "\n湿度控制: ";
    status += (humidityControl.windowOpened ? "窗户开" : "窗户关");
    status += ", ";
    status += (humidityControl.fanRunningForHumidity ? "除湿风扇开" : "除湿风扇关");
    status += ", ";
    status += (humidityControl.humidifierRunning ? "加湿器开" : "加湿器关");
    status += ", 报警: ";
    status += (humidityControl.humidityAlarmTriggered ? "已触发" : "未触发");
  }
  
  return status;
}

// 光照控制
void AutoLogic::controlLight() {
  if (!actuatorsRef || !sensorsRef || !sensorsRef->isDataValid() || controlsLocked) {
    return;
  }
  
  unsigned long currentTime = millis();
  
  // 光照检查间隔：1秒
  if (!checkTimeInterval(lightControl.lastCheckTime, lightCheckInterval)) {
    return;
  }
  
  lightControl.lastCheckTime = currentTime;
  
  // 评估光照条件
  evaluateLightConditions();
}

// 评估光照条件
void AutoLogic::evaluateLightConditions() {
  if (!actuatorsRef || !sensorsRef || !sensorsRef->isDataValid()) {
    return;
  }
  
  uint16_t lightLevel = sensorsRef->getLightLevel();
  
  // 更新当前设备状态
  updateLightControlState();
  
  // 根据光照水平决定采取什么动作
  if (lightLevel < LIGHT_OPEN_CURTAIN) {
    // 光照不足，需要增加光照
    handleLightInsufficient();
  } else if (lightLevel > LIGHT_CLOSE_LIGHT) {
    // 光照过强，需要减少光照
    handleLightExcessive();
  } else {
    // 光照在舒适范围内，不需要调整
    Serial.print("光照舒适: ");
    Serial.print(lightLevel);
    Serial.println(" Lux");
  }
}

// 更新光照控制状态
void AutoLogic::updateLightControlState() {
  if (!actuatorsRef) return;
  
  int curtainPercent = actuatorsRef->getCurtainPercent();
  int mainLightPercent = actuatorsRef->getMainLightPercent();
  
  // 更新状态
  lightControl.curtainOpenForLight = (curtainPercent > 0);
  lightControl.lightOnForLight = (mainLightPercent > 0);
}

// 处理光照不足
void AutoLogic::handleLightInsufficient() {
  if (!actuatorsRef || !sensorsRef || !sensorsRef->isDataValid()) {
    return;
  }
  
  uint16_t lightLevel = sensorsRef->getLightLevel();
  
  Serial.print("光照不足: ");
  Serial.print(lightLevel);
  Serial.println(" Lux");
  
  // 省电优先级：先尝试开窗帘，不够再开灯
  if (!lightControl.curtainOpenForLight) {
    // 窗帘没有打开，先开窗帘
    actuatorsRef->setCurtainPercent(100);
    lightControl.curtainOpenForLight = true;
    
    // 开始调整流程：等待窗帘完全打开
    startLightAdjustmentProcess(true);
    
    Serial.println("自动控制：光照不足，打开窗帘");
    lightControl.lastActionTime = millis();
  } else {
    // 窗帘已经打开，检查是否需要开灯
    if (!lightControl.lightOnForLight && lightLevel < LIGHT_OPEN_LIGHT) {
      // 光照仍然不足，开灯
      actuatorsRef->setMainLightPercent(100);
      lightControl.lightOnForLight = true;
      
      Serial.println("自动控制：窗帘已开但光照仍不足，打开主灯");
      lightControl.lastActionTime = millis();
    }
  }
}

// 处理光照过强
void AutoLogic::handleLightExcessive() {
  if (!actuatorsRef || !sensorsRef || !sensorsRef->isDataValid()) {
    return;
  }
  
  uint16_t lightLevel = sensorsRef->getLightLevel();
  
  Serial.print("光照过强: ");
  Serial.print(lightLevel);
  Serial.println(" Lux");
  
  // 省电优先级：先尝试关灯，还太亮再关窗帘
  if (lightControl.lightOnForLight) {
    // 灯是打开的，先关灯
    actuatorsRef->setMainLightPercent(0);
    lightControl.lightOnForLight = false;
    
    // 开始调整流程：等待灯完全关闭
    startLightAdjustmentProcess(false);
    
    Serial.println("自动控制：光照过强，关闭主灯");
    lightControl.lastActionTime = millis();
  } else {
    // 灯已经关闭，检查是否需要关窗帘
    if (lightControl.curtainOpenForLight && lightLevel > LIGHT_CLOSE_CURTAIN) {
      // 光照仍然过强，关窗帘
      actuatorsRef->setCurtainPercent(0);
      lightControl.curtainOpenForLight = false;
      
      Serial.println("自动控制：主灯已关但光照仍过强，关闭窗帘");
      lightControl.lastActionTime = millis();
    }
  }
}

// 开始光照调整流程
void AutoLogic::startLightAdjustmentProcess(bool isOpeningCurtain) {
  if (isOpeningCurtain) {
    // 打开窗帘流程
    lightControl.currentState = LIGHT_WAIT_FOR_CURTAIN;
    lightControl.waitingForStabilization = true;
    lightControl.stabilizationStartTime = millis();
  } else {
    // 关闭灯流程
    lightControl.currentState = LIGHT_WAIT_FOR_LIGHT_OFF;
    lightControl.waitingForStabilization = true;
    lightControl.stabilizationStartTime = millis();
  }
}

// 更新光照调整流程
void AutoLogic::updateLightAdjustmentProcess() {
  if (lightControl.currentState == LIGHT_IDLE) return;
  
  unsigned long currentTime = millis();
  
  switch (lightControl.currentState) {
    case LIGHT_WAIT_FOR_CURTAIN:
      // 等待窗帘完全打开（2秒）
      if (currentTime - lightControl.stabilizationStartTime >= 2000) {
        // 窗帘已完全打开，进入检查阶段
        lightControl.currentState = LIGHT_CHECK_AFTER_CURTAIN;
        lightControl.stabilizationStartTime = currentTime;
        Serial.println("窗帘已完全打开，开始检查光照");
      }
      break;
      
    case LIGHT_CHECK_AFTER_CURTAIN:
      // 重新检测光照（等待1秒让传感器稳定）
      if (currentTime - lightControl.stabilizationStartTime >= 1000) {
        if (sensorsRef && sensorsRef->isDataValid()) {
          uint16_t lightLevel = sensorsRef->getLightLevel();
          
          if (lightLevel < LIGHT_OPEN_LIGHT) {
            // 光照仍然不足，开灯
            actuatorsRef->setMainLightPercent(100);
            lightControl.lightOnForLight = true;
            Serial.println("打开窗帘后光照仍不足，打开主灯");
          } else {
            Serial.println("打开窗帘后光照已足够，无需开灯");
          }
        }
        
        // 流程结束
        completeLightAdjustmentProcess();
      }
      break;
      
    case LIGHT_WAIT_FOR_LIGHT_OFF:
      // 等待灯完全关闭（1秒）
      if (currentTime - lightControl.stabilizationStartTime >= 1000) {
        // 灯已完全关闭，进入检查阶段
        lightControl.currentState = LIGHT_CHECK_AFTER_LIGHT_OFF;
        lightControl.stabilizationStartTime = currentTime;
        Serial.println("灯已完全关闭，开始检查光照");
      }
      break;
      
    case LIGHT_CHECK_AFTER_LIGHT_OFF:
      // 重新检测光照（等待1秒让传感器稳定）
      if (currentTime - lightControl.stabilizationStartTime >= 1000) {
        if (sensorsRef && sensorsRef->isDataValid()) {
          uint16_t lightLevel = sensorsRef->getLightLevel();
          
          if (lightLevel > LIGHT_CLOSE_CURTAIN && lightControl.curtainOpenForLight) {
            // 光照仍然过强，关窗帘
            actuatorsRef->setCurtainPercent(0);
            lightControl.curtainOpenForLight = false;
            Serial.println("关灯后光照仍过强，关闭窗帘");
          } else {
            Serial.println("关灯后光照适宜，无需关窗帘");
          }
        }
        
        // 流程结束
        completeLightAdjustmentProcess();
      }
      break;
  }
}

// 完成光照调整流程
void AutoLogic::completeLightAdjustmentProcess() {
  lightControl.currentState = LIGHT_IDLE;
  lightControl.waitingForStabilization = false;
  lightControl.stabilizationStartTime = 0;
  Serial.println("光照调整流程完成");
}

// 检查光照是否稳定
bool AutoLogic::isLightStabilized() const {
  unsigned long currentTime = millis();
  
  // 根据当前状态决定稳定时间
  switch (lightControl.currentState) {
    case LIGHT_WAIT_FOR_CURTAIN:
      // 窗帘刚打开，需要2秒稳定时间
      return (currentTime - lightControl.stabilizationStartTime >= 2000);
      
    case LIGHT_WAIT_FOR_LIGHT_OFF:
      // 灯刚关闭，需要1秒稳定时间
      return (currentTime - lightControl.stabilizationStartTime >= 1000);
      
    default:
      // 其他状态，默认1秒
      return (currentTime - lightControl.stabilizationStartTime >= 1000);
  }
}

// 检查是否需要进入离家模式
void AutoLogic::checkAwayMode() {
  if (!sensorsRef || awayMode || controlsLocked) return;
  
  unsigned long currentTime = millis();
  
  // 检查人员状态（只用于离家模式）
  bool currentPersonState = sensorsRef->isPersonDetected();
  
  // 人员状态变化处理
  if (currentPersonState != lightControl.lastPersonState) {
    lightControl.lastPersonState = currentPersonState;
    lightControl.lastPersonChangeTime = currentTime;
    
    if (currentPersonState) {
      // 检测到人员，退出离家模式
      if (awayMode) {
        exitAwayMode();
        Serial.println("检测到人员，退出离家模式");
      }
    } else {
      // 人员离开，开始计时
      Serial.println("人员离开，开始计时");
    }
  }
  
  // 检查是否达到离家时间（10分钟无人）
  if (!currentPersonState) {
    if (currentTime - lightControl.lastPersonChangeTime > awayModeCheckInterval) {
      // 进入离家模式
      enterAwayMode();
    }
  }
}

// 温度控制
void AutoLogic::controlTemperature() {
  if (!actuatorsRef || !sensorsRef || !sensorsRef->isDataValid() || controlsLocked) {
    return;
  }
  
  unsigned long currentTime = millis();
  if (!checkTimeInterval(tempControl.lastCheckTime, tempCheckInterval)) {
    return;
  }
  
  tempControl.lastCheckTime = currentTime;
  
  float temperature = sensorsRef->getTemperature();
  
  // 风扇控制
  if (temperature > TEMP_FAN_ON) {
    if (!tempControl.fanRunning) {
      actuatorsRef->setFan(true);
      tempControl.fanRunning = true;
      Serial.println("自动控制：温度过高，打开风扇");
    }
  } else if (temperature < TEMP_FAN_OFF) {
    if (tempControl.fanRunning) {
      // 检查风扇是否因为湿度而需要保持打开
      if (!humidityControl.fanRunningForHumidity) {
        actuatorsRef->setFan(false);
        tempControl.fanRunning = false;
        Serial.println("自动控制：温度适宜，关闭风扇");
      }
    }
  }
  
  // 暖灯控制
  if (temperature < TEMP_HEAT_ON) {
    if (!tempControl.heatLightOn) {
      actuatorsRef->setWarmLightPercent(100); // 完全打开暖灯
      tempControl.heatLightOn = true;
      Serial.println("自动控制：温度过低，打开暖灯");
    }
  } else if (temperature > TEMP_HEAT_OFF) {
    if (tempControl.heatLightOn) {
      actuatorsRef->setWarmLightPercent(0); // 关闭暖灯
      tempControl.heatLightOn = false;
      Serial.println("自动控制：温度适宜，关闭暖灯");
    }
  }
}

// 湿度控制：加入延迟报警机制
void AutoLogic::controlHumidity() {
  if (!actuatorsRef || !sensorsRef || !sensorsRef->isDataValid() || controlsLocked) {
    return;
  }
  
  unsigned long currentTime = millis();
  if (!checkTimeInterval(humidityControl.lastCheckTime, humidityCheckInterval)) {
    return;
  }
  
  humidityControl.lastCheckTime = currentTime;
  
  float humidity = sensorsRef->getHumidity();
  
  // 湿度过高控制（>70%）
  if (humidity > HUMI_WINDOW_ON) {
    // 第一次检测到湿度过高，记录开始时间
    if (humidityControl.humidityHighStartTime == 0) {
      humidityControl.humidityHighStartTime = currentTime;
      Serial.print("检测到湿度过高（");
      Serial.print(humidity);
      Serial.println("%），开始10分钟计时...");
    }
    
    // 计算已经持续的时间
    unsigned long duration = currentTime - humidityControl.humidityHighStartTime;
    
    // 打开窗户和风扇（如果还没打开）
    if (!humidityControl.windowOpened) {
      actuatorsRef->setWindowPercent(100);
      humidityControl.windowOpened = true;
      Serial.println("自动控制：湿度过高，打开窗户");
    }
    
    if (!humidityControl.fanRunningForHumidity) {
      actuatorsRef->setFan(true);
      humidityControl.fanRunningForHumidity = true;
      Serial.println("自动控制：湿度过高，打开风扇");
    }
    
    // 检查是否已经持续10分钟且未触发过报警
    if (duration > humidityAlarmDelay && !humidityControl.humidityAlarmTriggered) {
      // 10分钟后再次确认湿度是否仍然高于70%
      if (humidity > HUMI_WINDOW_ON) {
        if (modeManagerRef) {
          modeManagerRef->triggerAlarm(ALARM_HUMIDITY);
          humidityControl.humidityAlarmTriggered = true;
          Serial.println("自动控制：湿度持续10分钟高于70%，触发报警");
        }
      }
    } else if (!humidityControl.humidityAlarmTriggered) {
      // 如果还没到10分钟，显示剩余时间
      unsigned long remainingTime = humidityAlarmDelay - duration;
      Serial.print("湿度报警倒计时：");
      Serial.print(remainingTime / 1000);
      Serial.println("秒");
    }
  } 
  else if (humidity < HUMI_WINDOW_OFF) {
    // 湿度恢复正常（<65%）
    
    // 如果之前有计时，现在重置
    if (humidityControl.humidityHighStartTime != 0) {
      humidityControl.humidityHighStartTime = 0;
      Serial.println("湿度恢复正常，重置计时器");
    }
    
    // 如果已经触发了报警，清除报警
    if (humidityControl.humidityAlarmTriggered && modeManagerRef) {
      modeManagerRef->clearAlarm();
      humidityControl.humidityAlarmTriggered = false;
      Serial.println("自动控制：湿度恢复正常，清除报警");
    }
    
    // 关闭窗户（如果是因为湿度而打开的）
    if (humidityControl.windowOpened) {
      actuatorsRef->setWindowPercent(0);
      humidityControl.windowOpened = false;
      Serial.println("自动控制：湿度恢复正常，关闭窗户");
    }
    
    // 关闭风扇（如果是因为湿度而打开的）
    if (humidityControl.fanRunningForHumidity) {
      // 检查风扇是否因为温度而需要保持打开
      if (!tempControl.fanRunning) {
        actuatorsRef->setFan(false);
      }
      humidityControl.fanRunningForHumidity = false;
      Serial.println("自动控制：湿度恢复正常，关闭除湿风扇");
    }
  }
  
  // 湿度过低控制（<40%）
  if (humidity < HUMI_HUMID_ON) {
    if (!humidityControl.humidifierRunning) {
      actuatorsRef->setHumidifier(true);
      humidityControl.humidifierRunning = true;
      Serial.println("自动控制：湿度过低，打开加湿器");
    }
  } else if (humidity > HUMI_HUMID_OFF) {
    if (humidityControl.humidifierRunning) {
      actuatorsRef->setHumidifier(false);
      humidityControl.humidifierRunning = false;
      Serial.println("自动控制：湿度适宜，关闭加湿器");
    }
  }
}

// 离家模式时关闭所有设备
void AutoLogic::closeAllDevicesForAwayMode() {
  if (!actuatorsRef) return;
  
  Serial.println("离家模式：关闭所有设备");
  
  // 关闭所有可自动控制的设备
  actuatorsRef->setFan(false);
  actuatorsRef->setHumidifier(false);
  actuatorsRef->setCurtainPercent(0);
  actuatorsRef->setWindowPercent(0);
  actuatorsRef->setWarmLightPercent(0);
  actuatorsRef->setMainLightPercent(0);
  
  // 重置状态
  lightControl.curtainOpenForLight = false;
  lightControl.lightOnForLight = false;
  lightControl.waitingForStabilization = false;
  lightControl.currentState = LIGHT_IDLE;
}

// 重置光照控制状态
void AutoLogic::resetLightControlState() {
  lightControl.curtainOpenForLight = false;
  lightControl.lightOnForLight = false;
  lightControl.lastPersonState = false;
  lightControl.lastPersonChangeTime = 0;
  lightControl.lastCheckTime = 0;
  lightControl.lastActionTime = 0;
  lightControl.waitingForStabilization = false;
  lightControl.stabilizationStartTime = 0;
  lightControl.currentState = LIGHT_IDLE;
}

// 重置温度控制状态
void AutoLogic::resetTemperatureControlState() {
  tempControl.fanRunning = false;
  tempControl.heatLightOn = false;
  tempControl.lastCheckTime = 0;
}

// 重置湿度控制状态
void AutoLogic::resetHumidityControlState() {
  humidityControl.windowOpened = false;
  humidityControl.fanRunningForHumidity = false;
  humidityControl.humidifierRunning = false;
  humidityControl.humidityHighStartTime = 0;
  humidityControl.humidityAlarmTriggered = false;
  humidityControl.lastCheckTime = 0;
}

// 时间检查
bool AutoLogic::checkTimeInterval(unsigned long lastTime, unsigned long interval) const {
  return (millis() - lastTime >= interval);
}

// 安全检查
bool AutoLogic::isSafeToControl() const {
  // 系统必须开启且不在云端模式
  if (!modeManagerRef || !modeManagerRef->isSystemOn()) {
    return false;
  }
  
  // 只有常态模式下才执行自动控制
  if (modeManagerRef->getCurrentMode() != MODE_NORMAL) {
    return false;
  }
  
  return true;
}
