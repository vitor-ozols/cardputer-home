#pragma once

#include "AudioBackend.h"

class AudioBackendEsp8266Audio : public AudioBackend {
public:
  bool begin() override;
  bool playUrl(const String &url) override;
  void pause() override;
  void resume() override;
  void stop() override;
  void setVolume(int volume) override;
  bool isPlaying() const override;
  bool isBuffering() const override;
  void update() override;
  String getError() const override;

private:
  bool playing = false;
  bool paused = false;
  int volume = 60;
  String lastError;
};

