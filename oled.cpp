// oled.cpp
#include "oled.h"
#include "sensors.h"
#include "actuators.h"

OLED::OLED() : display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1) {
  sensorsRef = nullptr;
  actuatorsRef = nullptr;
  currentMode = MODE_NORMAL;
  manualSelectedIndex = 0;
  alarmActive = false;
  lastUpdateTime = 0;
}

bool OLED::init() {
  Serial.println("正在初始化OLED显示模块...");
  
  // 初始化SSD1306
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
    Serial.println("错误：OLED初始化失败，请检查接线！");
    return false;
  }
  
  // 清除显示缓冲区
  display.clearDisplay();
  
  // 设置默认显示参数
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  
  // 显示初始化成功信息
  display.display();
  
  Serial.println("OLED显示模块初始化成功！");
  return true;
}

void OLED::setSensorsReference(Sensors* sensors) {
  sensorsRef = sensors;
}

void OLED::setActuatorsReference(Actuators* actuators) {
  actuatorsRef = actuators;
}

void OLED::setCurrentMode(SystemMode mode) {
  currentMode = mode;
}

void OLED::setManualSelectedActuator(int selectedIndex) {
  manualSelectedIndex = selectedIndex;
  // 限制索引在有效范围内
  if (manualSelectedIndex < 0) manualSelectedIndex = ACTUATOR_COUNT - 1;
  if (manualSelectedIndex >= ACTUATOR_COUNT) manualSelectedIndex = 0;
}

void OLED::showAlarm(bool show) {
  alarmActive = show;
}

void OLED::showWelcomeScreen() {
  display.clearDisplay();
  
  // 显示标题
  display.setTextSize(2);
  display.setCursor(10, 10);
  display.print("Smart");
  display.setCursor(10, 30);
  display.print("Home");
  
  // 显示版本
  display.setTextSize(1);
  display.setCursor(30, 50);
  display.print("Ver ");
  display.print(SYSTEM_VERSION + 18); // 跳过"智能家居系统 "前缀
  
  display.display();
  delay(2000);
  
  // 显示初始化信息
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 10);
  display.print("Initializing...");
  display.setCursor(0, 25);
  display.print("Please wait");
  
  for (int i = 0; i < 3; i++) {
    display.print(".");
    display.display();
    delay(500);
  }
  
  display.display();
  delay(1000);
}

void OLED::updateDisplay() {
  unsigned long currentTime = millis();
  
  // 检查是否需要更新
  if (currentTime - lastUpdateTime < updateInterval) {
    return;
  }
  
  lastUpdateTime = currentTime;
  
  // 根据当前模式显示不同界面
  switch (currentMode) {
    case MODE_OFF:
      // 关机模式显示简单信息
      display.clearDisplay();
      display.setTextSize(1);
      display.setCursor(20, 25);
      display.print("System OFF");
      display.display();
      break;
      
    case MODE_NORMAL:
      showNormalMode();
      break;
      
    case MODE_SECURITY:
      showSecurityMode();
      break;
      
    case MODE_MANUAL:
      showManualMode();
      break;
      
    case MODE_CLOUD:
      showCloudMode();
      break;
      
    default:
      // 未知模式，显示错误
      display.clearDisplay();
      display.setTextSize(1);
      display.setCursor(10, 25);
      display.print("Unknown Mode");
      display.display();
      break;
  }
}

void OLED::showNormalMode() {
  drawCommonScreen("Normal");
}

void OLED::showSecurityMode() {
  drawCommonScreen("Security");
}

void OLED::showCloudMode() {
  drawCommonScreen("Cloud");
}

void OLED::drawCommonScreen(const String& modeName) {
  display.clearDisplay();
  
  // 绘制标题
  display.setTextSize(1);
  display.setCursor(0, LINE1);
  display.print("Mode: ");
  display.print(modeName);
  
  // 绘制传感器数据
  if (sensorsRef != nullptr && sensorsRef->isDataValid()) {
    // 温度
    display.setCursor(0, LINE2);
    display.print("Temp: ");
    display.print(sensorsRef->getTemperature(), 1);
    display.print("C");
    
    // 湿度
    display.setCursor(0, LINE3);
    display.print("Humi: ");
    display.print((int)sensorsRef->getHumidity());
    display.print("%");
    
    // 光照
    display.setCursor(0, LINE4);
    display.print("Light: ");
    display.print(sensorsRef->getLightLevel());
    display.print(" Lux");
  } else {
    // 传感器数据无效
    display.setCursor(0, LINE2);
    display.print("Sensor Error");
  }
  
  // 绘制设备状态
  if (actuatorsRef != nullptr) {
    // 第一行设备状态
    display.setCursor(0, LINE5);
    display.print("C:");
    display.print(getDeviceStatusAbbr(ACTUATOR_CURTAIN));
    display.print(" W:");
    display.print(getDeviceStatusAbbr(ACTUATOR_WINDOW));
    display.print(" F:");
    display.print(getDeviceStatusAbbr(ACTUATOR_FAN));
    display.print(" H:");
    display.print(getDeviceStatusAbbr(ACTUATOR_HUMIDIFIER));
    
    // 第二行设备状态（暖灯和主灯）
    display.setCursor(0, LINE6);
    display.print(" Y:");
    display.print(getDeviceStatusAbbr(ACTUATOR_WARM_LIGHT));
    display.print("  L:");
    display.print(getDeviceStatusAbbr(ACTUATOR_MAIN_LIGHT));
  }
  
  // 如果报警激活，显示报警指示
  if (alarmActive) {
    // 在屏幕右上角绘制报警指示
    display.fillRect(SCREEN_WIDTH - 10, 0, 10, 10, SSD1306_WHITE);
    display.setTextColor(SSD1306_BLACK);
    display.setTextSize(1);
    display.setCursor(SCREEN_WIDTH - 8, 2);
    display.print("!");
    display.setTextColor(SSD1306_WHITE);
  }
  
  display.display();
}

