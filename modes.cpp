// modes.cpp - 模式管理模块实现
#include "modes.h"
#include "actuators.h"
#include "sensors.h"
#include "oled.h"
#include "buttons.h"
#include "logic.h"

ModeManager::ModeManager() {
  // 初始化状态变量
  systemPower = false;           // 默认系统关闭
  currentMode = MODE_NORMAL;     // 默认模式为常态
  activeAlarm = ALARM_NONE;      // 无报警
  alarmActive = false;
  alarmStartTime = 0;
  
  // 手动模式初始化
  selectedActuator = 0;          // 默认选中窗帘
  
  // 手动调整状态初始化
  manualAdjustState.isAdjusting = false;
  manualAdjustState.adjustDirection = true;
  manualAdjustState.lastWasIncreasing = true;
  manualAdjustState.adjustStartTime = 0;
  manualAdjustState.lastAdjustTime = 0;
  
  // 时间初始化
  lastUpdateTime = 0;
  lastSensorUpdateTime = 0;
  
  // 云端模式
  cloudModeActive = false;
  
  // 模块引用初始化为空
  actuatorsRef = nullptr;
  sensorsRef = nullptr;
  oledRef = nullptr;
  buttonsRef = nullptr;
}

void ModeManager::init(Actuators* actuators, Sensors* sensors, OLED* oled, 
                       Buttons* buttons, AutoLogic* autoLogic) {
  actuatorsRef = actuators;
  sensorsRef = sensors;
  oledRef = oled;
  buttonsRef = buttons;
  autoLogicRef = autoLogic; // 保存引用
  
  Serial.println("模式管理器初始化完成");
  Serial.print("系统初始状态: ");
  Serial.println(systemPower ? "开启" : "关闭");
}

bool ModeManager::isSystemOn() const {
  return systemPower;
}

void ModeManager::turnOnSystem() {
  if (systemPower) return; // 已经开启
  
  systemPower = true;
  Serial.println("系统开启");
  
  // 执行系统开启处理
  handleSystemOn();
}

void ModeManager::turnOffSystem() {
  if (!systemPower) return; // 已经关闭
  
  systemPower = false;
  Serial.println("系统关闭（进入待机）");
  
  // 执行系统关闭处理
  handleSystemOff();
}

void ModeManager::toggleSystemPower() {
  if (systemPower) {
    turnOffSystem();
  } else {
    turnOnSystem();
  }
}

SystemMode ModeManager::getCurrentMode() const {
  return currentMode;
}

void ModeManager::setMode(SystemMode mode) {
  if (mode == currentMode) return;
  
  SystemMode oldMode = currentMode;
  currentMode = mode;
  
  Serial.print("模式切换: ");
  Serial.print(getModeString(oldMode));
  Serial.print(" -> ");
  Serial.println(getModeString(currentMode));
  
  // 处理模式切换 - 传递旧模式和新模式
  handleModeChange(oldMode, currentMode);
}

void ModeManager::switchToNextMode() {
  if (!systemPower) return; // 系统关闭时不能切换模式
  
  // 模式循环：常态 -> 布防 -> 手动 -> 常态
  SystemMode nextMode;
  switch (currentMode) {
    case MODE_NORMAL:
      nextMode = MODE_SECURITY;
      break;
    case MODE_SECURITY:
      nextMode = MODE_MANUAL;
      break;
    case MODE_MANUAL:
      nextMode = MODE_NORMAL;
      break;
    case MODE_CLOUD:
      // 云端模式只能通过App退出，按键强制退出到常态模式
      nextMode = MODE_NORMAL;
      cloudModeActive = false;
      break;
    default:
      nextMode = MODE_NORMAL;
      break;
  }
  
  setMode(nextMode);
}

int ModeManager::getSelectedActuator() const {
  return selectedActuator;
}

