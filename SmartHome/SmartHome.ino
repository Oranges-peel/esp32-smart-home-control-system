// SmartHome.ino - ESP32 Smart Home main program
#include <Arduino.h>
#include "config.h"
#include "actuators.h"
#include "sensors.h"
#include "oled.h"
#include "buttons.h"
#include "modes.h"
#include "logic.h"
#include "cloud.h"

// 全局对象声明
Actuators actuators;
Sensors sensors;
OLED oled;
Buttons buttons;
ModeManager modeManager;
AutoLogic autoLogic;
Cloud cloud;

// 系统状态变量
unsigned long lastHeartbeatTime = 0;
const unsigned long HEARTBEAT_INTERVAL = 5000; // 5秒心跳

// 初始化所有模块
void initAllModules() {
  Serial.println("\n==========================================");
  Serial.println("ESP32 Smart Home Control System");
  Serial.println("系统版本: " + String(SYSTEM_VERSION));
  Serial.println("==========================================\n");
  
  // 1. 初始化设备控制模块
  actuators.init();
  
  // 2. 初始化传感器模块
  sensors.setActuatorsReference(&actuators);
  sensors.init();
  
  // 3. 初始化OLED显示模块
  if (!oled.init()) {
    Serial.println("警告: OLED初始化失败，系统将继续运行");
  } else {
    oled.setSensorsReference(&sensors);
    oled.setActuatorsReference(&actuators);
  }
  
  // 4. 初始化按键模块
  buttons.init();
  
  // 5. 初始化模式管理模块
  modeManager.init(&actuators, &sensors, &oled, &buttons, &autoLogic);
  
  // 6. 初始化自动控制逻辑模块
  autoLogic.init(&actuators, &sensors, &modeManager);
  
  // 7. 初始化云端模块
  cloud.init(&actuators, &sensors, &modeManager, &autoLogic);
  
  // 8. 设置按键回调函数
  setupButtonCallbacks();
  
  Serial.println("\n所有模块初始化完成！");
  Serial.println("系统准备就绪\n");
}

// 设置按键回调函数
void setupButtonCallbacks() {
  // 电源按键回调
  buttons.setPowerCallback([]() {
    Serial.println("电源键按下");
    modeManager.toggleSystemPower();
  });
  
  // 模式按键回调
  buttons.setModeCallback([]() {
    Serial.println("模式键按下");
    
    // 检查系统是否开启
    if (!modeManager.isSystemOn()) {
      Serial.println("系统关闭，模式键无效");
      return;
    }
    
    // 云端模式下，模式键强制退出云端模式
    if (modeManager.isInCloudMode()) {
      modeManager.exitCloudMode();
      Serial.println("强制退出云端模式");
      return;
    }
    
    // 其他模式下正常切换
    modeManager.switchToNextMode();
  });
  
  // 选择按键回调
  buttons.setSelectCallback([]() {
    Serial.println("选择键按下");
    
    // 检查系统是否开启
    if (!modeManager.isSystemOn()) {
      Serial.println("系统关闭，选择键无效");
      return;
    }
    
    // 仅在手动模式下有效
    if (modeManager.getCurrentMode() == MODE_MANUAL) {
      modeManager.selectNextActuator();
      
      // 切换执行器时停止调整
      if (modeManager.isAdjusting()) {
        modeManager.stopManualAdjustment();
      }
    } else {
      Serial.println("选择键仅在手动模式下有效");
    }
  });
  
  // 动作按键回调
  buttons.setActionCallback([](ButtonEvent event) {
    if (!modeManager.isSystemOn()) {
      Serial.println("系统关闭，动作键无效");
      return;
    }
    
    switch (event) {
      case SHORT_PRESS:
        Serial.println("动作键短按");
        
        // 仅在手动模式下有效
        if (modeManager.getCurrentMode() == MODE_MANUAL) {
          modeManager.toggleSelectedActuator();
        } else {
          Serial.println("动作键仅在手动模式下有效");
        }
        break;
        
      case LONG_PRESS:
        Serial.println("动作键长按结束");
        // 停止调整
        if (modeManager.isAdjusting()) {
          modeManager.stopManualAdjustment();
        }
        break;
        
      case LONG_PRESS_HOLD:
        // 仅在手动模式下有效
        if (modeManager.getCurrentMode() == MODE_MANUAL) {
          // 只对支持百分比控制的执行器进行调整
          int selected = modeManager.getSelectedActuator();
          if (selected == 0 || selected == 1 || selected == 4 || selected == 5) {
            // 如果还没有开始调整，则开始调整
            if (!modeManager.isAdjusting()) {
              modeManager.startManualAdjustment();
            }
          } else {
            // 风扇和加湿器不支持百分比调整
            Serial.println("当前执行器不支持百分比调整");
          }
        }
        break;
        
      default:
        break;
    }
  });
}

