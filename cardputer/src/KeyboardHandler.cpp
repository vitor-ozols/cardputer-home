#include "KeyboardHandler.h"
#include <M5Cardputer.h>

void KeyboardHandler::begin() {}

KeyEvent KeyboardHandler::update() {
  KeyEvent event;
  if (!M5Cardputer.Keyboard.isChange() || !M5Cardputer.Keyboard.isPressed()) {
    return event;
  }

  if (M5Cardputer.Keyboard.isKeyPressed(KEY_ENTER)) event.action = KeyAction::Enter;
  else if (M5Cardputer.Keyboard.isKeyPressed(KEY_BACKSPACE)) event.action = KeyAction::Back;
  else if (M5Cardputer.Keyboard.isKeyPressed(';')) event.action = KeyAction::Up;
  else if (M5Cardputer.Keyboard.isKeyPressed('.')) event.action = KeyAction::Down;
  else if (M5Cardputer.Keyboard.isKeyPressed(',')) event.action = KeyAction::Left;
  else if (M5Cardputer.Keyboard.isKeyPressed('/')) event.action = KeyAction::Right;
  else {
    auto status = M5Cardputer.Keyboard.keysState();
    if (!status.word.empty()) {
      event.ch = status.word[0];
      char lower = event.ch >= 'A' && event.ch <= 'Z' ? event.ch + 32 : event.ch;
      if (lower == ' ') event.action = KeyAction::Space;
      else if (lower == 'n') event.action = KeyAction::Next;
      else if (lower == 'b') event.action = KeyAction::Previous;
      else if (lower == '+') event.action = KeyAction::VolumeUp;
      else if (lower == '-') event.action = KeyAction::VolumeDown;
      else if (lower == 'r') event.action = KeyAction::Refresh;
      else if (lower == 't') event.action = KeyAction::Trigger;
      else if (lower == 'p') event.action = KeyAction::Pause;
      else if (lower == 'l') event.action = KeyAction::Logs;
      else if (lower == 's') event.action = KeyAction::Start;
      else if (lower == 'y') event.action = KeyAction::ConfirmYes;
      else if (lower == 'n') event.action = KeyAction::ConfirmNo;
      else event.action = KeyAction::Character;
    }
  }
  return event;
}