void ModeManager::selectNextActuator() {
  if (!systemPower || currentMode != MODE_MANUAL) return;
  
  selectedActuator = (selectedActuator + 1) % ACTUATOR_COUNT;
  
  Serial.print("手动模式选中执行器: ");
  switch (selectedActuator) {
    case 0: Serial.println("窗帘"); break;
    case 1: Serial.println("窗户"); break;
    case 2: Serial.println("风扇"); break;
    case 3: Serial.println("加湿器"); break;
    case 4: Serial.println("暖灯"); break;
    case 5: Serial.println("主灯"); break;
  }
}

void ModeManager::toggleSelectedActuator() {
  if (!systemPower || currentMode != MODE_MANUAL) return;
  
  // 根据选中的执行器类型执行不同的操作
  switch (selectedActuator) {
    case 0: // 窗帘
      {
        int currentPercent = actuatorsRef->getCurtainPercent();
        int newPercent = (currentPercent > 0) ? 0 : 100;
        actuatorsRef->setCurtainPercent(newPercent);
        Serial.print("窗帘: ");
        Serial.println(newPercent > 0 ? "打开" : "关闭");
      }
      break;
      
    case 1: // 窗户
      {
        int currentPercent = actuatorsRef->getWindowPercent();
        int newPercent = (currentPercent > 0) ? 0 : 100;
        actuatorsRef->setWindowPercent(newPercent);
        Serial.print("窗户: ");
        Serial.println(newPercent > 0 ? "打开" : "关闭");
      }
      break;
      
    case 2: // 风扇
      {
        bool currentState = actuatorsRef->getFanState();
        actuatorsRef->setFan(!currentState);
        Serial.print("风扇: ");
        Serial.println(!currentState ? "打开" : "关闭");
      }
      break;
      
    case 3: // 加湿器
      {
        bool currentState = actuatorsRef->getHumidifierState();
        actuatorsRef->setHumidifier(!currentState);
        Serial.print("加湿器: ");
        Serial.println(!currentState ? "打开" : "关闭");
      }
      break;
      
    case 4: // 暖灯
      {
        int currentPercent = actuatorsRef->getWarmLightPercent();
        int newPercent = (currentPercent > 0) ? 0 : 100;
        actuatorsRef->setWarmLightPercent(newPercent);
        Serial.print("暖灯: ");
        Serial.println(newPercent > 0 ? "打开" : "关闭");
      }
      break;
      
    case 5: // 主灯
      {
        int currentPercent = actuatorsRef->getMainLightPercent();
        int newPercent = (currentPercent > 0) ? 0 : 100;
        actuatorsRef->setMainLightPercent(newPercent);
        Serial.print("主灯: ");
        Serial.println(newPercent > 0 ? "打开" : "关闭");
      }
      break;
  }
  
  // 蜂鸣器短鸣提示
  if (actuatorsRef) {
    actuatorsRef->beepShort();
  }
}

// 手动调整相关函数
int ModeManager::getCurrentActuatorPercent() const {
  if (!actuatorsRef) return 0;
  
  switch (selectedActuator) {
    case 0: return actuatorsRef->getCurtainPercent();   // 窗帘
    case 1: return actuatorsRef->getWindowPercent();    // 窗户
    case 4: return actuatorsRef->getWarmLightPercent(); // 暖灯
    case 5: return actuatorsRef->getMainLightPercent(); // 主灯
    default: return 0; // 风扇和加湿器没有百分比
  }
}

void ModeManager::setCurrentActuatorPercent(int percent) {
  if (!actuatorsRef) return;
  
  percent = constrain(percent, 0, 100);
  
  switch (selectedActuator) {
    case 0: actuatorsRef->setCurtainPercent(percent); break;
    case 1: actuatorsRef->setWindowPercent(percent); break;
    case 4: actuatorsRef->setWarmLightPercent(percent); break;
    case 5: actuatorsRef->setMainLightPercent(percent); break;
    default: break; // 风扇和加湿器没有百分比
  }
}

