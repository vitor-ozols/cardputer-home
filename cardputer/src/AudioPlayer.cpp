#include "AudioPlayer.h"

AudioPlayer::AudioPlayer(AudioBackend &backend) : backend(backend) {}
bool AudioPlayer::begin() { return backend.begin(); }
bool AudioPlayer::playUrl(const String &url) { return backend.playUrl(url); }
void AudioPlayer::pause() { backend.pause(); }
void AudioPlayer::resume() { backend.resume(); }
void AudioPlayer::stop() { backend.stop(); }
void AudioPlayer::setVolume(int volume) { backend.setVolume(volume); }
bool AudioPlayer::isPlaying() { return backend.isPlaying(); }
bool AudioPlayer::isBuffering() { return backend.isBuffering(); }
void AudioPlayer::update() { backend.update(); }
String AudioPlayer::getError() { return backend.getError(); }