// 系统设置函数
void setup() {
  // 初始化串口通信
  Serial.begin(115200);
  delay(1000); // 等待串口稳定
  
  // 初始化所有模块
  initAllModules();
  
  // 显示欢迎界面
  if (oled.init()) {
    oled.showWelcomeScreen();
  }
  
  // 初始状态：系统关闭
  actuators.setRedLED(false);
  actuators.setGreenLED(false);
  actuators.setBlueLED(false);
  
  Serial.println("\n系统初始化完成！");
  Serial.println("==========================================");
  Serial.println("使用说明:");
  Serial.println("1. 按电源键开启/关闭系统");
  Serial.println("2. 系统开启后，按模式键切换模式");
  Serial.println("3. 手动模式下，按选择键选择执行器");
  Serial.println("4. 手动模式下，短按动作键切换开关，长按调整百分比");
  Serial.println("5. 使用手机App进行远程控制");
  Serial.println("==========================================\n");
}

// 主循环函数
void loop() {
  unsigned long currentTime = millis();
  
  // 1. 更新按键状态（必须定期调用）
  buttons.update();
  
  // 2. 更新传感器数据
  sensors.updateAllSensors();
  
  // 3. 更新模式管理
  modeManager.update();
  
  // 4. 更新自动控制逻辑（仅在常态模式下有效）
  if (modeManager.isSystemOn() && modeManager.getCurrentMode() == MODE_NORMAL) {
    autoLogic.update();
  }
  
  // 5. 更新云端模块
  cloud.update();
  
  // 6. 检查动作键是否释放（额外的安全措施）
  static bool lastActionButtonState = false;
  bool currentActionButtonState = (digitalRead(PIN_ACTION_BTN) == LOW);
  
  // 如果按键释放且正在调整，则停止调整
  if (lastActionButtonState && !currentActionButtonState && modeManager.isAdjusting()) {
    Serial.println("检测到动作键释放，停止调整");
    modeManager.stopManualAdjustment();
  }
  
  lastActionButtonState = currentActionButtonState;
  
  // 7. 系统心跳指示
  if (currentTime - lastHeartbeatTime > HEARTBEAT_INTERVAL) {
    lastHeartbeatTime = currentTime;
    
    // 打印系统状态（可选）
    printSystemStatus();
  }
  
  // 短暂延迟，避免过于频繁的循环
  delay(10);
}

// 打印系统状态
void printSystemStatus() {
  Serial.println("\n=== 系统状态 ===");
  
  // 电源状态
  Serial.print("系统电源: ");
  Serial.println(modeManager.isSystemOn() ? "开启" : "关闭");
  
  // 模式状态
  Serial.print("当前模式: ");
  Serial.println(modeManager.getModeString());
  
  // 传感器状态
  if (sensors.isDataValid()) {
    Serial.print("温度: ");
    Serial.print(sensors.getTemperature());
    Serial.print("°C, 湿度: ");
    Serial.print(sensors.getHumidity());
    Serial.print("%, 光照: ");
    Serial.print(sensors.getLightLevel());
    Serial.print(" Lux, 人体: ");
    Serial.println(sensors.isPersonDetected() ? "是" : "否");
  } else {
    Serial.println("传感器数据无效");
  }
  
  // 报警状态
  if (modeManager.isAlarmActive()) {
    Serial.print("报警状态: ");
    Serial.println(modeManager.getAlarmString());
  }
  
  // 云端状态
  Serial.print("Blinker连接: ");
  Serial.println(cloud.isBlinkerConnected() ? "已连接" : "未连接");
  Serial.print("云端模式: ");
  Serial.println(cloud.isCloudModeActive() ? "激活" : "未激活");
  Serial.print("云端控制: ");
  Serial.println(cloud.isCloudControlEnabled() ? "启用" : "未启用");
  
  // 自动控制状态
  Serial.print("自动控制: ");
  Serial.println(autoLogic.isEnabled() ? "启用" : "禁用");
  Serial.print("离家模式: ");
  Serial.println(autoLogic.isAwayMode() ? "是" : "否");
  
  // 手动模式状态
  if (modeManager.getCurrentMode() == MODE_MANUAL) {
    Serial.print("手动模式选中执行器: ");
    int selected = modeManager.getSelectedActuator();
    switch (selected) {
      case 0: Serial.println("窗帘"); break;
      case 1: Serial.println("窗户"); break;
      case 2: Serial.println("风扇"); break;
      case 3: Serial.println("加湿器"); break;
      case 4: Serial.println("暖灯"); break;
      case 5: Serial.println("主灯"); break;
    }
    
    if (modeManager.isAdjusting()) {
      Serial.print("调整状态: 正在");
    }
  }
  
  // 设备状态
  Serial.println("设备状态:");
  Serial.print("  窗帘: ");
  Serial.print(actuators.getCurtainPercent());
  Serial.print("%, 窗户: ");
  Serial.print(actuators.getWindowPercent());
  Serial.print("%, 风扇: ");
  Serial.print(actuators.getFanState() ? "开" : "关");
  Serial.print(", 加湿器: ");
  Serial.print(actuators.getHumidifierState() ? "开" : "关");
  Serial.print(", 暖灯: ");
  Serial.print(actuators.getWarmLightPercent());
  Serial.print("%, 主灯: ");
  Serial.print(actuators.getMainLightPercent());
  Serial.println("%");
  
  Serial.println("================\n");
}