bool ModeManager::determineAdjustDirection() {
  int currentPercent = getCurrentActuatorPercent();
  
  // 规则：
  // 1. 如果是0%，只能增加
  // 2. 如果是100%，只能减少
  // 3. 如果是中间值，使用上一次的反方向
  if (currentPercent == 0) {
    return true; // 增加
  } else if (currentPercent == 100) {
    return false; // 减少
  } else {
    // 中间值：使用上一次的反方向
    return !manualAdjustState.lastWasIncreasing;
  }
}

void ModeManager::startManualAdjustment() {
  if (!systemPower || currentMode != MODE_MANUAL) return;
  
  // 检查选中的执行器是否支持百分比调整
  if (!(selectedActuator == 0 || selectedActuator == 1 || 
        selectedActuator == 4 || selectedActuator == 5)) {
    Serial.println("当前执行器不支持百分比调整");
    return;
  }
  
  // 确定调整方向
  manualAdjustState.adjustDirection = determineAdjustDirection();
  manualAdjustState.isAdjusting = true;
  manualAdjustState.adjustStartTime = millis();
  manualAdjustState.lastAdjustTime = millis();
  
  Serial.print("开始调整，方向: ");
  Serial.println(manualAdjustState.adjustDirection ? "增加" : "减少");
}

void ModeManager::updateManualAdjustment() {
  if (!manualAdjustState.isAdjusting) return;
  
  unsigned long currentTime = millis();
  
  // 每100ms调整1%，实现平滑调整
  if (currentTime - manualAdjustState.lastAdjustTime < 100) {
    return;
  }
  
  manualAdjustState.lastAdjustTime = currentTime;
  
  // 获取当前百分比
  int currentPercent = getCurrentActuatorPercent();
  
  // 计算新百分比
  int newPercent;
  if (manualAdjustState.adjustDirection) {
    newPercent = currentPercent + 1; // 增加
  } else {
    newPercent = currentPercent - 1; // 减少
  }
  
  // 边界检查
  newPercent = constrain(newPercent, 0, 100);
  
  // 如果达到边界，自动停止调整
  if (newPercent == currentPercent) {
    // 达到边界，停止调整
    stopManualAdjustment();
    Serial.println("达到边界，停止调整");
    return;
  }
  
  // 应用调整
  setCurrentActuatorPercent(newPercent);
  
  // 每调整10%打印一次信息
  if (newPercent % 10 == 0) {
    Serial.print("调整到: ");
    Serial.print(newPercent);
    Serial.println("%");
  }
}

void ModeManager::stopManualAdjustment() {
  if (!manualAdjustState.isAdjusting) return;
  
  manualAdjustState.isAdjusting = false;
  
  // 记录本次调整方向
  if (manualAdjustState.adjustDirection) {
    manualAdjustState.lastWasIncreasing = true;
  } else {
    manualAdjustState.lastWasIncreasing = false;
  }
  
  Serial.println("停止调整");
  
  // 记录最终百分比
  int finalPercent = getCurrentActuatorPercent();
  Serial.print("最终百分比: ");
  Serial.print(finalPercent);
  Serial.println("%");
}

bool ModeManager::isAdjusting() const {
  return manualAdjustState.isAdjusting;
}

void ModeManager::triggerAlarm(AlarmType alarmType) {
  if (!systemPower || alarmActive) return;
  
  activeAlarm = alarmType;
  alarmActive = true;
  alarmStartTime = millis();
  
  Serial.print("触发报警: ");
  switch (alarmType) {
    case ALARM_INTRUSION: Serial.println("入侵报警"); break;
    case ALARM_FIRE: Serial.println("火灾报警"); break;
    case ALARM_HUMIDITY: Serial.println("湿度过高报警"); break;
    default: Serial.println("未知报警"); break;
  }
  
  // 触发声光报警
  if (actuatorsRef) {
    actuatorsRef->alarmBeep();
    // 确保蓝灯在报警开始时是熄灭的，由processAlarm控制闪烁
    actuatorsRef->setBlueLED(false);
  }
}

