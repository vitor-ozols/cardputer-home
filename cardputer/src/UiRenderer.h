#pragma once

#include <M5GFX.h>
#include <vector>
#include "Models.h"

class UiRenderer {
public:
  void begin();
  void clear();
  void drawTopBar(const String &title);
  void drawFooter(const String &text);
  void drawMenu(const std::vector<MenuItem> &items, int selectedIndex);
  void drawList(const std::vector<String> &items, int selectedIndex, int startIndex);
  void drawStatusBadge(const String &text, const String &state, int x, int y);
  void drawCard(const String &title, const std::vector<String> &lines);
  void drawProgressBar(int x, int y, int w, int h, int percent);
  void drawNowPlaying(const Song &song, const String &state, int volume, int bitrate);
  void drawAirflowDagList(const std::vector<DagSummary> &dags, int selectedIndex);
  void drawDockerContainerList(const std::vector<DockerContainerSummary> &containers, int selectedIndex);
  void drawCodexAnswer(const String &answer, bool truncated);
  void drawError(const String &message);
  void drawLoading(const String &message);
  void push();

private:
  M5Canvas canvas;
  String shortText(const String &text, int maxChars);
};

