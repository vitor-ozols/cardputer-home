#include <Arduino.h>
#include <M5Cardputer.h>
#include <WiFi.h>

#include "ApiClient.h"
#include "AppState.h"
#include "AudioBackendEsp8266Audio.h"
#include "AudioPlayer.h"
#include "KeyboardHandler.h"
#include "UiRenderer.h"
#include "config.h"

static AppState state;
static UiRenderer ui;
static KeyboardHandler keyboard;
static ApiClient api;
static AudioBackendEsp8266Audio audioBackend;
static AudioPlayer audio(audioBackend);

static std::vector<MenuItem> homeItems = {
  {"Musica"},
  {"Airflow"},
  {"Docker"},
  {"Codex"},
  {"Sistema"},
  {"Config"},
};

static std::vector<MenuItem> musicItems = {
  {"Playlists"},
  {"Buscar"},
  {"Tocando agora"},
  {"Status Navidrome"},
};

static void draw();
static void handleKey(const KeyEvent &event);
static void connectWifi();
static void refreshCurrent();
static void moveSelection(int delta, int count);
static void updateDeviceStatus();
static String homeFooterText();
static String batteryText();

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("Boot: serial ready");

  auto cfg = M5.config();
  Serial.println("Boot: M5Cardputer.begin");
  M5Cardputer.begin(cfg, true);
  Serial.println("Boot: M5Cardputer ready");

  Serial.printf("Flash size: %u\n", ESP.getFlashChipSize());
  Serial.printf("Free heap: %u\n", ESP.getFreeHeap());
  Serial.printf("PSRAM size: %u\n", ESP.getPsramSize());
  Serial.printf("Free PSRAM: %u\n", ESP.getFreePsram());

  ui.begin();
  keyboard.begin();
  api.begin(RPI_API_BASE_URL);
  audio.begin();
  audio.setVolume(state.volume);

  state.screen = Screen::Boot;
  draw();
  connectWifi();
  updateDeviceStatus();

  String message;
  state.apiOk = api.getStatus(message);
  state.apiStatusMessage = message;
  if (!state.apiOk) {
    state.errorMessage = message;
  }
  state.go(Screen::Home);
}

void loop() {
  M5Cardputer.update();
  audio.update();

  KeyEvent event = keyboard.update();
  if (event.action != KeyAction::None) {
    handleKey(event);
    draw();
  }

  static uint32_t lastDraw = 0;
  static uint32_t lastStatus = 0;
  if (millis() - lastStatus > 2000) {
    lastStatus = millis();
    updateDeviceStatus();
  }
  if (millis() - lastDraw > 500) {
    lastDraw = millis();
    draw();
  }
}

static void connectWifi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  uint32_t started = millis();
  uint32_t lastBootDraw = 0;
  while (WiFi.status() != WL_CONNECTED && millis() - started < 15000) {
    if (millis() - lastBootDraw > 1000) {
      lastBootDraw = millis();
      ui.clear();
      ui.drawTopBar("Cardputer Control");
      ui.drawCard("Boot", {"Conectando Wi-Fi", WIFI_SSID, "Heap: " + String(ESP.getFreeHeap()), "PSRAM: " + String(ESP.getPsramSize())});
      ui.drawFooter("Aguarde");
      ui.push();
    }
    delay(50);
  }
  updateDeviceStatus();
}

