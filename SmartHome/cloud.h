/**
 * 云端控制模块 - 按照例子代码风格
 */

#ifndef CLOUD_H
#define CLOUD_H

// Blinker工作模式定义
#define BLINKER_WIFI

#include <Arduino.h>
#include "config.h"

// 前向声明
class Actuators;
class Sensors;
class ModeManager;
class AutoLogic;

class Cloud {
private:
    // 关联模块指针
    Actuators* actuatorsRef;
    Sensors* sensorsRef;
    ModeManager* modeManagerRef;
    AutoLogic* autoLogicRef;
    
    // 云端控制状态
    bool cloudModeActive;
    bool cloudControlEnabled;
    bool blinkerConnected;
    bool blinkerInitialized;
    
    // 时间控制
    unsigned long lastUpdateTime;
    unsigned long lastConnectAttempt;
    
    // 状态缓存
    float lastTemperature;
    float lastHumidity;
    uint16_t lastLightLevel;
    bool lastPersonDetected;
    SystemMode lastMode;
    
public:
    // 构造函数
    Cloud();
    
    // 初始化函数
    void init(Actuators* actuators, Sensors* sensors, 
              ModeManager* modeManager, AutoLogic* autoLogic);
    
    // 状态检查
    bool isBlinkerConnected() { return blinkerConnected; }
    bool isCloudModeActive() { return cloudModeActive; }
    bool isCloudControlEnabled() { return cloudControlEnabled; }
    
    // 更新函数
    void update();
    
    // 数据上传
    void uploadAllData();
    
    // 同步状态
    void syncAllStates();
    
    // 重置
    void reset();
    
private:
    // 组件初始化
    void initBlinkerComponents();
    
    // 数据上传函数
    void uploadSensorData();
    void uploadSystemStatus();
    
    // 同步函数
    void syncPowerSwitchState();
    void syncCloudModeSwitchState();
    void syncSecurityModeSwitchState();
    void syncFanSwitchState();
    void syncHumidifierSwitchState();
    void syncCurtainSliderState();
    void syncWindowSliderState();
    void syncWarmLightSliderState();
    void syncMainLightSliderState();
    
    // 回调处理函数
    void handleBuiltinPowerSwitch(const String& state);
    void handleCloudModeSwitch(const String& state);
    void handleSecurityModeSwitch(const String& state);
    void handleFanSwitch(const String& state);
    void handleHumidifierSwitch(const String& state);
    void handleCurtainSlider(int32_t value);
    void handleWindowSlider(int32_t value);
    void handleWarmLightSlider(int32_t value);
    void handleMainLightSlider(int32_t value);
    
    // 辅助函数
    String getModeString(SystemMode mode) const;
    String getPersonString(bool detected) const;
    
    // 静态回调函数
    static void staticHandleBuiltinPowerSwitch(const String& state);
    static void staticHandleCloudModeSwitch(const String& state);
    static void staticHandleSecurityModeSwitch(const String& state);
    static void staticHandleFanSwitch(const String& state);
    static void staticHandleHumidifierSwitch(const String& state);
    static void staticHandleCurtainSlider(int32_t value);
    static void staticHandleWindowSlider(int32_t value);
    static void staticHandleWarmLightSlider(int32_t value);
    static void staticHandleMainLightSlider(int32_t value);
    static void staticDataRead(const String& data);
    static void staticHeartbeat();
    
    // 静态实例指针
    static Cloud* instance;
    
    // Blinker组件指针（按照你的例子代码风格）
    static class BlinkerSwitch* builtinPowerSwitch;
    static class BlinkerButton* cloudModeSwitch;
    static class BlinkerButton* securityModeSwitch;
    static class BlinkerButton* fanSwitch;
    static class BlinkerButton* humidifierSwitch;
    static class BlinkerSlider* curtainSlider;
    static class BlinkerSlider* windowSlider;
    static class BlinkerSlider* warmLightSlider;
    static class BlinkerSlider* mainLightSlider;
    static class BlinkerNumber* tempNumber;
    static class BlinkerNumber* humiNumber;
    static class BlinkerNumber* lightNumber;
    static class BlinkerText* personText;
    static class BlinkerText* modeText;
    static class BlinkerText* alarmText;
    static class BlinkerText* systemText;
};

#endif // CLOUD_H
