#include "Utils.h"

String ellipsize(const String &value, size_t limit) {
  if (value.length() <= limit) {
    return value;
  }
  if (limit <= 3) {
    return value.substring(0, limit);
  }
  return value.substring(0, limit - 3) + "...";
}

String joinUrl(const String &base, const String &path) {
  if (base.endsWith("/") && path.startsWith("/")) {
    return base.substring(0, base.length() - 1) + path;
  }
  if (!base.endsWith("/") && !path.startsWith("/")) {
    return base + "/" + path;
  }
  return base + path;
}