void ModeManager::clearAlarm() {
  if (!alarmActive || !actuatorsRef) return;  // 改为 || 而不是 &&
  
  alarmActive = false;
  activeAlarm = ALARM_NONE;
  
  Serial.println("清除报警");
  
  // 关闭报警指示
  actuatorsRef->setBuzzer(false);
  actuatorsRef->setBlueLED(false);
  
  // 重置任何与报警相关的状态
  alarmStartTime = 0;
}

bool ModeManager::isAlarmActive() const {
  return alarmActive;
}

void ModeManager::enterCloudMode() {
  if (!systemPower) return;
  
  cloudModeActive = true;
  setMode(MODE_CLOUD);
  Serial.println("进入云端模式");
}

void ModeManager::exitCloudMode() {
  cloudModeActive = false;
  setMode(MODE_NORMAL);
  Serial.println("退出云端模式");
}

bool ModeManager::isInCloudMode() const {
  return cloudModeActive && currentMode == MODE_CLOUD;
}

void ModeManager::update() {
  unsigned long currentTime = millis();
  
  // 系统关闭时，只做最低限度的处理
  if (!systemPower) {
    // 系统待机状态，每5秒打印一次心跳（实际系统中可以关闭）
    if (checkTimeInterval(lastUpdateTime, 5000)) {
      Serial.println("系统待机中... (等待唤醒)");
      lastUpdateTime = currentTime;
    }
    return;
  }
  
  // 系统开启时的更新逻辑
  if (checkTimeInterval(lastUpdateTime, 100)) { // 每100ms更新一次
    // 更新OLED显示
    if (oledRef) {
      oledRef->setCurrentMode(currentMode);
      if (currentMode == MODE_MANUAL) {
        oledRef->setManualSelectedActuator(selectedActuator);
      }
      oledRef->showAlarm(alarmActive);
      oledRef->updateDisplay();
    }
    
    // 处理当前模式
    switch (currentMode) {
      case MODE_NORMAL:
        processNormalMode();
        break;
      case MODE_SECURITY:
        processSecurityMode();
        break;
      case MODE_MANUAL:
        processManualMode();
        break;
      case MODE_CLOUD:
        processCloudMode();
        break;
      default:
        break;
    }
    
    // 处理报警
    if (alarmActive) {
      processAlarm();
    }
    
    lastUpdateTime = currentTime;
  }
  
  // 更新传感器数据（每2秒一次）
  if (sensorsRef && checkTimeInterval(lastSensorUpdateTime, 2000)) {
    sensorsRef->updateAllSensors();
    lastSensorUpdateTime = currentTime;
  }
}

String ModeManager::getModeString() const {
  return getModeString(currentMode);
}

String ModeManager::getModeString(SystemMode mode) const {
  switch (mode) {
    case MODE_OFF: return "关机";
    case MODE_NORMAL: return "常态";
    case MODE_SECURITY: return "布防";
    case MODE_MANUAL: return "手动";
    case MODE_CLOUD: return "云端";
    default: return "未知";
  }
}

String ModeManager::getAlarmString() const {
  if (!alarmActive) return "无";
  
  switch (activeAlarm) {
    case ALARM_INTRUSION: return "入侵";
    case ALARM_FIRE: return "火灾";
    case ALARM_HUMIDITY: return "湿度";
    default: return "未知";
  }
}

void ModeManager::handleSystemOn() {
  Serial.println("执行系统开启处理");
  
  // 开启电源指示灯
  if (actuatorsRef) {
    actuatorsRef->setRedLED(true);
  }
  
  // 显示欢迎界面
  if (oledRef) {
    oledRef->showWelcomeScreen();
  }
  
  // 设置初始模式
  setMode(MODE_NORMAL);
}

