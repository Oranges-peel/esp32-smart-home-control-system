// sensors.cpp
#include "sensors.h"
#include "actuators.h"
#include <DHT.h>
#include <BH1750.h>

// 创建传感器对象
DHT dht(PIN_DHT11, DHT11);
BH1750 lightMeter;

Sensors::Sensors() {
  // 初始化传感器数据
  temperature = 0.0;
  humidity = 0.0;
  lightLevel = 0;
  personDetected = false;
  dataValid = false;
  
  // 初始化时间控制
  lastUpdateTime = 0;
  updateInterval = 2000; // 默认2秒更新一次
  
  // 初始化执行器引用
  actuatorsRef = nullptr;
  
  // 初始化错误计数
  dhtErrorCount = 0;
  bh1750ErrorCount = 0;
  pirErrorCount = 0;
  
  // 初始化传感器状态
  dhtInitialized = false;
  bh1750Initialized = false;
  pirInitialized = false;
  
  // 初始化PIR滤波
  lastPirState = false;
  lastPirChangeTime = 0;
  
  // 初始化温度湿度历史数据
  historyIndex = 0;
  for (int i = 0; i < filterSize; i++) {
    tempHistory[i] = 0.0;
    humiHistory[i] = 0.0;
  }
}

bool Sensors::init() {
  Serial.println("正在初始化传感器模块...");
  
  bool success = true;
  
  // 1. 初始化I2C
  if (!initI2C()) {
    Serial.println("错误：I2C初始化失败！");
    success = false;
  }
  
  // 2. 初始化DHT11
  if (!initDHT11()) {
    Serial.println("警告：DHT11初始化失败，将继续尝试...");
  }
  
  // 3. 初始化BH1750
  if (!initBH1750()) {
    Serial.println("警告：BH1750初始化失败，将继续尝试...");
  }
  
  // 4. 初始化PIR
  if (!initPIR()) {
    Serial.println("警告：PIR初始化失败，将继续尝试...");
  }
  
  if (success) {
    Serial.println("传感器模块初始化完成！");
  } else {
    Serial.println("传感器模块初始化存在问题，请检查硬件连接！");
  }
  
  return success;
}

bool Sensors::initI2C() {
  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(100000); // 设置I2C时钟频率为100kHz
  
  // 测试I2C总线
  byte error, address;
  int nDevices = 0;
  
  Serial.println("正在扫描I2C设备...");
  for (address = 1; address < 127; address++) {
    Wire.beginTransmission(address);
    error = Wire.endTransmission();
    
    if (error == 0) {
      Serial.print("发现I2C设备，地址: 0x");
      if (address < 16) Serial.print("0");
      Serial.print(address, HEX);
      Serial.println();
      
      nDevices++;
    }
  }
  
  if (nDevices == 0) {
    Serial.println("未发现任何I2C设备！");
    return false;
  }
  
  Serial.println("I2C初始化完成");
  return true;
}

bool Sensors::initDHT11() {
  dht.begin();
  delay(100); // 给传感器初始化时间
  
  // 尝试读取一次测试
  float testTemp = dht.readTemperature();
  float testHumi = dht.readHumidity();
  
  if (isnan(testTemp) || isnan(testHumi)) {
    Serial.println("DHT11初始化失败，请检查接线！");
    dhtInitialized = false;
    return false;
  }
  
  Serial.println("DHT11初始化成功");
  dhtInitialized = true;
  return true;
}

bool Sensors::initBH1750() {
  if (lightMeter.begin(BH1750::CONTINUOUS_HIGH_RES_MODE, BH1750_ADDRESS, &Wire)) {
    Serial.println("BH1750初始化成功");
    bh1750Initialized = true;
    return true;
  } else {
    Serial.println("BH1750初始化失败，请检查接线！");
    bh1750Initialized = false;
    return false;
  }
}

