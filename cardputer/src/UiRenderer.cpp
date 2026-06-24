#include "UiRenderer.h"
#include "Utils.h"
#include <M5Cardputer.h>

static constexpr int W = 240;
static constexpr int H = 135;

void UiRenderer::begin() {
  canvas.createSprite(W, H);
  canvas.setTextFont(1);
  canvas.setTextSize(1);
}

void UiRenderer::clear() {
  canvas.fillSprite(TFT_BLACK);
}

void UiRenderer::drawTopBar(const String &title) {
  canvas.fillRect(0, 0, W, 16, TFT_DARKGREY);
  canvas.setTextColor(TFT_WHITE, TFT_DARKGREY);
  canvas.setCursor(4, 4);
  canvas.print(shortText(title, 30));
}

void UiRenderer::drawFooter(const String &text) {
  canvas.fillRect(0, H - 14, W, 14, TFT_DARKGREY);
  canvas.setTextColor(TFT_LIGHTGREY, TFT_DARKGREY);
  canvas.setCursor(4, H - 11);
  canvas.print(shortText(text, 38));
}

void UiRenderer::drawMenu(const std::vector<MenuItem> &items, int selectedIndex) {
  for (int i = 0; i < (int)items.size() && i < 8; ++i) {
    int y = 22 + i * 13;
    uint16_t bg = i == selectedIndex ? TFT_NAVY : TFT_BLACK;
    canvas.fillRect(4, y - 2, W - 8, 12, bg);
    canvas.setTextColor(i == selectedIndex ? TFT_WHITE : TFT_LIGHTGREY, bg);
    canvas.setCursor(8, y);
    canvas.printf("%c %s", i == selectedIndex ? '>' : ' ', shortText(items[i].label, 28).c_str());
  }
}

void UiRenderer::drawList(const std::vector<String> &items, int selectedIndex, int startIndex) {
  for (int row = 0; row < 7 && startIndex + row < (int)items.size(); ++row) {
    int idx = startIndex + row;
    int y = 22 + row * 13;
    uint16_t bg = idx == selectedIndex ? TFT_NAVY : TFT_BLACK;
    canvas.fillRect(4, y - 2, W - 8, 12, bg);
    canvas.setTextColor(idx == selectedIndex ? TFT_WHITE : TFT_LIGHTGREY, bg);
    canvas.setCursor(8, y);
    canvas.printf("%c %s", idx == selectedIndex ? '>' : ' ', shortText(items[idx], 31).c_str());
  }
}

void UiRenderer::drawStatusBadge(const String &text, const String &state, int x, int y) {
  uint16_t color = TFT_DARKGREY;
  if (state == "OK" || state == "RUN" || state == "success") color = TFT_DARKGREEN;
  if (state == "FAIL" || state == "failed" || state == "STOP") color = TFT_RED;
  if (state == "PAUSE" || state == "paused") color = TFT_ORANGE;
  canvas.fillRoundRect(x, y, 42, 11, 2, color);
  canvas.setTextColor(TFT_WHITE, color);
  canvas.setCursor(x + 3, y + 2);
  canvas.print(shortText(text, 6));
}

void UiRenderer::drawCard(const String &title, const std::vector<String> &lines) {
  canvas.drawRoundRect(4, 21, W - 8, 94, 3, TFT_DARKGREY);
  canvas.setTextColor(TFT_CYAN, TFT_BLACK);
  canvas.setCursor(10, 26);
  canvas.print(shortText(title, 28));
  canvas.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
  for (int i = 0; i < (int)lines.size() && i < 6; ++i) {
    canvas.setCursor(10, 42 + i * 11);
    canvas.print(shortText(lines[i], 34));
  }
}

void UiRenderer::drawProgressBar(int x, int y, int w, int h, int percent) {
  percent = constrain(percent, 0, 100);
  canvas.drawRect(x, y, w, h, TFT_DARKGREY);
  canvas.fillRect(x + 1, y + 1, (w - 2) * percent / 100, h - 2, TFT_CYAN);
}

void UiRenderer::drawNowPlaying(const Song &song, const String &state, int volume, int bitrate) {
  drawCard("Tocando agora", {song.title, song.artist, "Estado: " + state, "Bitrate: " + String(bitrate) + " kbps", "Volume: " + String(volume)});
  drawProgressBar(10, 100, 220, 7, 25);
}

void UiRenderer::drawAirflowDagList(const std::vector<DagSummary> &dags, int selectedIndex) {
  for (int i = 0; i < (int)dags.size() && i < 7; ++i) {
    int y = 22 + i * 13;
    uint16_t bg = i == selectedIndex ? TFT_NAVY : TFT_BLACK;
    canvas.fillRect(4, y - 2, W - 8, 12, bg);
    canvas.setTextColor(i == selectedIndex ? TFT_WHITE : TFT_LIGHTGREY, bg);
    canvas.setCursor(8, y);
    canvas.printf("%c %-22s", i == selectedIndex ? '>' : ' ', shortText(dags[i].dagId, 22).c_str());
    drawStatusBadge(dags[i].isPaused ? "PAUSE" : "OK", dags[i].isPaused ? "PAUSE" : "OK", 194, y - 2);
  }
}

void UiRenderer::drawDockerContainerList(const std::vector<DockerContainerSummary> &containers, int selectedIndex) {
  for (int i = 0; i < (int)containers.size() && i < 7; ++i) {
    int y = 22 + i * 13;
    uint16_t bg = i == selectedIndex ? TFT_NAVY : TFT_BLACK;
    canvas.fillRect(4, y - 2, W - 8, 12, bg);
    canvas.setTextColor(i == selectedIndex ? TFT_WHITE : TFT_LIGHTGREY, bg);
    canvas.setCursor(8, y);
    canvas.printf("%c %-20s", i == selectedIndex ? '>' : ' ', shortText(containers[i].name, 20).c_str());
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
  canvas.pushSprite(0, 0);
}

String UiRenderer::shortText(const String &text, int maxChars) {
  return ellipsize(text, maxChars);
}

