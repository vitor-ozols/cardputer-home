#pragma once

#include <Arduino.h>

class AudioBackend {
public:
  virtual ~AudioBackend() = default;
  virtual bool begin() = 0;
  virtual bool playUrl(const String &url) = 0;
  virtual void pause() = 0;
  virtual void resume() = 0;
  virtual void stop() = 0;
  virtual void setVolume(int volume) = 0;
  virtual bool isPlaying() const = 0;
  virtual bool isBuffering() const = 0;
  virtual void update() = 0;
  virtual String getError() const = 0;
};