bool Sensors::initPIR() {
  pinMode(PIN_PIR, INPUT);
  
  // 等待PIR传感器稳定
  Serial.println("正在等待PIR传感器稳定（约5秒）...");
  
  for (int i = 0; i < 5; i++) {
    delay(1000);
    Serial.print(".");
  }
  Serial.println();
  
  // 读取初始状态
  int pirValue = digitalRead(PIN_PIR);
  lastPirState = (pirValue == HIGH);
  
  Serial.print("PIR初始化完成，初始状态：");
  Serial.println(lastPirState ? "检测到人" : "无人");
  
  pirInitialized = true;
  return true;
}

void Sensors::updateAllSensors() {
  unsigned long currentTime = millis();
  
  // 检查是否到达更新间隔
  if (currentTime - lastUpdateTime < updateInterval) {
    return;
  }
  
  lastUpdateTime = currentTime;
  
  // 读取所有传感器
  bool tempSuccess = readDHT11();
  bool lightSuccess = readBH1750();
  bool pirSuccess = readPIR();
  
  // 更新数据有效性标志
  dataValid = (tempSuccess && lightSuccess && pirSuccess);
  
  // 如果数据有效，打印当前传感器数据
  if (dataValid) {
    Serial.print("传感器数据 - 温度: ");
    Serial.print(temperature);
    Serial.print("°C, 湿度: ");
    Serial.print(humidity);
    Serial.print("%, 光照: ");
    Serial.print(lightLevel);
    Serial.print(" Lux, 人体: ");
    Serial.println(personDetected ? "是" : "否");
  }
}

bool Sensors::readDHT11() {
  if (!dhtInitialized) {
    return false;
  }
  
  float temp = dht.readTemperature();
  float humi = dht.readHumidity();
  
  // 检查读取是否成功
  if (isnan(temp) || isnan(humi)) {
    dhtErrorCount++;
    
    if (dhtErrorCount >= 3) {
      handleSensorError("DHT11");
      dhtErrorCount = 0;
    }
    
    return false;
  }
  
  // 重置错误计数
  dhtErrorCount = 0;
  
  // 使用滑动平均滤波
  tempHistory[historyIndex] = temp;
  humiHistory[historyIndex] = humi;
  historyIndex = (historyIndex + 1) % filterSize;
  
  // 计算平均值
  temperature = calculateAverage(tempHistory, filterSize);
  humidity = calculateAverage(humiHistory, filterSize);
  
  return true;
}

bool Sensors::readBH1750() {
  if (!bh1750Initialized) {
    return false;
  }
  
  float lux = lightMeter.readLightLevel();
  
  // 检查读取是否成功
  if (lux < 0) {
    bh1750ErrorCount++;
    
    if (bh1750ErrorCount >= 3) {
      handleSensorError("BH1750");
      bh1750ErrorCount = 0;
    }
    
    return false;
  }
  
  // 重置错误计数
  bh1750ErrorCount = 0;
  
  // 限制光照值在合理范围内
  lightLevel = constrain((uint16_t)lux, 0, 65535);
  
  return true;
}

bool Sensors::readPIR() {
  if (!pirInitialized) {
    return false;
  }
  
  int pirValue = digitalRead(PIN_PIR);
  bool currentState = (pirValue == HIGH);
  
  // 防抖动处理
  unsigned long currentTime = millis();
  
  if (currentState != lastPirState) {
    if (currentTime - lastPirChangeTime > pirDebounceTime) {
      lastPirState = currentState;
      personDetected = currentState;
      lastPirChangeTime = currentTime;
      
      // 如果有人进入，触发蜂鸣器短鸣
      if (personDetected && actuatorsRef != nullptr) {
        actuatorsRef->beepShort();
      }
      
      Serial.print("人体状态改变：");
      Serial.println(personDetected ? "检测到人" : "无人");
    }
  }
  
  return true;
}

float Sensors::getTemperature() const {
  return temperature;
}

float Sensors::getHumidity() const {
  return humidity;
}

uint16_t Sensors::getLightLevel() const {
  return lightLevel;
}

bool Sensors::isPersonDetected() const {
  return personDetected;
}

bool Sensors::isDataValid() const {
  return dataValid;
}

void Sensors::setUpdateInterval(unsigned long interval) {
  updateInterval = interval;
  Serial.print("传感器更新间隔设置为: ");
  Serial.print(interval);
  Serial.println(" 毫秒");
}