static void handleKey(const KeyEvent &event) {
  if (event.action == KeyAction::Back) {
    if (state.screen == Screen::Home) return;
    state.go(Screen::Home);
    return;
  }
  if (event.action == KeyAction::Refresh) {
    if (WiFi.status() != WL_CONNECTED) {
      connectWifi();
      updateDeviceStatus();
    }
    refreshCurrent();
    return;
  }

  int count = 0;
  if (state.screen == Screen::Home) count = homeItems.size();
  if (state.screen == Screen::Music) count = musicItems.size();
  if (state.screen == Screen::Playlists) count = state.playlists.size();
  if (state.screen == Screen::Songs) count = state.songs.size();
  if (state.screen == Screen::AirflowDags) count = state.dags.size();
  if (state.screen == Screen::DockerContainers) count = state.containers.size();

  if (event.action == KeyAction::Up) moveSelection(-1, count);
  if (event.action == KeyAction::Down) moveSelection(1, count);

  if (event.action == KeyAction::VolumeUp) {
    state.volume = min(100, state.volume + 5);
    audio.setVolume(state.volume);
  }
  if (event.action == KeyAction::VolumeDown) {
    state.volume = max(0, state.volume - 5);
    audio.setVolume(state.volume);
  }
  if (event.action == KeyAction::Space) {
    if (audio.isPlaying()) audio.pause();
    else audio.resume();
  }

  if (event.action == KeyAction::Enter) {
    String error;
    if (state.screen == Screen::Home) {
      if (state.selected == 0) state.go(Screen::Music);
      else if (state.selected == 1) { state.go(Screen::AirflowDags); refreshCurrent(); }
      else if (state.selected == 2) { state.go(Screen::DockerContainers); refreshCurrent(); }
      else if (state.selected == 3) { state.go(Screen::Codex); refreshCurrent(); }
      else if (state.selected == 4) state.go(Screen::System);
      else if (state.selected == 5) state.go(Screen::Config);
    } else if (state.screen == Screen::Music) {
      if (state.selected == 0) { state.go(Screen::Playlists); refreshCurrent(); }
      if (state.selected == 2) state.go(Screen::NowPlaying);
    } else if (state.screen == Screen::Playlists && state.selected < (int)state.playlists.size()) {
      String id = state.playlists[state.selected].id;
      if (api.getPlaylistSongs(id, state.songs, error)) state.go(Screen::Songs);
      else { state.errorMessage = error; state.go(Screen::Error); }
    } else if (state.screen == Screen::Songs && state.selected < (int)state.songs.size()) {
      state.currentSong = state.songs[state.selected];
      String url = api.getStreamUrl(state.currentSong.id, state.bitrate);
      if (!audio.playUrl(url)) {
        url = api.getStreamUrl(state.currentSong.id, FALLBACK_BITRATE);
        audio.playUrl(url);
      }
      state.go(Screen::NowPlaying);
    }
  }
}

static void refreshCurrent() {
  updateDeviceStatus();
  String error;
  if (state.screen == Screen::Playlists) {
    if (!api.getPlaylists(state.playlists, error)) { state.errorMessage = error; state.go(Screen::Error); }
  } else if (state.screen == Screen::AirflowDags) {
    if (!api.getAirflowDags(state.dags, error)) { state.errorMessage = error; state.go(Screen::Error); }
  } else if (state.screen == Screen::DockerContainers) {
    if (!api.getDockerContainers(state.containers, error)) { state.errorMessage = error; state.go(Screen::Error); }
  } else if (state.screen == Screen::Codex) {
    if (!api.getCodexProjects(state.codexProjects, error)) { state.errorMessage = error; state.go(Screen::Error); }
  }
}

static void updateDeviceStatus() {
  state.wifiConnected = WiFi.status() == WL_CONNECTED;
  state.wifiSsid = state.wifiConnected ? WiFi.SSID() : WIFI_SSID;
  state.wifiRssi = state.wifiConnected ? WiFi.RSSI() : 0;
  state.ip = state.wifiConnected ? WiFi.localIP().toString() : "sem IP";
  state.batteryLevel = M5.Power.getBatteryLevel();
  state.batteryVoltageMv = M5.Power.getBatteryVoltage();
  state.batteryCharging = M5.Power.isCharging() == m5::Power_Class::is_charging_t::is_charging;
}

static String batteryText() {
  String level = state.batteryLevel >= 0 ? String(state.batteryLevel) + "%" : "?%";
  String voltage = state.batteryVoltageMv > 0 ? String(state.batteryVoltageMv / 1000.0f, 2) + "V" : "?V";
  return String("Bat ") + level + " " + voltage + (state.batteryCharging ? " +" : "");
}

static String homeFooterText() {
  String wifi = state.wifiConnected ? "WiFi OK" : "WiFi OFF";
  String api = state.apiOk ? "API OK" : "API OFF";
  return wifi + "  " + api + "  " + batteryText();
}

