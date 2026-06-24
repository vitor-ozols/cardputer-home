#pragma once

#include <Arduino.h>

String ellipsize(const String &value, size_t limit);
String joinUrl(const String &base, const String &path);

