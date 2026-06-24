#include "ApiClient.h"
#include "Utils.h"
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFi.h>

void ApiClient::begin(const String &url) {
  baseUrl = url;
}

bool ApiClient::getStatus(String &message) {
  JsonDocument doc;
  String error;
  if (!getJson("/api/status", doc, error)) {
    message = error;
    return false;
  }
  bool ok = doc["ok"] | false;
  message = ok ? "API online" : "API offline";
  return ok;
}

bool ApiClient::getSystemInfo(String &message) {
  JsonDocument doc;
  String error;
  if (!getJson("/api/system/info", doc, error)) {
    message = error;
    return false;
  }
  message = String("IP ") + (const char *)(doc["ip"] | "?") + " RAM " + String((int)(doc["ram_percent"] | 0)) + "%";
  return true;
}

bool ApiClient::getPlaylists(std::vector<Playlist> &items, String &error) {
  JsonDocument doc;
  if (!getJson("/api/navidrome/playlists", doc, error)) return false;
  items.clear();
  for (JsonObject item : doc["items"].as<JsonArray>()) {
    Playlist playlist;
    playlist.id = String((const char *)(item["id"] | ""));
    playlist.name = String((const char *)(item["name"] | ""));
    playlist.songCount = item["song_count"] | 0;
    items.push_back(playlist);
  }
  return true;
}

bool ApiClient::getPlaylistSongs(const String &id, std::vector<Song> &items, String &error) {
  JsonDocument doc;
  if (!getJson("/api/navidrome/playlists/" + id + "/songs", doc, error)) return false;
  items.clear();
  for (JsonObject item : doc["items"].as<JsonArray>()) {
    Song song;
    song.id = String((const char *)(item["id"] | ""));
    song.title = String((const char *)(item["title"] | ""));
    song.artist = String((const char *)(item["artist"] | ""));
    song.album = String((const char *)(item["album"] | ""));
    song.duration = item["duration"] | 0;
    items.push_back(song);
  }
  return true;
}

String ApiClient::getStreamUrl(const String &songId, int bitrate) {
  return joinUrl(baseUrl, "/api/navidrome/stream/" + songId + "?bitrate=" + String(bitrate) + "&mono=true&sample_rate=22050");
}

bool ApiClient::getAirflowDags(std::vector<DagSummary> &items, String &error) {
  JsonDocument doc;
  if (!getJson("/api/airflow/dags", doc, error)) return false;
  items.clear();
  for (JsonObject item : doc["items"].as<JsonArray>()) {
    DagSummary dag;
    dag.dagId = String((const char *)(item["dag_id"] | ""));
    dag.isPaused = item["is_paused"] | false;
    dag.lastRunState = String((const char *)(item["last_run_state"] | ""));
    dag.nextRunDate = String((const char *)(item["next_run_date"] | ""));
    items.push_back(dag);
  }
  return true;
}

bool ApiClient::getDockerContainers(std::vector<DockerContainerSummary> &items, String &error) {
  JsonDocument doc;
  if (!getJson("/api/docker/containers", doc, error)) return false;
  items.clear();
  for (JsonObject item : doc["items"].as<JsonArray>()) {
    DockerContainerSummary c;
    c.id = String((const char *)(item["id"] | ""));
    c.name = String((const char *)(item["name"] | ""));
    c.image = String((const char *)(item["image"] | ""));
    c.status = String((const char *)(item["status"] | ""));
    c.ports = String((const char *)(item["ports"] | ""));
    items.push_back(c);
  }
  return true;
}

bool ApiClient::getCodexProjects(std::vector<CodexProject> &items, String &error) {
  JsonDocument doc;
  if (!getJson("/api/codex/projects", doc, error)) return false;
  items.clear();
  for (JsonObject item : doc["items"].as<JsonArray>()) {
    CodexProject project;
    project.id = String((const char *)(item["id"] | ""));
    project.name = String((const char *)(item["name"] | ""));
    project.readOnly = item["read_only"] | true;
    items.push_back(project);
  }
  return true;
}

bool ApiClient::askCodex(const String &projectId, const String &question, String &answer, bool &truncated, String &error) {
  JsonDocument doc;
  JsonDocument body;
  body["project_id"] = projectId;
  body["question"] = question;
  body["mode"] = "read_only";
  body["max_answer_chars"] = 700;
  String bodyText;
  serializeJson(body, bodyText);
  if (!postJson("/api/codex/ask", bodyText, doc, error)) return false;
  answer = String((const char *)(doc["answer"] | ""));
  truncated = doc["truncated"] | false;
  return true;
}

bool ApiClient::getJson(const String &path, JsonDocument &doc, String &error) {
  if (WiFi.status() != WL_CONNECTED) {
    error = "WiFi desconectado";
    return false;
  }
  HTTPClient http;
  http.begin(joinUrl(baseUrl, path));
  int code = http.GET();
  if (code < 200 || code >= 300) {
    error = code < 0 ? String("HTTP ") + code + " " + http.errorToString(code).c_str()
                     : "HTTP " + String(code);
    http.end();
    return false;
  }
  DeserializationError jsonError = deserializeJson(doc, http.getString());
  http.end();
  if (jsonError) {
    error = "JSON invalido";
    return false;
  }
  return true;
}

bool ApiClient::postJson(const String &path, const String &body, JsonDocument &doc, String &error) {
  if (WiFi.status() != WL_CONNECTED) {
    error = "WiFi desconectado";
    return false;
  }
  HTTPClient http;
  http.begin(joinUrl(baseUrl, path));
  http.addHeader("Content-Type", "application/json");
  int code = http.POST(body);
  if (code < 200 || code >= 300) {
    error = code < 0 ? String("HTTP ") + code + " " + http.errorToString(code).c_str()
                     : "HTTP " + String(code);
    http.end();
    return false;
  }
  DeserializationError jsonError = deserializeJson(doc, http.getString());
  http.end();
  if (jsonError) {
    error = "JSON invalido";
    return false;
  }
  return true;
}
