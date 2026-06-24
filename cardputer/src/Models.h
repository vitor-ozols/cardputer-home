#pragma once

#include <Arduino.h>
#include <vector>

struct MenuItem {
  String label;
};

struct Playlist {
  String id;
  String name;
  int songCount = 0;
};

struct Song {
  String id;
  String title;
  String artist;
  String album;
  int duration = 0;
};

struct DagSummary {
  String dagId;
  bool isPaused = false;
  String lastRunState;
  String nextRunDate;
};

struct DockerContainerSummary {
  String id;
  String name;
  String image;
  String status;
  String ports;
};

struct CodexProject {
  String id;
  String name;
  bool readOnly = true;
};

