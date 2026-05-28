/**
 * 云端控制模块实现
 */

#include "cloud.h"
#include "actuators.h"
#include "sensors.h"
#include "modes.h"
#include "logic.h"

#include <Blinker.h>

// 静态实例指针初始化
Cloud* Cloud::instance = nullptr;

// 组件指针初始化
BlinkerSwitch* Cloud::builtinPowerSwitch = nullptr;
BlinkerButton* Cloud::cloudModeSwitch = nullptr;
BlinkerButton* Cloud::securityModeSwitch = nullptr;
BlinkerButton* Cloud::fanSwitch = nullptr;
BlinkerButton* Cloud::humidifierSwitch = nullptr;
BlinkerSlider* Cloud::curtainSlider = nullptr;
BlinkerSlider* Cloud::windowSlider = nullptr;
BlinkerSlider* Cloud::warmLightSlider = nullptr;
BlinkerSlider* Cloud::mainLightSlider = nullptr;
BlinkerNumber* Cloud::tempNumber = nullptr;
BlinkerNumber* Cloud::humiNumber = nullptr;
BlinkerNumber* Cloud::lightNumber = nullptr;
BlinkerText* Cloud::personText = nullptr;
BlinkerText* Cloud::modeText = nullptr;
BlinkerText* Cloud::alarmText = nullptr;
BlinkerText* Cloud::systemText = nullptr;

// ==================== 静态回调函数 ====================

void Cloud::staticHandleBuiltinPowerSwitch(const String& state) {
    if (Cloud::instance) {
        Cloud::instance->handleBuiltinPowerSwitch(state);
    }
}

void Cloud::staticHandleCloudModeSwitch(const String& state) {
    if (Cloud::instance) {
        Cloud::instance->handleCloudModeSwitch(state);
    }
}

void Cloud::staticHandleSecurityModeSwitch(const String& state) {
    if (Cloud::instance) {
        Cloud::instance->handleSecurityModeSwitch(state);
    }
}

void Cloud::staticHandleFanSwitch(const String& state) {
    if (Cloud::instance) {
        Cloud::instance->handleFanSwitch(state);
    }
}

void Cloud::staticHandleHumidifierSwitch(const String& state) {
    if (Cloud::instance) {
        Cloud::instance->handleHumidifierSwitch(state);
    }
}

void Cloud::staticHandleCurtainSlider(int32_t value) {
    if (Cloud::instance) {
        Cloud::instance->handleCurtainSlider(value);
    }
}

void Cloud::staticHandleWindowSlider(int32_t value) {
    if (Cloud::instance) {
        Cloud::instance->handleWindowSlider(value);
    }
}

void Cloud::staticHandleWarmLightSlider(int32_t value) {
    if (Cloud::instance) {
        Cloud::instance->handleWarmLightSlider(value);
    }
}

void Cloud::staticHandleMainLightSlider(int32_t value) {
    if (Cloud::instance) {
        Cloud::instance->handleMainLightSlider(value);
    }
}

void Cloud::staticDataRead(const String& data) {
    Serial.print("[云端] 收到数据: ");
    Serial.println(data);
}

void Cloud::staticHeartbeat() {
    if (Cloud::instance) {
        Cloud::instance->uploadAllData();
    }
}

// ==================== 构造函数和初始化 ====================

Cloud::Cloud() {
    actuatorsRef = nullptr;
    sensorsRef = nullptr;
    modeManagerRef = nullptr;
    autoLogicRef = nullptr;
    
    cloudModeActive = false;
    cloudControlEnabled = false;
    blinkerConnected = false;
    blinkerInitialized = false;
    
    lastUpdateTime = 0;
    lastConnectAttempt = 0;
    
    // 状态缓存
    lastTemperature = 0.0;
    lastHumidity = 0.0;
    lastLightLevel = 0;
    lastPersonDetected = false;
    lastMode = MODE_OFF;
    
    instance = this;
    
    Serial.println("[云端] 模块初始化");
}

void Cloud::init(Actuators* actuators, Sensors* sensors, 
                ModeManager* modeManager, AutoLogic* autoLogic) {
    actuatorsRef = actuators;
    sensorsRef = sensors;
    modeManagerRef = modeManager;
    autoLogicRef = autoLogic;
    
    Serial.println("[云端] 关联模块已设置");
}

// ==================== 主更新函数 ====================

