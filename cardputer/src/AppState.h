#pragma once

#include "config.h"
#include "Models.h"

enum class Screen {
  Boot,
  Home,
  Music,
  Playlists,
  Songs,
  NowPlaying,
  Airflow,
  AirflowDags,
  Docker,
  DockerContainers,
  Codex,
  CodexAsk,
  CodexAnswer,
  System,
  Config,
  Error
};

struct AppState {
  Screen screen = Screen::Boot;
  Screen previousScreen = Screen::Home;
  int selected = 0;
  int scroll = 0;
  int volume = DEFAULT_VOLUME;
  int bitrate = DEFAULT_BITRATE;
  bool wifiConnected = false;
  bool apiOk = false;
  String ip;
  String wifiSsid;
  int wifiRssi = 0;
  int batteryLevel = -1;
  int batteryVoltageMv = 0;
  bool batteryCharging = false;
  String apiStatusMessage;
  String errorMessage;
  String inputText;
  String codexAnswer;
  bool codexTruncated = false;
  Song currentSong;
  std::vector<Playlist> playlists;
  std::vector<Song> songs;
  std::vector<DagSummary> dags;
  std::vector<DockerContainerSummary> containers;
  std::vector<CodexProject> codexProjects;

  void go(Screen next) {
    previousScreen = screen;
    screen = next;
    selected = 0;
    scroll = 0;
  }

  void back() {
    screen = previousScreen;
    selected = 0;
    scroll = 0;
  }
};
