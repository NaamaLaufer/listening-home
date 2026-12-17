// hal_sensors.h - הממשק של hal_sensors.cpp: רשימת הפונקציות שקבצים אחרים יכולים לקרוא להן.
// HAL: תרמיסטור (גלאי אש + זיהוי ניתוק), חיישן אור וחיישן תנועה
#pragma once
#include <Arduino.h>

// ---- תרמיסטור ----
// קריאה כל 250ms. מחזירה 1 = תקלה התחילה, 2 = תקלה נגמרה, 0 = ללא שינוי.
// *secondReady = true פעם בשנייה, כשיש ממוצע חדש של 4 דגימות
uint8_t  hal_temp_sample(bool *secondReady);
bool     hal_temp_fault();
bool     hal_temp_valid();
int16_t  hal_temp_c10();        // עשיריות מעלה
uint16_t hal_temp_adc();        // הדגימה האחרונה

// ---- אור ותנועה (להרחבות) ----
void     hal_sensors_init();
uint16_t hal_light_read();
bool     hal_pir_read();