void Cloud::update() {
    unsigned long currentTime = millis();
    
    // 如果Blinker未连接，尝试连接
    if (!blinkerConnected) {
        if (currentTime - lastConnectAttempt >= 10000) {
            lastConnectAttempt = currentTime;
            
            // 初始化组件
            if (!blinkerInitialized) {
                initBlinkerComponents();
                blinkerInitialized = true;
            }
            
            // 运行一次Blinker以尝试连接
            Blinker.run();
            
            // 检查连接状态
            if (Blinker.connected()) {
                blinkerConnected = true;
                Serial.println("[云端] Blinker连接成功");
                syncAllStates();
            }
        }
        return;
    }
    
    // 运行Blinker主循环
    Blinker.run();
    
    // 定期上传数据（每5秒）
    if (currentTime - lastUpdateTime >= 5000) {
        uploadAllData();
        lastUpdateTime = currentTime;
    }
    
    // 定期同步状态（每2秒）
    static unsigned long lastSyncTime = 0;
    if (currentTime - lastSyncTime >= 2000) {
        syncAllStates();
        lastSyncTime = currentTime;
    }
}

// ==================== 数据上传 ====================

void Cloud::uploadAllData() {
    uploadSensorData();
    uploadSystemStatus();
}

void Cloud::uploadSensorData() {
    if (!blinkerConnected || !sensorsRef || !sensorsRef->isDataValid()) {
        return;
    }
    
    float temperature = sensorsRef->getTemperature();
    float humidity = sensorsRef->getHumidity();
    uint16_t lightLevel = sensorsRef->getLightLevel();
    bool personDetected = sensorsRef->isPersonDetected();
    
    // 检查变化
    bool hasChange = false;
    
    if (abs(temperature - lastTemperature) >= 0.1) {
        lastTemperature = temperature;
        hasChange = true;
        if (tempNumber) {
            tempNumber->print(temperature);
        }
    }
    
    if (abs(humidity - lastHumidity) >= 0.5) {
        lastHumidity = humidity;
        hasChange = true;
        if (humiNumber) {
            humiNumber->print((int)humidity);
        }
    }
    
    if (abs((int)lightLevel - (int)lastLightLevel) >= 10) {
        lastLightLevel = lightLevel;
        hasChange = true;
        if (lightNumber) {
            lightNumber->print(lightLevel);
        }
    }
    
    if (personDetected != lastPersonDetected) {
        lastPersonDetected = personDetected;
        hasChange = true;
        if (personText) {
            personText->print(getPersonString(personDetected));
        }
    }
}

void Cloud::uploadSystemStatus() {
    if (!blinkerConnected || !modeManagerRef) {
        return;
    }
    
    SystemMode currentMode = modeManagerRef->getCurrentMode();
    bool systemOn = modeManagerRef->isSystemOn();
    bool alarmActive = modeManagerRef->isAlarmActive();
    
    // 模式变化
    if (currentMode != lastMode) {
        lastMode = currentMode;
        
        if (modeText) {
            modeText->print("模式: " + getModeString(currentMode));
        }
        
        if (systemText) {
            String status = "电源:" + String(systemOn ? "开" : "关");
            status += " 模式:" + getModeString(currentMode);
            systemText->print(status);
        }
    }
    
    // 报警状态
    if (alarmText) {
        if (alarmActive) {
            alarmText->print("报警: 有");
        } else {
            alarmText->print("报警: 无");
        }
    }
}

// ==================== 状态同步 ====================

void Cloud::syncAllStates() {
    if (!blinkerConnected) return;
    
    syncPowerSwitchState();
    syncCloudModeSwitchState();
    syncSecurityModeSwitchState();
    syncFanSwitchState();
    syncHumidifierSwitchState();
    syncCurtainSliderState();
    syncWindowSliderState();
    syncWarmLightSliderState();
    syncMainLightSliderState();
}

void Cloud::syncPowerSwitchState() {
    if (!modeManagerRef || !builtinPowerSwitch) return;
    
    bool isPowered = modeManagerRef->isSystemOn();
    builtinPowerSwitch->print(isPowered ? "on" : "off");
}

void Cloud::syncCloudModeSwitchState() {
    if (!modeManagerRef || !cloudModeSwitch) return;
    
    SystemMode currentMode = modeManagerRef->getCurrentMode();
    bool isCloudMode = (currentMode == MODE_CLOUD);
    
    cloudModeActive = isCloudMode;
    cloudControlEnabled = cloudModeActive;
    
    cloudModeSwitch->print(isCloudMode ? "on" : "off");
}

