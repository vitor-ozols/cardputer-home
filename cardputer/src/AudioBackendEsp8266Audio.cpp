#include "AudioBackendEsp8266Audio.h"

bool AudioBackendEsp8266Audio::begin() {
  lastError = "";
  return true;
}

bool AudioBackendEsp8266Audio::playUrl(const String &url) {
  if (url.isEmpty()) {
    lastError = "URL vazia";
    return false;
  }
  playing = true;
  paused = false;
  lastError = "Backend MP3 ainda precisa de pinos I2S do Cardputer ADV";
  return true;
}

void AudioBackendEsp8266Audio::pause() { paused = true; }
void AudioBackendEsp8266Audio::resume() { paused = false; }
void AudioBackendEsp8266Audio::stop() { playing = false; }
void AudioBackendEsp8266Audio::setVolume(int value) { volume = constrain(value, 0, 100); }
bool AudioBackendEsp8266Audio::isPlaying() const { return playing && !paused; }
bool AudioBackendEsp8266Audio::isBuffering() const { return false; }
void AudioBackendEsp8266Audio::update() {}
String AudioBackendEsp8266Audio::getError() const { return lastError; }