void OLED::showManualMode() {
  drawManualScreen();
}

void OLED::drawManualScreen() {
  display.clearDisplay();
  
  // 绘制标题
  display.setTextSize(1);
  display.setCursor(0, LINE1);
  display.print("Mode: Manual");
  
  if (actuatorsRef == nullptr) {
    display.setCursor(0, LINE3);
    display.print("No actuator ref");
    display.display();
    return;
  }
  
  // 执行器名称数组
  const char* actuatorNames[ACTUATOR_COUNT] = {
    "Curtain", "Window", "Fan", "Humidifier", "WarmLight", "MainLight"
  };
  
  // 光标固定在第二行（LINE2）
  int cursorLine = LINE2;
  
  // 计算起始索引，使得选中项在光标行
  int startIndex = manualSelectedIndex;
  
  // 显示4个执行器（因为屏幕高度有限）
  int maxVisible = 4;
  
  for (int i = 0; i < maxVisible; i++) {
    // 计算实际索引（循环）
    int actualIndex = (startIndex + i) % ACTUATOR_COUNT;
    int lineY = LINE2 + i * 10;
    
    // 在光标行绘制箭头
    if (i == 0) {
      display.setCursor(0, lineY);
      display.print(">>");
    } else {
      display.setCursor(0, lineY);
      display.print("  ");
    }
    
    // 显示执行器名称
    display.print(actuatorNames[actualIndex]);
    
    // 显示状态
    display.setCursor(70, lineY);
    display.print("[");
    
    // 根据执行器类型显示不同格式的状态
    switch (actualIndex) {
      case 0: // 窗帘
        display.print(actuatorsRef->getCurtainPercent());
        display.print("%]");
        break;
      case 1: // 窗户
        display.print(actuatorsRef->getWindowPercent());
        display.print("%]");
        break;
      case 2: // 风扇
        display.print(actuatorsRef->getFanState() ? "ON" : "OFF");
        display.print("]");
        break;
      case 3: // 加湿器
        display.print(actuatorsRef->getHumidifierState() ? "ON" : "OFF");
        display.print("]");
        break;
      case 4: // 暖灯
        display.print(actuatorsRef->getWarmLightPercent());
        display.print("%]");
        break;
      case 5: // 主灯
        display.print(actuatorsRef->getMainLightPercent());
        display.print("%]");
        break;
      default:
        display.print("?]");
        break;
    }
  }
  
  // 如果还有更多执行器，在底部显示提示
  if (ACTUATOR_COUNT > maxVisible) {
    display.setCursor(0, LINE6);
    display.print("...");
  }
  
  display.display();
}

String OLED::getDeviceStatusAbbr(ActuatorType type) {
  if (actuatorsRef == nullptr) {
    return "?";
  }
  
  switch (type) {
    case ACTUATOR_CURTAIN:
      return actuatorsRef->getCurtainPercent() > 0 ? "o" : "x";
      
    case ACTUATOR_WINDOW:
      return actuatorsRef->getWindowPercent() > 0 ? "o" : "x";
      
    case ACTUATOR_FAN:
      return actuatorsRef->getFanState() ? "o" : "x";
      
    case ACTUATOR_HUMIDIFIER:
      return actuatorsRef->getHumidifierState() ? "o" : "x";
      
    case ACTUATOR_WARM_LIGHT:
      return actuatorsRef->getWarmLightPercent() > 0 ? "o" : "x";
      
    case ACTUATOR_MAIN_LIGHT:
      return actuatorsRef->getMainLightPercent() > 0 ? "o" : "x";
      
    default:
      return "?";
  }
}

void OLED::showMessage(const String& message, int duration) {
  display.clearDisplay();
  display.setTextSize(1);
  
  // 计算文本位置使其居中
  int textWidth = message.length() * CHAR_WIDTH;
  int x = (SCREEN_WIDTH - textWidth) / 2;
  int y = (SCREEN_HEIGHT - CHAR_HEIGHT) / 2;
  
  display.setCursor(x, y);
  display.print(message);
  display.display();
  
  if (duration > 0) {
    delay(duration);
  }
}

void OLED::clear() {
  display.clearDisplay();
  display.display();
}

void OLED::showTestPattern() {
  Serial.println("显示OLED测试图案...");
  
  // 清屏
  display.clearDisplay();
  
  // 绘制边框
  display.drawRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, SSD1306_WHITE);
  
  // 绘制网格
  for (int i = 0; i < SCREEN_WIDTH; i += 8) {
    display.drawLine(i, 0, i, SCREEN_HEIGHT, SSD1306_WHITE);
  }
  for (int i = 0; i < SCREEN_HEIGHT; i += 8) {
    display.drawLine(0, i, SCREEN_WIDTH, i, SSD1306_WHITE);
  }
  
  // 显示文本
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  
  display.setCursor(10, 10);
  display.print("OLED Test");
  
  display.setCursor(10, 25);
  display.print("Screen: 128x64");
  
  display.setCursor(10, 40);
  display.print("Status: OK");
  
  // 绘制不同大小的圆形
  display.drawCircle(100, 20, 10, SSD1306_WHITE);
  display.fillCircle(100, 50, 5, SSD1306_WHITE);
  
  // 绘制三角形
  display.drawTriangle(110, 10, 120, 30, 100, 30, SSD1306_WHITE);
  
  display.display();
}