void Cloud::syncSecurityModeSwitchState() {
    if (!modeManagerRef || !blinkerConnected || !securityModeSwitch) {
        return;
    }
    
    SystemMode currentMode = modeManagerRef->getCurrentMode();
    bool isSecurityMode = (currentMode == MODE_SECURITY);
    bool systemOn = modeManagerRef->isSystemOn();
    
    // 同步布防模式开关状态
    // 只有当系统开启时才显示实际状态
    if (systemOn) {
        securityModeSwitch->print(isSecurityMode ? "on" : "off");
    } else {
        // 系统关闭时显示关闭状态
        securityModeSwitch->print("off");
    }
}

void Cloud::syncFanSwitchState() {
    if (!actuatorsRef || !fanSwitch) return;
    
    bool fanOn = actuatorsRef->getFanState();
    bool systemOn = modeManagerRef ? modeManagerRef->isSystemOn() : false;
    
    // 始终同步实际状态，无论云端控制是否启用
    if (systemOn) {
        fanSwitch->print(fanOn ? "on" : "off");
    } else {
        // 系统关闭时显示关闭状态
        fanSwitch->print("off");
    }
}

void Cloud::syncHumidifierSwitchState() {
    if (!actuatorsRef || !humidifierSwitch) return;
    
    bool humidifierOn = actuatorsRef->getHumidifierState();
    bool systemOn = modeManagerRef ? modeManagerRef->isSystemOn() : false;
    
    // 始终同步实际状态，无论云端控制是否启用
    if (systemOn) {
        humidifierSwitch->print(humidifierOn ? "on" : "off");
    } else {
        // 系统关闭时显示关闭状态
        humidifierSwitch->print("off");
    }
}

void Cloud::syncCurtainSliderState() {
    if (!actuatorsRef || !curtainSlider) return;
    
    int curtainPercent = actuatorsRef->getCurtainPercent();
    bool systemOn = modeManagerRef ? modeManagerRef->isSystemOn() : false;
    
    // 始终同步实际状态，无论云端控制是否启用
    if (systemOn) {
        curtainSlider->print(curtainPercent);
    } else {
        // 系统关闭时显示0
        curtainSlider->print(0);
    }
}

void Cloud::syncWindowSliderState() {
    if (!actuatorsRef || !windowSlider) return;
    
    int windowPercent = actuatorsRef->getWindowPercent();
    bool systemOn = modeManagerRef ? modeManagerRef->isSystemOn() : false;
    
    // 始终同步实际状态，无论云端控制是否启用
    if (systemOn) {
        windowSlider->print(windowPercent);
    } else {
        // 系统关闭时显示0
        windowSlider->print(0);
    }
}

void Cloud::syncWarmLightSliderState() {
    if (!actuatorsRef || !warmLightSlider) return;
    
    int warmLightPercent = actuatorsRef->getWarmLightPercent();
    bool systemOn = modeManagerRef ? modeManagerRef->isSystemOn() : false;
    
    // 始终同步实际状态，无论云端控制是否启用
    if (systemOn) {
        warmLightSlider->print(warmLightPercent);
    } else {
        // 系统关闭时显示0
        warmLightSlider->print(0);
    }
}

void Cloud::syncMainLightSliderState() {
    if (!actuatorsRef || !mainLightSlider) return;
    
    int mainLightPercent = actuatorsRef->getMainLightPercent();
    bool systemOn = modeManagerRef ? modeManagerRef->isSystemOn() : false;
    
    // 始终同步实际状态，无论云端控制是否启用
    if (systemOn) {
        mainLightSlider->print(mainLightPercent);
    } else {
        // 系统关闭时显示0
        mainLightSlider->print(0);
    }
}

// ==================== 回调处理 ====================

void Cloud::handleBuiltinPowerSwitch(const String& state) {
    Serial.println("[云端] 收到内置电源开关指令: " + state);
    
    if (!modeManagerRef) return;
    
    modeManagerRef->toggleSystemPower();
}

void Cloud::handleCloudModeSwitch(const String& state) {
    Serial.println("[云端] 收到云端模式开关指令: " + state);
    
    if (!modeManagerRef) return;
    
    if (!modeManagerRef->isSystemOn()) {
        Serial.println("[云端] 系统未开启，无法切换云端模式");
        return;
    }
    
    bool newState = (state == "on" || state == "true" || state == "1");
    
    if (newState) {
        modeManagerRef->enterCloudMode();
        cloudModeActive = true;
        cloudControlEnabled = true;
        Serial.println("[云端] 已切换到云端模式");
    } else {
        modeManagerRef->exitCloudMode();
        cloudModeActive = false;
        cloudControlEnabled = false;
        Serial.println("[云端] 已退出云端模式");
    }
}

