#pragma once

#include "AudioBackend.h"

class AudioPlayer {
public:
  explicit AudioPlayer(AudioBackend &backend);
  bool begin();
  bool playUrl(const String &url);
  void pause();
  void resume();
  void stop();
  void setVolume(int volume);
  bool isPlaying();
  bool isBuffering();
  void update();
  String getError();

private:
  AudioBackend &backend;
};