void ModeManager::handleSystemOff() {
  Serial.println("执行系统关闭处理");
  
  // 关闭所有设备
  turnOffAllDevices();
  
  // 关闭指示灯
  if (actuatorsRef) {
    actuatorsRef->setRedLED(false);
    actuatorsRef->setGreenLED(false);  // 确保绿灯关闭
    actuatorsRef->setBlueLED(false);
  }
  
  // 清除OLED显示
  if (oledRef) {
    oledRef->clear();
  }
  
  // 重置状态
  currentMode = MODE_NORMAL;
  selectedActuator = 0;
  alarmActive = false;
  cloudModeActive = false;
  
  // 重置手动调整状态
  manualAdjustState.isAdjusting = false;
}

void ModeManager::handleModeChange(SystemMode oldMode, SystemMode newMode) {
  // 如果是从布防模式切换到其他模式，关闭绿色LED
  if (oldMode == MODE_SECURITY && newMode != MODE_SECURITY) {
    exitSecurityModeSettings();
  }
  
  // 清除报警
  clearAlarm();

  // 如果切换到常态模式，启用自动控制
  if (newMode == MODE_NORMAL && autoLogicRef) {
    autoLogicRef->enable();
    autoLogicRef->exitAwayMode(); // 确保退出离家模式
    Serial.println("切换到常态模式，启用自动控制");
  }
  
  // 如果从常态模式切换到其他模式，禁用自动控制
  if (oldMode == MODE_NORMAL && newMode != MODE_NORMAL && autoLogicRef) {
    autoLogicRef->disable();
    autoLogicRef->exitAwayMode(); // 确保退出离家模式
    Serial.println("离开常态模式，禁用自动控制");
  }
  
  // 根据新模式执行特定操作
  switch (newMode) {
    case MODE_SECURITY:
      applySecurityModeSettings();
      break;
      
    case MODE_MANUAL:
      // 手动模式初始化
      selectedActuator = 0;
      break;
      
    case MODE_CLOUD:
      // 云端模式初始化
      // 这里可以添加云端连接等操作
      break;
      
    default:
      break;
  }
  
  // 蜂鸣器提示音
  if (actuatorsRef) {
    actuatorsRef->beepShort();
  }
}

// modes.cpp - 修改processNormalMode函数
void ModeManager::processNormalMode() {
  // 常态模式下的自动控制逻辑由logic.cpp中的AutoLogic类处理
  // 这里只需要处理火灾报警（因为火灾是紧急情况，需要立即响应）
  
  // 检查是否需要火灾报警（最高优先级）
  if (sensorsRef && sensorsRef->isDataValid()) {
    // 检查火灾报警 - 立即响应
    if (sensorsRef->getTemperature() > TEMP_FIRE_ALARM) {
      triggerAlarm(ALARM_FIRE);
    }
    
    // 注意：湿度报警现在由自动控制模块管理，因为它需要10分钟计时
    // 这里不再检查湿度报警
  }
}

void ModeManager::processSecurityMode() {
  // 布防模式处理
  if (sensorsRef && sensorsRef->isDataValid()) {
    // 检查入侵报警
    if (sensorsRef->isPersonDetected()) {
      triggerAlarm(ALARM_INTRUSION);
    }
    
    // 检查火灾报警
    if (sensorsRef->getTemperature() > TEMP_FIRE_ALARM) {
      triggerAlarm(ALARM_FIRE);
    }
  }
}

void ModeManager::processManualMode() {
  // 手动模式处理
  // 如果正在调整，更新调整
  if (manualAdjustState.isAdjusting) {
    updateManualAdjustment();
  }
}

void ModeManager::processCloudMode() {
  // 云端模式处理
  // 这里暂时留空，将在cloud.cpp中实现
}