void Cloud::handleSecurityModeSwitch(const String& state) {
    Serial.println("[云端] 收到布防模式开关指令: " + state);
    
    if (!modeManagerRef) {
        return;
    }
    
    bool newState = (state == "on" || state == "true" || state == "1");
    
    // 检查系统是否开启
    if (!modeManagerRef->isSystemOn()) {
        Serial.println("[云端] 系统未开启，无法切换布防模式");
        return;
    }
    
    if (newState) {
        // 切换到布防模式
        modeManagerRef->setMode(MODE_SECURITY);
        // 注意：布防模式下自动禁用云端控制
        cloudControlEnabled = false;
        
        Serial.println("[云端] 已切换到布防模式");
    } else {
        // 关闭布防模式，返回之前模式
        // 默认返回到常态模式，除非当前已经是其他模式
        modeManagerRef->setMode(MODE_NORMAL);
        // 云端控制状态取决于是否在云端模式
        SystemMode currentMode = modeManagerRef->getCurrentMode();
        cloudControlEnabled = (currentMode == MODE_CLOUD);
        
        Serial.println("[云端] 已关闭布防模式");
    }
    
    // 同步所有状态
    syncAllStates();
}

void Cloud::handleFanSwitch(const String& state) {
    Serial.println("[云端] 收到风扇开关指令: " + state);
    
    if (!cloudControlEnabled) {
        Serial.println("[云端] 云端控制未启用，忽略设备指令");
        return;
    }
    
    if (!modeManagerRef || !modeManagerRef->isSystemOn()) {
        Serial.println("[云端] 系统未开启，无法控制设备");
        return;
    }
    
    if (!actuatorsRef) return;
    
    bool newState = (state == "on" || state == "true" || state == "1");
    actuatorsRef->setFan(newState);
    
    Serial.print("[云端] 风扇状态切换为: ");
    Serial.println(newState ? "开" : "关");
}

void Cloud::handleHumidifierSwitch(const String& state) {
    Serial.println("[云端] 收到加湿器开关指令: " + state);
    
    if (!cloudControlEnabled) {
        Serial.println("[云端] 云端控制未启用，忽略设备指令");
        return;
    }
    
    if (!modeManagerRef || !modeManagerRef->isSystemOn()) {
        Serial.println("[云端] 系统未开启，无法控制设备");
        return;
    }
    
    if (!actuatorsRef) return;
    
    bool newState = (state == "on" || state == "true" || state == "1");
    actuatorsRef->setHumidifier(newState);
    
    Serial.print("[云端] 加湿器状态切换为: ");
    Serial.println(newState ? "开" : "关");
}

void Cloud::handleCurtainSlider(int32_t value) {
    Serial.print("[云端] 收到窗帘滑块指令: ");
    Serial.println(value);
    
    if (!cloudControlEnabled) {
        Serial.println("[云端] 云端控制未启用，忽略滑块指令");
        return;
    }
    
    if (!modeManagerRef || !modeManagerRef->isSystemOn()) {
        Serial.println("[云端] 系统未开启，无法控制设备");
        return;
    }
    
    if (!actuatorsRef) return;
    
    value = constrain(value, 0, 100);
    actuatorsRef->setCurtainPercent(value);
    
    Serial.print("[云端] 窗帘设置为: ");
    Serial.print(value);
    Serial.println("%");
}

void Cloud::handleWindowSlider(int32_t value) {
    Serial.print("[云端] 收到窗户滑块指令: ");
    Serial.println(value);
    
    if (!cloudControlEnabled) {
        Serial.println("[云端] 云端控制未启用，忽略滑块指令");
        return;
    }
    
    if (!modeManagerRef || !modeManagerRef->isSystemOn()) {
        Serial.println("[云端] 系统未开启，无法控制设备");
        return;
    }
    
    if (!actuatorsRef) return;
    
    value = constrain(value, 0, 100);
    actuatorsRef->setWindowPercent(value);
    
    Serial.print("[云端] 窗户设置为: ");
    Serial.print(value);
    Serial.println("%");
}

