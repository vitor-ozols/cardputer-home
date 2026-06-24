#include "UiRenderer.h"
#include "Utils.h"
#include <M5Cardputer.h>

static constexpr int W = 240;
static constexpr int H = 135;

void UiRenderer::begin() {
  M5Cardputer.Display.setRotation(1);
  M5Cardputer.Display.setTextFont(1);
  M5Cardputer.Display.setTextSize(1);
}

void UiRenderer::clear() {
  M5Cardputer.Display.fillScreen(TFT_BLACK);
}

void UiRenderer::drawTopBar(const String &title) {
  M5Cardputer.Display.fillRect(0, 0, W, 16, TFT_DARKGREY);
  M5Cardputer.Display.setTextColor(TFT_WHITE, TFT_DARKGREY);
  M5Cardputer.Display.setCursor(4, 4);
  M5Cardputer.Display.print(shortText(title, 30));
}

void UiRenderer::drawFooter(const String &text) {
  M5Cardputer.Display.fillRect(0, H - 14, W, 14, TFT_DARKGREY);
  M5Cardputer.Display.setTextColor(TFT_LIGHTGREY, TFT_DARKGREY);
  M5Cardputer.Display.setCursor(4, H - 11);
  M5Cardputer.Display.print(shortText(text, 38));
}

void UiRenderer::drawMenu(const std::vector<MenuItem> &items, int selectedIndex) {
  for (int i = 0; i < (int)items.size() && i < 8; ++i) {
    int y = 22 + i * 13;
    uint16_t bg = i == selectedIndex ? TFT_NAVY : TFT_BLACK;
    M5Cardputer.Display.fillRect(4, y - 2, W - 8, 12, bg);
    M5Cardputer.Display.setTextColor(i == selectedIndex ? TFT_WHITE : TFT_LIGHTGREY, bg);
    M5Cardputer.Display.setCursor(8, y);
    M5Cardputer.Display.printf("%c %s", i == selectedIndex ? '>' : ' ', shortText(items[i].label, 28).c_str());
  }
}

void UiRenderer::drawList(const std::vector<String> &items, int selectedIndex, int startIndex) {
  for (int row = 0; row < 7 && startIndex + row < (int)items.size(); ++row) {
    int idx = startIndex + row;
    int y = 22 + row * 13;
    uint16_t bg = idx == selectedIndex ? TFT_NAVY : TFT_BLACK;
    M5Cardputer.Display.fillRect(4, y - 2, W - 8, 12, bg);
    M5Cardputer.Display.setTextColor(idx == selectedIndex ? TFT_WHITE : TFT_LIGHTGREY, bg);
    M5Cardputer.Display.setCursor(8, y);
    M5Cardputer.Display.printf("%c %s", idx == selectedIndex ? '>' : ' ', shortText(items[idx], 31).c_str());
  }
}

void UiRenderer::drawStatusBadge(const String &text, const String &state, int x, int y) {
  uint16_t color = TFT_DARKGREY;
  if (state == "OK" || state == "RUN" || state == "success") color = TFT_DARKGREEN;
  if (state == "FAIL" || state == "failed" || state == "STOP") color = TFT_RED;
  if (state == "PAUSE" || state == "paused") color = TFT_ORANGE;
  M5Cardputer.Display.fillRoundRect(x, y, 42, 11, 2, color);
  M5Cardputer.Display.setTextColor(TFT_WHITE, color);
  M5Cardputer.Display.setCursor(x + 3, y + 2);
  M5Cardputer.Display.print(shortText(text, 6));
}

void UiRenderer::drawCard(const String &title, const std::vector<String> &lines) {
  M5Cardputer.Display.drawRoundRect(4, 21, W - 8, 94, 3, TFT_DARKGREY);
  M5Cardputer.Display.setTextColor(TFT_CYAN, TFT_BLACK);
  M5Cardputer.Display.setCursor(10, 26);
  M5Cardputer.Display.print(shortText(title, 28));
  M5Cardputer.Display.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
  for (int i = 0; i < (int)lines.size() && i < 6; ++i) {
    M5Cardputer.Display.setCursor(10, 42 + i * 11);
    M5Cardputer.Display.print(shortText(lines[i], 34));
  }
}

void UiRenderer::drawProgressBar(int x, int y, int w, int h, int percent) {
  percent = constrain(percent, 0, 100);
  M5Cardputer.Display.drawRect(x, y, w, h, TFT_DARKGREY);
  M5Cardputer.Display.fillRect(x + 1, y + 1, (w - 2) * percent / 100, h - 2, TFT_CYAN);
}

void UiRenderer::drawNowPlaying(const Song &song, const String &state, int volume, int bitrate) {
  drawCard("Tocando agora", {song.title, song.artist, "Estado: " + state, "Bitrate: " + String(bitrate) + " kbps", "Volume: " + String(volume)});
  drawProgressBar(10, 100, 220, 7, 25);
}

void UiRenderer::drawAirflowDagList(const std::vector<DagSummary> &dags, int selectedIndex) {
  for (int i = 0; i < (int)dags.size() && i < 7; ++i) {
    int y = 22 + i * 13;
    uint16_t bg = i == selectedIndex ? TFT_NAVY : TFT_BLACK;
    M5Cardputer.Display.fillRect(4, y - 2, W - 8, 12, bg);
    M5Cardputer.Display.setTextColor(i == selectedIndex ? TFT_WHITE : TFT_LIGHTGREY, bg);
    M5Cardputer.Display.setCursor(8, y);
    M5Cardputer.Display.printf("%c %-22s", i == selectedIndex ? '>' : ' ', shortText(dags[i].dagId, 22).c_str());
    drawStatusBadge(dags[i].isPaused ? "PAUSE" : "OK", dags[i].isPaused ? "PAUSE" : "OK", 194, y - 2);
  }
}

void UiRenderer::drawDockerContainerList(const std::vector<DockerContainerSummary> &containers, int selectedIndex) {
  for (int i = 0; i < (int)containers.size() && i < 7; ++i) {
    int y = 22 + i * 13;
    uint16_t bg = i == selectedIndex ? TFT_NAVY : TFT_BLACK;
    M5Cardputer.Display.fillRect(4, y - 2, W - 8, 12, bg);
    M5Cardputer.Display.setTextColor(i == selectedIndex ? TFT_WHITE : TFT_LIGHTGREY, bg);
    M5Cardputer.Display.setCursor(8, y);
    M5Cardputer.Display.printf("%c %-20s", i == selectedIndex ? '>' : ' ', shortText(containers[i].name, 20).c_str());
    drawStatusBadge(containers[i].status == "running" ? "RUN" : "STOP", containers[i].status == "running" ? "RUN" : "STOP", 194, y - 2);
  }
}

void UiRenderer::drawCodexAnswer(const String &answer, bool truncated) {
  drawCard("Codex", {answer.substring(0, 34), answer.substring(34, 68), answer.substring(68, 102), truncated ? "Truncado: sim" : "Truncado: nao"});
}

void UiRenderer::drawError(const String &message) {
  drawCard("Erro", {message});
}

void UiRenderer::drawLoading(const String &message) {
  drawCard("Carregando", {message});
}

void UiRenderer::push() {
}

String UiRenderer::shortText(const String &text, int maxChars) {
  return ellipsize(text, maxChars);
}
