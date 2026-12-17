// app_clock.h - הממשק של app_clock.cpp: רשימת הפונקציות שקבצים אחרים יכולים לקרוא להן.
// אפליקציה: שעון תוכנה מבוסס millis(), מכוון בפקודת TIME
#pragma once
#include <Arduino.h>

void     clock_init();
uint32_t clock_now();                          // שניות מתחילת היום
void     clock_set(uint32_t sod);
void     clock_format(char *buf, uint32_t sod); // "HH:MM:SS", buf >= 9
void     clock_format_hm(char *buf);           // "HH:MM",    buf >= 6
