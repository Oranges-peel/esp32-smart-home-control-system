// buttons.h
#ifndef BUTTONS_H
#define BUTTONS_H

#include <Arduino.h>
#include "config.h"

// 按键事件类型
enum ButtonEvent {
  NO_EVENT,          // 无事件
  SHORT_PRESS,       // 短按
  LONG_PRESS,        // 长按
  LONG_PRESS_HOLD    // 长按保持（持续按下）
};

// 按键类型
enum ButtonType {
  BUTTON_POWER,      // 电源按键
  BUTTON_MODE,       // 模式切换按键
  BUTTON_SELECT,     // 执行器选择按键
  BUTTON_ACTION,     // 执行器动作按键
  BUTTON_COUNT       // 按键总数
};

class Buttons {
public:
  // 构造函数和初始化
  Buttons();
  void init();
  
  // 更新按键状态（需在loop中定期调用）
  void update();
  
  // 获取按键事件
  ButtonEvent getButtonEvent(ButtonType button);
  
  // 设置按键回调函数（可选）
  void setPowerCallback(void (*callback)());      // 电源按键回调（无参数）
  void setModeCallback(void (*callback)());       // 模式按键回调
  void setSelectCallback(void (*callback)());     // 选择按键回调
  void setActionCallback(void (*callback)(ButtonEvent)); // 动作按键回调
  
  // 长按时间配置
  void setLongPressTime(unsigned long time);
  
  // 重置所有按键状态
  void resetAll();
  
  // 按键测试函数
  void testButtons();
  
  // 获取按键原始状态（用于测试）
  bool getButtonRawState(ButtonType button);
  
private:
  // 按键引脚数组
  const int buttonPins[BUTTON_COUNT] = {
    PIN_POWER_BTN,
    PIN_MODE_BTN,
    PIN_SELECT_BTN,
    PIN_ACTION_BTN
  };
  
  // 按键状态结构
  struct ButtonState {
    int pin;                    // 引脚
    bool lastState;             // 上一次状态
    bool currentState;          // 当前状态
    bool pressed;               // 是否按下
    bool released;              // 是否释放
    unsigned long pressTime;    // 按下时间
    unsigned long releaseTime;  // 释放时间
    bool longPressTriggered;    // 长按已触发
    ButtonEvent event;          // 当前事件
  };
  
  // 按键状态数组
  ButtonState buttonStates[BUTTON_COUNT];
  
  // 消抖参数
  unsigned long lastDebounceTime;
  const unsigned long debounceDelay = 50; // 消抖时间50ms
  
  // 长按时间阈值
  unsigned long longPressTime;
  
  // 回调函数
  void (*powerCallback)();
  void (*modeCallback)();
  void (*selectCallback)();
  void (*actionCallback)(ButtonEvent);
  
  // 内部函数
  void readButtons();
  void processButtonEvents();
  void handleButtonEvent(ButtonType button, ButtonEvent event);
  
  // 更新单个按键状态
  void updateButtonState(ButtonType button);
  
  // 按键名称辅助函数
  String getButtonName(ButtonType button);
};

#endif // BUTTONS_H
