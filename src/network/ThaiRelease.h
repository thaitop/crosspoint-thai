#pragma once

#include <cstring>

// Thai release number N: release tags are "th-<N>", firmware versions end in
// "<x.y.z>-th<N>" (see [crosspoint] thai_release in platformio.ini).
namespace thai_release {

namespace detail {
// Digits at s, up to the end or a non-digit; -1 when there are none.
inline int digits(const char* s, const char** end) {
  int n = 0;
  const char* p = s;
  while (*p >= '0' && *p <= '9' && n < 100000) n = n * 10 + (*p++ - '0');
  *end = p;
  return p == s ? -1 : n;
}
}  // namespace detail

// "th-<N>" exactly; anything else (date tags, upstream tags) is -1.
inline int fromTag(const char* tag) {
  if (!tag || strncmp(tag, "th-", 3) != 0) return -1;
  const char* end = nullptr;
  const int n = detail::digits(tag + 3, &end);
  return *end == '\0' ? n : -1;
}

// N after the first "-th" in a firmware version; -1 when absent.
inline int fromVersion(const char* version) {
  const char* th = version ? strstr(version, "-th") : nullptr;
  if (!th) return -1;
  const char* end = nullptr;
  return detail::digits(th + 3, &end);
}

// True when latestTag is a later Thai release than the running firmware. An RC
// build of the same N is older than the release.
inline bool isNewer(const char* latestTag, const char* currentVersion) {
  const int latest = fromTag(latestTag);
  const int current = fromVersion(currentVersion);
  if (latest < 0 || current < 0) return false;
  if (latest != current) return latest > current;
  return strstr(currentVersion, "-rc") != nullptr;
}

}  // namespace thai_release
