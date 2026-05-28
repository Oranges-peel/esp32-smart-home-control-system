// buttons.cpp
#include "buttons.h"

Buttons::Buttons() {
  lastDebounceTime = 0;
  longPressTime = LONG_PRESS_TIME; // 使用config.h中的默认值
  
  // 初始化回调函数
  powerCallback = nullptr;
  modeCallback = nullptr;
  selectCallback = nullptr;
  actionCallback = nullptr;
}

void Buttons::init() {
  Serial.println("正在初始化按键模块...");
  
  // 初始化所有按键引脚（使用内部上拉电阻）
  for (int i = 0; i < BUTTON_COUNT; i++) {
    pinMode(buttonPins[i], INPUT_PULLUP);
    
    // 初始化按键状态
    buttonStates[i].pin = buttonPins[i];
    buttonStates[i].lastState = HIGH; // 上拉电阻，默认高电平
    buttonStates[i].currentState = HIGH;
    buttonStates[i].pressed = false;
    buttonStates[i].released = false;
    buttonStates[i].pressTime = 0;
    buttonStates[i].releaseTime = 0;
    buttonStates[i].longPressTriggered = false;
    buttonStates[i].event = NO_EVENT;
  }
  
  Serial.println("按键模块初始化完成！");
  Serial.println("按键分配：");
  Serial.println("  电源键: GPIO" + String(PIN_POWER_BTN));
  Serial.println("  模式键: GPIO" + String(PIN_MODE_BTN));
  Serial.println("  选择键: GPIO" + String(PIN_SELECT_BTN));
  Serial.println("  动作键: GPIO" + String(PIN_ACTION_BTN));
}

void Buttons::update() {
  // 读取按键状态
  readButtons();
  
  // 处理按键事件
  processButtonEvents();
}

void Buttons::readButtons() {
  unsigned long currentTime = millis();
  
  // 消抖：避免过于频繁的读取
  if (currentTime - lastDebounceTime < debounceDelay) {
    return;
  }
  
  lastDebounceTime = currentTime;
  
  for (int i = 0; i < BUTTON_COUNT; i++) {
    // 读取当前状态（内部上拉，按下时为LOW）
    bool reading = digitalRead(buttonPins[i]);
    
    // 保存上一次状态
    buttonStates[i].lastState = buttonStates[i].currentState;
    buttonStates[i].currentState = reading;
    
    // 检测按键按下（下降沿）
    if (buttonStates[i].lastState == HIGH && buttonStates[i].currentState == LOW) {
      buttonStates[i].pressed = true;
      buttonStates[i].pressTime = currentTime;
      buttonStates[i].longPressTriggered = false;
      buttonStates[i].event = NO_EVENT; // 重置事件
    }
    
    // 检测按键释放（上升沿）
    if (buttonStates[i].lastState == LOW && buttonStates[i].currentState == HIGH) {
      buttonStates[i].released = true;
      buttonStates[i].releaseTime = currentTime;
    }
    
    // 更新单个按键状态
    updateButtonState((ButtonType)i);
  }
}

void Buttons::updateButtonState(ButtonType button) {
  unsigned long currentTime = millis();
  ButtonState& state = buttonStates[button];
  
  // 检查长按
  if (state.currentState == LOW && !state.longPressTriggered) {
    if (currentTime - state.pressTime >= longPressTime) {
      state.longPressTriggered = true;
      state.event = LONG_PRESS_HOLD;
      
      // 触发长按保持回调（仅限动作键）
      if (button == BUTTON_ACTION && actionCallback != nullptr) {
        actionCallback(LONG_PRESS_HOLD);
      }
    }
  }
}

