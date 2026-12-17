// hal_knock.h - הממשק של hal_knock.cpp: רשימת הפונקציות שקבצים אחרים יכולים לקרוא להן.
// HAL: מתג רטט על הדלת (INT0) וקיבוץ נקישות לאירוע אחד
#pragma once
#include <Arduino.h>

void     hal_knock_init();
// קריאה כל 10ms. מחזירה true פעם אחת, בתחילת חלון נקישות חדש.
// *firstUs = זמן הנקישה הראשונה, כפי שנשמר ב-ISR
// suppress = true: המנוע רוטט, ולכן מגעים במתג הם רטט עצמי ונזרקים
bool     hal_knock_poll(uint32_t nowMs, uint32_t *firstUs, bool suppress);
uint16_t hal_knock_last_hits();     // כמה מגעים היו בחלון האחרון
