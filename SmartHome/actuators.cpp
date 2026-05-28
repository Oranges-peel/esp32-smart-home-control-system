// actuators.cpp
#include "actuators.h"

Actuators::Actuators() {
  // 初始化设备状态
  fanState = false;
  humidifierState = false;
  curtainPercent = 0;
  windowPercent = 0;
  redLEDState = false;
  greenLEDState = false;
  blueLEDState = false;
  warmLightPercent = 0;
  mainLightPercent = 0;
}

void Actuators::init() {
  Serial.println("正在初始化设备控制模块...");
  
  // 设置引脚模式
  pinMode(PIN_FAN_RELAY, OUTPUT);
  pinMode(PIN_HUMID_RELAY, OUTPUT);
  pinMode(PIN_RED_LED, OUTPUT);
  pinMode(PIN_GREEN_LED, OUTPUT);
  pinMode(PIN_BLUE_LED, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  
  // 注意：黄色LED和白色LED不需要设置pinMode，因为PWM会处理
  
  // 初始化PWM通道
  setupPWMChannels();
  
  // 初始状态：所有设备关闭
  setFan(false);
  setHumidifier(false);
  setCurtainPercent(0);
  setWindowPercent(0);
  setRedLED(false);
  setGreenLED(false);
  setBlueLED(false);
  setWarmLightPercent(0);
  setMainLightPercent(0);
  setBuzzer(false);
  
  Serial.println("设备控制模块初始化完成！");
}

void Actuators::setupPWMChannels() {
  // 配置黄色LED（暖灯）PWM
  ledcSetup(YELLOW_LED_PWM_CHANNEL, LED_PWM_FREQ, YELLOW_LED_PWM_RES);
  ledcAttachPin(PIN_YELLOW_LED, YELLOW_LED_PWM_CHANNEL);
  
  // 配置白色LED（主灯）PWM
  ledcSetup(WHITE_LED_PWM_CHANNEL, LED_PWM_FREQ, WHITE_LED_PWM_RES);
  ledcAttachPin(PIN_WHITE_LED, WHITE_LED_PWM_CHANNEL);
  
  // 配置窗帘舵机PWM
  ledcSetup(CURTAIN_SERVO_PWM_CHANNEL, SERVO_PWM_FREQ, SERVO_PWM_RES);
  ledcAttachPin(PIN_CURTAIN_SERVO, CURTAIN_SERVO_PWM_CHANNEL);
  
  // 配置窗户舵机PWM
  ledcSetup(WINDOW_SERVO_PWM_CHANNEL, SERVO_PWM_FREQ, SERVO_PWM_RES);
  ledcAttachPin(PIN_WINDOW_SERVO, WINDOW_SERVO_PWM_CHANNEL);
  
  Serial.println("PWM通道初始化完成");
}

// ==================== 继电器控制 ====================

void Actuators::setFan(bool state) {
  fanState = state;
  digitalWrite(PIN_FAN_RELAY, state ? HIGH : LOW);
  Serial.print("风扇 ");
  Serial.println(state ? "已打开" : "已关闭");
}

void Actuators::setHumidifier(bool state) {
  humidifierState = state;
  digitalWrite(PIN_HUMID_RELAY, state ? HIGH : LOW);
  Serial.print("加湿器 ");
  Serial.println(state ? "已打开" : "已关闭");
}

bool Actuators::getFanState() const {
  return fanState;
}

bool Actuators::getHumidifierState() const {
  return humidifierState;
}

// ==================== 舵机控制 ====================

int Actuators::percentToAngle(int percent, int minAngle, int maxAngle) {
  percent = constrain(percent, 0, 100);
  return map(percent, 0, 100, minAngle, maxAngle);
}

int Actuators::angleToPercent(int angle, int minAngle, int maxAngle) {
  angle = constrain(angle, minAngle, maxAngle);
  return map(angle, minAngle, maxAngle, 0, 100);
}

void Actuators::setServoAngle(int pin, int angle, int channel) {
  // ESP32舵机控制：将角度转换为PWM占空比
  // 舵机标准：0.5ms脉冲对应0°，2.5ms脉冲对应180°
  // 对于50Hz频率（20ms周期），占空比为 (0.5ms~2.5ms)/20ms = 2.5%~12.5%
  
  // 将角度转换为占空比（0-65535）
  int duty = map(angle, 0, 180, 1638, 8192); // 1638 = 2.5% of 65535, 8192 = 12.5% of 65535
  ledcWrite(channel, duty);
  delay(15); // 给舵机时间移动到指定位置
}

void Actuators::setCurtainPercent(int percent) {
  curtainPercent = constrain(percent, 0, 100);
  int angle = percentToAngle(curtainPercent, CURTAIN_ANGLE_MIN, CURTAIN_ANGLE_MAX);
  setServoAngle(PIN_CURTAIN_SERVO, angle, CURTAIN_SERVO_PWM_CHANNEL);
  Serial.print("窗帘已设置为 ");
  Serial.print(curtainPercent);
  Serial.println("%");
}

void Actuators::setWindowPercent(int percent) {
  windowPercent = constrain(percent, 0, 100);
  int angle = percentToAngle(windowPercent, WINDOW_ANGLE_MIN, WINDOW_ANGLE_MAX);
  setServoAngle(PIN_WINDOW_SERVO, angle, WINDOW_SERVO_PWM_CHANNEL);
  Serial.print("窗户已设置为 ");
  Serial.print(windowPercent);
  Serial.println("%");
}

int Actuators::getCurtainPercent() const {
  return curtainPercent;
}

int Actuators::getWindowPercent() const {
  return windowPercent;
}

// ==================== LED控制 ====================

void Actuators::setLEDBrightness(int pin, int percent, int channel) {
  // 注意：灌电流接法，需要反向控制！
  // percent: 0-100, 0=熄灭, 100=最亮
  // PWM: 0-255, 0=低电平(点亮), 255=高电平(熄灭)
  
  percent = constrain(percent, 0, 100);
  int pwmValue = map(percent, 0, 100, 255, 0); // 反向映射
  
  ledcWrite(channel, pwmValue);
}

void Actuators::setRedLED(bool state) {
  redLEDState = state;
  // 灌电流接法：LOW=点亮, HIGH=熄灭
  digitalWrite(PIN_RED_LED, state ? LOW : HIGH);
  Serial.print("红色LED（电源指示） ");
  Serial.println(state ? "已点亮" : "已熄灭");
}

void Actuators::setGreenLED(bool state) {
  greenLEDState = state;
  digitalWrite(PIN_GREEN_LED, state ? LOW : HIGH);
  Serial.print("绿色LED（布防指示） ");
  Serial.println(state ? "已点亮" : "已熄灭");
}

void Actuators::setBlueLED(bool state) {
  blueLEDState = state;
  digitalWrite(PIN_BLUE_LED, state ? LOW : HIGH);
  Serial.print("蓝色LED（报警指示） ");
  Serial.println(state ? "已点亮" : "已熄灭");
}

void Actuators::setWarmLightPercent(int percent) {
  warmLightPercent = constrain(percent, 0, 100);
  setLEDBrightness(PIN_YELLOW_LED, warmLightPercent, YELLOW_LED_PWM_CHANNEL);
  Serial.print("暖灯（黄色LED）亮度已设置为 ");
  Serial.print(warmLightPercent);
  Serial.println("%");
}

void Actuators::setMainLightPercent(int percent) {
  mainLightPercent = constrain(percent, 0, 100);
  setLEDBrightness(PIN_WHITE_LED, mainLightPercent, WHITE_LED_PWM_CHANNEL);
  Serial.print("主灯（白色LED）亮度已设置为 ");
  Serial.print(mainLightPercent);
  Serial.println("%");
}

bool Actuators::getWarmLightState() const {
  return warmLightPercent > 0;
}

bool Actuators::getMainLightState() const {
  return mainLightPercent > 0;
}

int Actuators::getWarmLightPercent() const {
  return warmLightPercent;
}

int Actuators::getMainLightPercent() const {
  return mainLightPercent;
}

bool Actuators::getBlueLEDState() const {
  return blueLEDState;
}

// ==================== 蜂鸣器控制 ====================

void Actuators::setBuzzer(bool state) {
  digitalWrite(PIN_BUZZER, state ? HIGH : LOW);
  if (state) {
    Serial.println("蜂鸣器已打开");
  } else {
    Serial.println("蜂鸣器已关闭");
  }
}

void Actuators::beepShort() {
  Serial.println("蜂鸣器：短鸣一声");
  digitalWrite(PIN_BUZZER, HIGH);
  delay(100);
  digitalWrite(PIN_BUZZER, LOW);
}

void Actuators::alarmBeep() {
  Serial.println("蜂鸣器：报警鸣叫");
  for (int i = 0; i < 3; i++) {
    digitalWrite(PIN_BUZZER, HIGH);
    delay(200);
    digitalWrite(PIN_BUZZER, LOW);
    delay(100);
  }
}

void Actuators::fireAlarmBeep() {
  Serial.println("蜂鸣器：火灾报警鸣叫");
  for (int i = 0; i < 5; i++) {
    digitalWrite(PIN_BUZZER, HIGH);
    delay(100);
    digitalWrite(PIN_BUZZER, LOW);
    delay(50);
  }
}
