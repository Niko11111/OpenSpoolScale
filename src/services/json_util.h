#pragma once
// ============================================================
//  json_util.h - small questions to an ArduinoJson document
// ============================================================

#include <ArduinoJson.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

// Whether an object carries the key at all, a null value included. This is
// what containsKey() answered; obj[key].isNull() also says "absent" for a key
// that is present and null, and where a server's version is told by which
// fields it sends, the key's presence is the whole question.
inline bool jsonHasKey(JsonObjectConst obj, const char* key) {
  for (JsonPairConst kv : obj)
    if (strcmp(kv.key().c_str(), key) == 0) return true;
  return false;
}

// A number as a whole value, rounded, whether the server wrote it as an
// integer, a float or a number in a string; `absent` for a missing key, null
// or anything not a number. `v | absent` alone hands back `absent` for 42.0, because a float
// is not an int to ArduinoJson. Beyond a billion either way is a broken
// value, and lround() past a long's range is undefined.
#define JSON_LONG_LIMIT 1e9

inline long jsonLongOr(JsonVariantConst v, long absent) {
  double d = 0;
  if (v.is<float>()) {
    d = v.as<double>();
  } else if (v.is<const char*>()) {
    // A number sent as text ("42"), which as<int>() used to read: a driver
    // that passes the printer's fields through as strings keeps working.
    const char* txt = v.as<const char*>();
    char* end = nullptr;
    d = strtod(txt, &end);
    if (end == txt || *end != '\0') return absent;
  } else {
    return absent;
  }
  if (!(d > -JSON_LONG_LIMIT && d < JSON_LONG_LIMIT)) return absent;
  return lround(d);
}
