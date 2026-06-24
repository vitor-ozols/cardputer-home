#pragma once

#include <Arduino.h>

enum class KeyAction {
  None,
  Up,
  Down,
  Left,
  Right,
  Enter,
  Back,
  Space,
  Next,
  Previous,
  VolumeUp,
  VolumeDown,
  Refresh,
  Trigger,
  Pause,
  Logs,
  Start,
  ConfirmYes,
  ConfirmNo,
  Character
};

struct KeyEvent {
  KeyAction action = KeyAction::None;
  char ch = 0;
};

class KeyboardHandler {
public:
  void begin();
  KeyEvent update();
};