void Cloud::handleWarmLightSlider(int32_t value) {
    Serial.print("[云端] 收到暖灯滑块指令: ");
    Serial.println(value);
    
    if (!cloudControlEnabled) {
        Serial.println("[云端] 云端控制未启用，忽略滑块指令");
        return;
    }
    
    if (!modeManagerRef || !modeManagerRef->isSystemOn()) {
        Serial.println("[云端] 系统未开启，无法控制设备");
        return;
    }
    
    if (!actuatorsRef) return;
    
    value = constrain(value, 0, 100);
    actuatorsRef->setWarmLightPercent(value);
    
    Serial.print("[云端] 暖灯设置为: ");
    Serial.print(value);
    Serial.println("%");
}

void Cloud::handleMainLightSlider(int32_t value) {
    Serial.print("[云端] 收到主灯滑块指令: ");
    Serial.println(value);
    
    if (!cloudControlEnabled) {
        Serial.println("[云端] 云端控制未启用，忽略滑块指令");
        return;
    }
    
    if (!modeManagerRef || !modeManagerRef->isSystemOn()) {
        Serial.println("[云端] 系统未开启，无法控制设备");
        return;
    }
    
    if (!actuatorsRef) return;
    
    value = constrain(value, 0, 100);
    actuatorsRef->setMainLightPercent(value);
    
    Serial.print("[云端] 主灯设置为: ");
    Serial.print(value);
    Serial.println("%");
}

// ==================== 辅助函数 ====================

String Cloud::getModeString(SystemMode mode) const {
    switch (mode) {
        case MODE_OFF: return "关机";
        case MODE_NORMAL: return "常态";
        case MODE_SECURITY: return "布防";
        case MODE_MANUAL: return "手动";
        case MODE_CLOUD: return "云端";
        default: return "未知";
    }
}

String Cloud::getPersonString(bool detected) const {
    return detected ? "有人" : "无人";
}

void Cloud::reset() {
    blinkerConnected = false;
    blinkerInitialized = false;
    cloudControlEnabled = false;
    cloudModeActive = false;
    lastUpdateTime = 0;
    lastConnectAttempt = 0;
    
    Serial.println("[云端] 状态已重置");
}

// ==================== Blinker组件初始化 ====================

void Cloud::initBlinkerComponents() {
    Serial.println("[云端] 初始化Blinker组件...");
    
    // 初始化Blinker
    Blinker.begin(BLINKER_AUTH, WIFI_SSID, WIFI_PASSWORD);
    
    // 创建内置电源开关
    builtinPowerSwitch = new BlinkerSwitch();
    builtinPowerSwitch->attach(staticHandleBuiltinPowerSwitch);
    
    // 创建控制组件
    cloudModeSwitch = new BlinkerButton("sw-cloud", staticHandleCloudModeSwitch);
    securityModeSwitch = new BlinkerButton("sw-security", staticHandleSecurityModeSwitch);
    fanSwitch = new BlinkerButton("sw-fan", staticHandleFanSwitch);
    humidifierSwitch = new BlinkerButton("sw-humidifier", staticHandleHumidifierSwitch);
    
    // 创建滑块组件
    curtainSlider = new BlinkerSlider("sli-curtain", staticHandleCurtainSlider);
    windowSlider = new BlinkerSlider("sli-window", staticHandleWindowSlider);
    warmLightSlider = new BlinkerSlider("sli-warm", staticHandleWarmLightSlider);
    mainLightSlider = new BlinkerSlider("sli-main", staticHandleMainLightSlider);
    
    // 创建数据显示组件
    tempNumber = new BlinkerNumber("num-temp");
    humiNumber = new BlinkerNumber("num-humi");
    lightNumber = new BlinkerNumber("num-light");
    personText = new BlinkerText("text-person");
    modeText = new BlinkerText("text-mode");
    alarmText = new BlinkerText("text-alarm");
    systemText = new BlinkerText("text-system");
    
    // 设置单位
    tempNumber->unit("°C");
    humiNumber->unit("%");
    lightNumber->unit("Lux");
    
    // 注册数据回调
    Blinker.attachData(staticDataRead);
    
    // 注册心跳回调
    Blinker.attachHeartbeat(staticHeartbeat);
    
    blinkerInitialized = true;
    Serial.println("[云端] Blinker组件初始化完成");
    Serial.println("[云端] 需要在APP中配置以下组件键名：");
    Serial.println("  开关：sw-cloud, sw-security, sw-fan, sw-humidifier");
    Serial.println("  滑块：sli-curtain, sli-window, sli-warm, sli-main");
    Serial.println("  数据：num-temp, num-humi, num-light");
    Serial.println("  文本：text-person, text-mode, text-alarm, text-system");
}
