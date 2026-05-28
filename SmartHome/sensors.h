// sensors.h
#ifndef SENSORS_H
#define SENSORS_H

#include <Arduino.h>
#include <Wire.h>
#include "config.h"

// 前向声明，避免循环依赖
class Actuators;

class Sensors {
public:
  // 构造函数和初始化
  Sensors();
  bool init();
  
  // 传感器数据读取
  void updateAllSensors();
  
  // 获取传感器数据
  float getTemperature() const;
  float getHumidity() const;
  uint16_t getLightLevel() const;
  bool isPersonDetected() const;
  bool isDataValid() const;
  
  // 传感器校准和测试
  void calibrateSensors();
  void testAllSensors();
  
  // 设置传感器读取间隔
  void setUpdateInterval(unsigned long interval);
  
  // 设置执行器引用（用于报警）
  void setActuatorsReference(Actuators* actuators);
  
private:
  // 传感器数据变量
  float temperature;
  float humidity;
  uint16_t lightLevel;
  bool personDetected;
  bool dataValid;
  
  // 时间控制变量
  unsigned long lastUpdateTime;
  unsigned long updateInterval;
  
  // 执行器引用（用于报警时控制蜂鸣器等）
  Actuators* actuatorsRef;
  
  // 传感器读取函数
  bool readDHT11();
  bool readBH1750();
  bool readPIR();
  
  // 传感器错误处理
  void handleSensorError(const char* sensorName);
  
  // 错误计数
  int dhtErrorCount;
  int bh1750ErrorCount;
  int pirErrorCount;
  
  // 传感器状态标志
  bool dhtInitialized;
  bool bh1750Initialized;
  bool pirInitialized;
  
  // 人体检测滤波（防抖动）
  bool lastPirState;
  unsigned long lastPirChangeTime;
  const unsigned long pirDebounceTime = 100; // 毫秒
  
  // 温度湿度滤波
  const int filterSize = 5;
  float tempHistory[5];
  float humiHistory[5];
  int historyIndex;
  
  // 计算平均值
  float calculateAverage(float* array, int size);
  
  // 初始化I2C
  bool initI2C();
  
  // 初始化DHT11
  bool initDHT11();
  
  // 初始化BH1750
  bool initBH1750();
  
  // 初始化PIR
  bool initPIR();
};

#endif // SENSORS_H
