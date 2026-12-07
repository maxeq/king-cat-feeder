#pragma once
#include <stdarg.h>
#include <stdio.h>

// A few log lines produced by one logic step. Fixed size, no heap.
// Each line has a level, so the board counts warnings and errors in /health (core/log.h).
struct Messages {
  enum Level : unsigned char { Info, Warn, Error };
  static const int MAX = 8, LEN = 112;
  char line[MAX][LEN] = {};
  Level level[MAX] = {};
  int count = 0;

  void add(const char* fmt, ...) __attribute__((format(printf, 2, 3))) {
    va_list ap;  // NOLINT(cppcoreguidelines-init-variables): va_start sets it
    va_start(ap, fmt);
    put(Info, fmt, ap);
    va_end(ap);
  }
  void warn(const char* fmt, ...) __attribute__((format(printf, 2, 3))) {  // degraded, still working
    va_list ap;  // NOLINT(cppcoreguidelines-init-variables): va_start sets it
    va_start(ap, fmt);
    put(Warn, fmt, ap);
    va_end(ap);
  }
  void error(const char* fmt, ...) __attribute__((format(printf, 2, 3))) {  // something failed
    va_list ap;  // NOLINT(cppcoreguidelines-init-variables): va_start sets it
    va_start(ap, fmt);
    put(Error, fmt, ap);
    va_end(ap);
  }
  void append(const Messages& other) {
    for (int i = 0; i < other.count && count < MAX; i++) {
      snprintf(line[count], LEN, "%s", other.line[i]);
      level[count++] = other.level[i];
    }
  }

 private:
  void put(Level lv, const char* fmt, va_list ap) {
    if (count >= MAX) return;
    vsnprintf(line[count], LEN, fmt, ap);
    level[count++] = lv;
  }
};
