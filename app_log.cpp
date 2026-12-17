// ====================================================================
//  app_log.cpp  -  יומן אירועים (שכבת אפליקציה)
//
//  חוצץ טבעתי של 16 רשומות: כשהוא מתמלא, הרשומה הישנה נדרסת.
//  כל רשומה: שעה, סוג אירוע, דגלים (אושר / הייתה הסלמה / איזו תשובה).
//  מכאן מגיע 'MISSED' ודפדוף היומן במקש Menu.
// ====================================================================

#include "app_log.h"
#include "app_clock.h"
#include "app_events.h"
#include "config.h"

struct LogEntry { uint32_t t; uint8_t type; uint8_t flags; };   // 6 בתים

static LogEntry s_log[LOG_SIZE];
static uint8_t  s_head = 0, s_count = 0;

// מוסיף רשומה: שעה נוכחית, סוג אירוע ודגלים. דורס את הישנה ביותר כשמלא.
void log_add(uint8_t type, uint8_t flags) {
  s_log[s_head].t = clock_now();
  s_log[s_head].type = type;
  s_log[s_head].flags = flags;
  s_head = (s_head + 1) % LOG_SIZE;
  if (s_count < LOG_SIZE) s_count++;
}

// מדפיס את כל היומן ב-UART, מהחדש לישן.
void log_print() {
  Serial.print(F("LOG,count="));
  Serial.println(s_count);
  uint8_t idx = (s_head + LOG_SIZE - s_count) % LOG_SIZE;   // הישן ביותר
  char tb[9];
  for (uint8_t i = 0; i < s_count; i++) {
    const LogEntry &e = s_log[idx];
    clock_format(tb, e.t);
    Serial.print(F("LOG,"));      Serial.print(tb);
    Serial.print(',');            Serial.print(events_name(e.type));
    Serial.print(F(",esc="));     Serial.print((e.flags & LOGF_ESCALATED) ? 1 : 0);
    Serial.print(F(",reply="));   Serial.println(reply_name((e.flags >> 4) & 7));
    idx = (idx + 1) % LOG_SIZE;
  }
}

uint8_t log_count() { return s_count; }

// מחזיר רשומה מספר i (0 = החדשה ביותר) - בשביל הדפדוף על המסך.
bool log_get(uint8_t i, uint32_t *t, uint8_t *type, uint8_t *flags) {
  if (i >= s_count) return false;
  uint8_t idx = (s_head + LOG_SIZE - 1 - i) % LOG_SIZE;
  *t = s_log[idx].t;
  *type = s_log[idx].type;
  *flags = s_log[idx].flags;
  return true;
}
