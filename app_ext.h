// app_ext.h - הממשק של app_ext.cpp: רשימת הפונקציות שקבצים אחרים יכולים לקרוא להן.
// אפליקציה: הרחבות - מצב לילה (LDR), שעון מעורר, דריכה עם חיישן תנועה (PIR)
#pragma once
#include <Arduino.h>

enum : uint8_t { NIGHT_AUTO = 0, NIGHT_FORCE_ON, NIGHT_FORCE_OFF };

void     ext_tick50(uint32_t now);         // חיישן תנועה
void     ext_tick1s(uint32_t now);         // חיישן אור ושעון מעורר

void     ext_set_night_mode(uint8_t mode);
bool     ext_night();
uint16_t ext_light();                      // הקריאה האחרונה של חיישן האור

void     ext_arm(bool on);
void     ext_toggle_arm();
bool     ext_armed();

void     ext_set_alarm(int16_t minuteOfDay);   // -1 = כבוי
int16_t  ext_alarm();
