// config.h
#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// ==================== GPIO 引脚定义 ====================

// 传感器引脚
#define PIN_DHT11         13    // 温湿度传感器数据引脚
#define PIN_PIR           26    // 人体红外传感器输出引脚

// I2C 引脚
#define PIN_SDA           21    // I2C数据线
#define PIN_SCL           22    // I2C时钟线

// 执行器引脚
#define PIN_FAN_RELAY     14    // 风扇继电器控制
#define PIN_HUMID_RELAY   27    // 加湿器继电器控制
#define PIN_CURTAIN_SERVO 25    // 窗帘舵机控制
#define PIN_WINDOW_SERVO  19    // 窗户舵机控制

// LED 指示灯引脚
#define PIN_RED_LED       23    // 红色LED - 电源指示灯
#define PIN_GREEN_LED     18    // 绿色LED - 布防模式指示灯
#define PIN_BLUE_LED      4     // 蓝色LED - 报警指示灯
#define PIN_YELLOW_LED    32    // 黄色LED - 暖灯
#define PIN_WHITE_LED     33    // 白色LED - 主灯

// 按键引脚
#define PIN_POWER_BTN     15    // 电源总开关按键
#define PIN_MODE_BTN      5     // 模式切换按键
#define PIN_SELECT_BTN    17    // 执行器选择按键
#define PIN_ACTION_BTN    16    // 执行器开关/调整按键

// 蜂鸣器引脚
#define PIN_BUZZER        12    // 蜂鸣器控制引脚

// ==================== 系统阈值设置 ====================

// 温度控制阈值
#define TEMP_FAN_ON       28.0  // 温度高于此值打开风扇 (°C)
#define TEMP_FAN_OFF      26.0  // 温度低于此值关闭风扇 (°C)
#define TEMP_HEAT_ON      18.0  // 温度低于此值打开暖灯 (°C)
#define TEMP_HEAT_OFF     20.0  // 温度高于此值关闭暖灯 (°C)
#define TEMP_FIRE_ALARM   70.0  // 温度高于此值触发火灾报警 (°C)

// 湿度控制阈值
#define HUMI_WINDOW_ON    90.0  // 湿度高于此值打开窗户+风扇 (%)
#define HUMI_WINDOW_OFF   85.0  // 湿度低于此值关闭窗户+风扇 (%)
#define HUMI_HUMID_ON     40.0  // 湿度低于此值打开加湿器 (%)
#define HUMI_HUMID_OFF    45.0  // 湿度高于此值关闭加湿器 (%)

// 光照控制阈值
#define LIGHT_OPEN_CURTAIN  100  // 光照低于此值尝试开窗帘 (Lux)
#define LIGHT_OPEN_LIGHT    100  // 开窗帘后光照仍低于此值开灯 (Lux)
#define LIGHT_CLOSE_LIGHT   150  // 光照高于此值尝试关灯 (Lux)
#define LIGHT_CLOSE_CURTAIN 150  // 关灯后光照仍高于此值关窗帘 (Lux)

// ==================== 舵机角度设置 ====================

// 窗帘舵机角度 (0-180度)
#define CURTAIN_ANGLE_MIN   0    // 完全关闭
#define CURTAIN_ANGLE_MAX   180  // 完全打开

// 窗户舵机角度 (0-90度)
#define WINDOW_ANGLE_MIN    0    // 完全关闭
#define WINDOW_ANGLE_MAX    90   // 完全打开

// ==================== 系统常量 ====================

// 系统模式枚举
enum SystemMode {
  MODE_OFF,      // 系统关闭（待机）
  MODE_NORMAL,   // 常态模式
  MODE_SECURITY, // 布防模式
  MODE_MANUAL,   // 手动模式
  MODE_CLOUD     // 云端模式
};

// 执行器类型枚举
enum ActuatorType {
  ACTUATOR_CURTAIN,    // 窗帘
  ACTUATOR_WINDOW,     // 窗户
  ACTUATOR_FAN,        // 风扇
  ACTUATOR_HUMIDIFIER, // 加湿器
  ACTUATOR_WARM_LIGHT, // 暖灯（黄色LED）
  ACTUATOR_MAIN_LIGHT, // 主灯（白色LED）
  ACTUATOR_COUNT       // 执行器总数（用于循环）
};

// 报警类型枚举
enum AlarmType {
  ALARM_NONE,       // 无报警
  ALARM_INTRUSION,  // 入侵报警（布防模式下检测到人）
  ALARM_FIRE,       // 火灾报警（温度过高）
  ALARM_HUMIDITY    // 湿度过高报警
};

// 执行器状态结构体
struct ActuatorState {
  bool isOn;           // 开关状态
  int  percent;        // 百分比（0-100），用于窗帘、窗户和LED
  int  currentAngle;   // 当前角度（舵机专用）
};

// ==================== 系统配置 ====================

// WiFi 配置（硬编码）
extern const char* WIFI_SSID;
extern const char* WIFI_PASSWORD;

// Blinker 配置
extern const char* BLINKER_AUTH;

// 系统版本
extern const char* SYSTEM_VERSION;

// ==================== 设备地址 ====================

// I2C 设备地址
#define OLED_ADDRESS    0x3C  // OLED显示屏地址
#define BH1750_ADDRESS  0x23  // GY-30光照传感器地址

// ==================== 系统参数 ====================

// 按键长按时间阈值（毫秒）
#define LONG_PRESS_TIME  500

// 报警持续时间（毫秒）
#define ALARM_DURATION   10000

// 湿度控制检测间隔（毫秒）
#define HUMIDITY_CHECK_INTERVAL 600000  // 10分钟

// 湿度报警延迟（毫秒） - 10分钟
#define HUMIDITY_ALARM_DELAY 600000

// ==================== LED PWM 配置 ====================
// 每个LED需要独立的PWM通道
#define LED_PWM_FREQ     5000  // 5kHz

// 黄色LED（暖灯）PWM通道
#define YELLOW_LED_PWM_CHANNEL  0
#define YELLOW_LED_PWM_RES      8     // 8位分辨率（0-255）

// 白色LED（主灯）PWM通道
#define WHITE_LED_PWM_CHANNEL   1
#define WHITE_LED_PWM_RES       8     // 8位分辨率（0-255）

// ==================== 舵机 PWM 配置 ====================
#define SERVO_PWM_FREQ          50    // 50Hz
// 每个舵机需要独立通道
#define CURTAIN_SERVO_PWM_CHANNEL 2
#define WINDOW_SERVO_PWM_CHANNEL  3
#define SERVO_PWM_RES           16    // 16位分辨率（0-65535）

// 蜂鸣器音调
#define BUZZER_SHORT_BEEP  1000  // 短鸣频率
#define BUZZER_ALARM_FREQ  2000  // 报警频率

// 光照控制状态枚举
enum LightControlState {
  LIGHT_IDLE,                // 空闲状态
  LIGHT_WAIT_FOR_CURTAIN,    // 等待窗帘完全打开
  LIGHT_CHECK_AFTER_CURTAIN, // 打开窗帘后检查光照
  LIGHT_WAIT_FOR_LIGHT_OFF,  // 等待灯完全关闭
  LIGHT_CHECK_AFTER_LIGHT_OFF // 关灯后检查光照
};

#endif // CONFIG_H