void Buttons::processButtonEvents() {
  unsigned long currentTime = millis();
  
  for (int i = 0; i < BUTTON_COUNT; i++) {
    ButtonState& state = buttonStates[i];
    
    // 处理按键释放事件
    if (state.released) {
      state.released = false;
      
      // 计算按下持续时间
      unsigned long pressDuration = currentTime - state.pressTime;
      
      // 判断是短按还是长按
      if (pressDuration < longPressTime) {
        state.event = SHORT_PRESS;
        
        // 处理按键事件
        handleButtonEvent((ButtonType)i, SHORT_PRESS);
      } else if (!state.longPressTriggered) {
        // 长按但未触发长按保持（通常不会发生，因为长按时会触发）
        state.event = LONG_PRESS;
        
        // 处理按键事件
        handleButtonEvent((ButtonType)i, LONG_PRESS);
      }
      
      // 重置长按触发标志
      state.longPressTriggered = false;
    }
  }
}

void Buttons::handleButtonEvent(ButtonType button, ButtonEvent event) {
  switch (button) {
    case BUTTON_POWER:
      // 电源键：触发回调，不管理状态
      if (powerCallback != nullptr) {
        powerCallback();
      }
      break;
      
    case BUTTON_MODE:
      // 模式键：触发回调
      if (modeCallback != nullptr) {
        modeCallback();
      }
      break;
      
    case BUTTON_SELECT:
      // 选择键：触发回调
      if (selectCallback != nullptr) {
        selectCallback();
      }
      break;
      
    case BUTTON_ACTION:
      // 动作键：触发回调，传递事件类型
      if (actionCallback != nullptr) {
        actionCallback(event);
      }
      break;
      
    default:
      break;
  }
}

ButtonEvent Buttons::getButtonEvent(ButtonType button) {
  ButtonEvent event = buttonStates[button].event;
  buttonStates[button].event = NO_EVENT; // 读取后清除事件
  return event;
}

bool Buttons::getButtonRawState(ButtonType button) {
  if (button >= 0 && button < BUTTON_COUNT) {
    return digitalRead(buttonPins[button]) == LOW; // 返回true表示按下
  }
  return false;
}

void Buttons::setPowerCallback(void (*callback)()) {
  powerCallback = callback;
}

void Buttons::setModeCallback(void (*callback)()) {
  modeCallback = callback;
}

void Buttons::setSelectCallback(void (*callback)()) {
  selectCallback = callback;
}

void Buttons::setActionCallback(void (*callback)(ButtonEvent)) {
  actionCallback = callback;
}

void Buttons::setLongPressTime(unsigned long time) {
  longPressTime = time;
}

void Buttons::resetAll() {
  for (int i = 0; i < BUTTON_COUNT; i++) {
    buttonStates[i].pressed = false;
    buttonStates[i].released = false;
    buttonStates[i].event = NO_EVENT;
    buttonStates[i].longPressTriggered = false;
  }
}

void Buttons::testButtons() {
  Serial.println("\n========== 按键测试开始 ==========");
  Serial.println("请按以下顺序测试按键：");
  Serial.println("1. 按电源键 - 应触发电源回调");
  Serial.println("2. 按模式键 - 应触发模式回调");
  Serial.println("3. 按选择键 - 应触发选择回调");
  Serial.println("4. 短按动作键 - 应触发短按回调");
  Serial.println("5. 长按动作键(>500ms) - 应触发长按回调");
  Serial.println("6. 测试时观察串口输出");
  Serial.println("==============================\n");
  
  // 显示当前按键引脚状态
  Serial.println("当前按键引脚状态：");
  for (int i = 0; i < BUTTON_COUNT; i++) {
    Serial.print("  ");
    Serial.print(getButtonName((ButtonType)i));
    Serial.print("(GPIO");
    Serial.print(buttonPins[i]);
    Serial.print("): ");
    Serial.println(digitalRead(buttonPins[i]) == HIGH ? "释放" : "按下");
  }
  Serial.println();
}

String Buttons::getButtonName(ButtonType button) {
  switch (button) {
    case BUTTON_POWER:  return "电源键";
    case BUTTON_MODE:   return "模式键";
    case BUTTON_SELECT: return "选择键";
    case BUTTON_ACTION: return "动作键";
    default:            return "未知按键";
  }
}
