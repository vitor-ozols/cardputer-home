#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>
#include <vector>
#include "Models.h"

class ApiClient {
public:
  void begin(const String &baseUrl);
  bool getStatus(String &message);
  bool getSystemInfo(String &message);
  bool getPlaylists(std::vector<Playlist> &items, String &error);
  bool getPlaylistSongs(const String &id, std::vector<Song> &items, String &error);
  String getStreamUrl(const String &songId, int bitrate);
  bool getAirflowDags(std::vector<DagSummary> &items, String &error);
  bool getDockerContainers(std::vector<DockerContainerSummary> &items, String &error);
  bool getCodexProjects(std::vector<CodexProject> &items, String &error);
  bool askCodex(const String &projectId, const String &question, String &answer, bool &truncated, String &error);

private:
  String baseUrl;
  bool getJson(const String &path, JsonDocument &doc, String &error);
  bool postJson(const String &path, const String &body, JsonDocument &doc, String &error);
};
