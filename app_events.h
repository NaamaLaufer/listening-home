// app_events.h - הממשק של app_events.cpp: רשימת הפונקציות שקבצים אחרים יכולים לקרוא להן.
// אפליקציה: טבלת האירועים - עדיפות (מספר הביט), צבע, דפוס רטט ושמות
#pragma once
#include <Arduino.h>

// ביט גבוה יותר = עדיפות גבוהה יותר
enum : uint8_t {
  EV_ALARM = 0, EV_KNOCK, EV_PACKAGE, EV_TECH, EV_GUEST,
  EV_URGENT, EV_MOTION, EV_FIRE_SENSOR, EV_FIRE, EV_COUNT
};
#define EV_NONE 0xFF

struct EventInfo {
  uint8_t  r, g, b;
  uint16_t pattern;      // 16 מקטעים של 100ms
  uint8_t  blink;        // מקטעים לכל חצי מחזור הבהוב, 0 = קבוע
};

void    events_get(uint8_t ev, EventInfo *out);
uint8_t events_top(uint16_t mask);                 // הביט הדלוק הגבוה ביותר
int8_t  events_from_name(const char *s);           // -1 אם לא נמצא
const __FlashStringHelper *events_name(uint8_t ev);   // ל-UART
PGM_P   events_lcd(uint8_t ev);                    // למסך, עד 10 תווים
const __FlashStringHelper *reply_name(uint8_t r);  // 1..5