void Sensors::setActuatorsReference(Actuators* actuators) {
  actuatorsRef = actuators;
  Serial.println("已设置执行器引用");
}

void Sensors::handleSensorError(const char* sensorName) {
  Serial.print("传感器错误: ");
  Serial.print(sensorName);
  Serial.println(" 读取失败，请检查硬件连接！");
  
  // 如果是DHT11错误，尝试重新初始化
  if (strcmp(sensorName, "DHT11") == 0) {
    Serial.println("尝试重新初始化DHT11...");
    dhtInitialized = initDHT11();
  }
  // 如果是BH1750错误，尝试重新初始化
  else if (strcmp(sensorName, "BH1750") == 0) {
    Serial.println("尝试重新初始化BH1750...");
    bh1750Initialized = initBH1750();
  }
}

void Sensors::calibrateSensors() {
  Serial.println("开始传感器校准...");
  
  // 校准光照传感器（需要在特定光照条件下进行）
  Serial.println("请将光照传感器置于黑暗环境中...");
  delay(5000);
  
  if (bh1750Initialized) {
    // 在黑暗环境中读取基准值
    float darkReading = lightMeter.readLightLevel();
    Serial.print("黑暗环境读数: ");
    Serial.print(darkReading);
    Serial.println(" Lux");
  }
  
  Serial.println("请将光照传感器置于明亮环境中...");
  delay(5000);
  
  if (bh1750Initialized) {
    // 在明亮环境中读取基准值
    float brightReading = lightMeter.readLightLevel();
    Serial.print("明亮环境读数: ");
    Serial.print(brightReading);
    Serial.println(" Lux");
  }
  
  // 校准PIR传感器
  Serial.println("正在校准PIR传感器...");
  Serial.println("请确保校准期间无人移动...");
  delay(10000);
  
  int pirCalibration = digitalRead(PIN_PIR);
  Serial.print("PIR校准值: ");
  Serial.println(pirCalibration);
  
  Serial.println("传感器校准完成！");
}

void Sensors::testAllSensors() {
  Serial.println("\n========== 开始传感器测试 ==========");
  
  // 测试DHT11
  Serial.println("测试DHT11温湿度传感器...");
  if (dhtInitialized) {
    float temp = dht.readTemperature();
    float humi = dht.readHumidity();
    
    if (isnan(temp) || isnan(humi)) {
      Serial.println("DHT11测试失败！");
    } else {
      Serial.print("温度: ");
      Serial.print(temp);
      Serial.print("°C, 湿度: ");
      Serial.print(humi);
      Serial.println("%");
    }
  } else {
    Serial.println("DHT11未初始化！");
  }
  
  // 测试BH1750
  Serial.println("测试BH1750光照传感器...");
  if (bh1750Initialized) {
    float lux = lightMeter.readLightLevel();
    
    if (lux < 0) {
      Serial.println("BH1750测试失败！");
    } else {
      Serial.print("光照强度: ");
      Serial.print(lux);
      Serial.println(" Lux");
    }
  } else {
    Serial.println("BH1750未初始化！");
  }
  
  // 测试PIR
  Serial.println("测试HC-SR501人体红外传感器...");
  if (pirInitialized) {
    Serial.println("请在传感器前移动测试...");
    
    bool lastState = personDetected;
    unsigned long startTime = millis();
    
    while (millis() - startTime < 10000) { // 测试10秒
      readPIR();
      
      if (personDetected != lastState) {
        Serial.print("人体检测状态改变: ");
        Serial.println(personDetected ? "检测到人" : "无人");
        lastState = personDetected;
      }
      
      delay(100);
    }
  } else {
    Serial.println("PIR未初始化！");
  }
  
  Serial.println("========== 传感器测试完成 ==========\n");
}

float Sensors::calculateAverage(float* array, int size) {
  float sum = 0.0;
  int count = 0;
  
  for (int i = 0; i < size; i++) {
    if (array[i] > 0.0) { // 忽略零值
      sum += array[i];
      count++;
    }
  }
  
  if (count > 0) {
    return sum / count;
  } else {
    return 0.0;
  }
}