static void moveSelection(int delta, int count) {
  if (count <= 0) return;
  state.selected += delta;
  if (state.selected < 0) state.selected = count - 1;
  if (state.selected >= count) state.selected = 0;
}

static std::vector<String> playlistLines() {
  std::vector<String> lines;
  for (auto &item : state.playlists) lines.push_back(item.name + " (" + String(item.songCount) + ")");
  return lines;
}

static std::vector<String> songLines() {
  std::vector<String> lines;
  for (auto &item : state.songs) lines.push_back(item.title + " - " + item.artist);
  return lines;
}

static void draw() {
  ui.clear();
  switch (state.screen) {
    case Screen::Boot:
      ui.drawTopBar("Cardputer Control");
      ui.drawCard("Boot", {"Wi-Fi/API", "Rede: " + String(WIFI_SSID), "Heap: " + String(ESP.getFreeHeap()), "PSRAM: " + String(ESP.getPsramSize()), batteryText()});
      ui.drawFooter("Inicializando");
      break;
    case Screen::Home:
      ui.drawTopBar("Home");
      ui.drawMenu(homeItems, state.selected);
      ui.drawFooter(homeFooterText());
      break;
    case Screen::Music:
      ui.drawTopBar("Musica");
      ui.drawMenu(musicItems, state.selected);
      ui.drawFooter("ENTER abre  BACK volta");
      break;
    case Screen::Playlists:
      ui.drawTopBar("Playlists");
      ui.drawList(playlistLines(), state.selected, 0);
      ui.drawFooter("ENTER musicas  R refresh");
      break;
    case Screen::Songs:
      ui.drawTopBar("Musicas");
      ui.drawList(songLines(), state.selected, 0);
      ui.drawFooter("ENTER toca  SPACE pausa");
      break;
    case Screen::NowPlaying:
      ui.drawTopBar("Now Playing");
      ui.drawNowPlaying(state.currentSong, audio.isPlaying() ? "Playing" : "Paused", state.volume, state.bitrate);
      ui.drawFooter("+/- volume  SPACE pausa");
      break;
    case Screen::AirflowDags:
      ui.drawTopBar("Airflow DAGs");
      ui.drawAirflowDagList(state.dags, state.selected);
      ui.drawFooter("R refresh  BACK volta");
      break;
    case Screen::DockerContainers:
      ui.drawTopBar("Docker");
      ui.drawDockerContainerList(state.containers, state.selected);
      ui.drawFooter("R refresh  BACK volta");
      break;
    case Screen::Codex:
      ui.drawTopBar("Codex");
      ui.drawCard("Projetos", {state.codexProjects.empty() ? "Nenhum projeto" : state.codexProjects[0].name, "Ask MVP via API pronto"});
      ui.drawFooter("BACK volta");
      break;
    case Screen::System: {
      String message;
      api.getSystemInfo(message);
      ui.drawTopBar("Sistema");
      ui.drawCard("Status", {
        String("WiFi: ") + (state.wifiConnected ? "conectado" : "desconectado"),
        "SSID: " + state.wifiSsid,
        "IP: " + state.ip,
        "RSSI: " + String(state.wifiRssi),
        batteryText(),
        state.wifiConnected ? message : state.apiStatusMessage
      });
      ui.drawFooter("BACK volta");
      break;
    }
    case Screen::Config:
      ui.drawTopBar("Config");
      ui.drawCard("Audio", {
        "Volume: " + String(state.volume),
        "Bitrate: " + String(state.bitrate),
        "Fallback: " + String(FALLBACK_BITRATE),
        "R refresh WiFi/API",
        batteryText()
      });
      ui.drawFooter("+/- volume  R reconecta");
      break;
    case Screen::Error:
      ui.drawTopBar("Erro");
      ui.drawError(state.errorMessage);
      ui.drawFooter("BACK home  R tenta");
      break;
    default:
      ui.drawTopBar("MVP");
      ui.drawFooter("BACK volta");
      break;
  }
  ui.push();
}