void ModeManager::processAlarm() {
  if (!alarmActive || !actuatorsRef) return;
  
  unsigned long currentTime = millis();
  
  // 每次处理报警时都尝试自动清除
  autoClearAlarm();
  
  // 如果报警已经被清除了，就返回
  if (!alarmActive) return;
  
  // 报警声光提示 - 使用非阻塞方式
  
  // 蓝色LED闪烁（200ms周期）
  static unsigned long lastBlinkTime = 0;
  if (currentTime - lastBlinkTime >= 200) {
    static bool blinkState = false;
    blinkState = !blinkState;
    actuatorsRef->setBlueLED(blinkState);
    lastBlinkTime = currentTime;
  }
  
  // 根据报警类型发出不同的蜂鸣声（非阻塞方式）
  static unsigned long lastBeepTime = 0;
  static int beepPatternIndex = 0;
  static bool isBeeping = false;
  
  // 不同报警类型的蜂鸣模式
  int beepIntervals[3] = {1000, 200, 500}; // 间隔时间
  int beepDuration = 200; // 蜂鸣持续时间
  
  if (currentTime - lastBeepTime >= beepIntervals[beepPatternIndex]) {
    if (!isBeeping) {
      // 开始蜂鸣
      actuatorsRef->setBuzzer(true);
      isBeeping = true;
      lastBeepTime = currentTime;
    } else if (currentTime - lastBeepTime >= beepDuration) {
      // 停止蜂鸣
      actuatorsRef->setBuzzer(false);
      isBeeping = false;
      lastBeepTime = currentTime;
      
      // 移动到下一个模式
      beepPatternIndex = (beepPatternIndex + 1) % 3;
    }
  }
}

void ModeManager::autoClearAlarm() {
  if (!alarmActive || !sensorsRef || !sensorsRef->isDataValid()) return;
  
  bool shouldClear = false;
  
  switch (activeAlarm) {
    case ALARM_INTRUSION:
      // 入侵报警：人员离开后清除
      if (!sensorsRef->isPersonDetected()) {
        shouldClear = true;
        Serial.println("入侵报警条件消失，自动清除");
      }
      break;
      
    case ALARM_FIRE:
      // 火灾报警：温度下降后清除
      if (sensorsRef->getTemperature() < TEMP_FIRE_ALARM - 10) {
        shouldClear = true;
        Serial.println("火灾报警条件消失，自动清除");
      }
      break;
      
    case ALARM_HUMIDITY:
      // 湿度报警：湿度下降到安全范围后清除
      // 注意：这里使用 HUMI_WINDOW_OFF（65%）而不是 HUMI_WINDOW_ON（70%）
      // 以避免在阈值附近频繁切换
      if (sensorsRef->getHumidity() < HUMI_WINDOW_OFF) {
        shouldClear = true;
        Serial.println("湿度报警条件消失，自动清除");
      }
      break;
      
    default:
      break;
  }
  
  if (shouldClear) {
    clearAlarm();
  }
}

void ModeManager::turnOffAllDevices() {
  if (!actuatorsRef) return;
  
  Serial.println("关闭所有设备");
  
  actuatorsRef->setFan(false);
  actuatorsRef->setHumidifier(false);
  actuatorsRef->setCurtainPercent(0);
  actuatorsRef->setWindowPercent(0);
  actuatorsRef->setWarmLightPercent(0);
  actuatorsRef->setMainLightPercent(0);
  actuatorsRef->setBuzzer(false);
  actuatorsRef->setBlueLED(false);
  actuatorsRef->setGreenLED(false); // 确保绿灯关闭
}

void ModeManager::applySecurityModeSettings() {
  if (!actuatorsRef) return;
  
  Serial.println("应用布防模式设置");
  
  // 布防模式下关闭所有设备
  turnOffAllDevices();
  
  // 布防模式下绿色LED常亮
  actuatorsRef->setGreenLED(true);
}

void ModeManager::exitSecurityModeSettings() {
  if (!actuatorsRef) return;
  
  Serial.println("退出布防模式设置，关闭绿色LED");
  
  // 关闭绿色LED
  actuatorsRef->setGreenLED(false);
}

bool ModeManager::checkTimeInterval(unsigned long lastTime, unsigned long interval) {
  return (millis() - lastTime >= interval);
}
