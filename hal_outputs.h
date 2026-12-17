// hal_outputs.h - הממשק של hal_outputs.cpp: רשימת הפונקציות שקבצים אחרים יכולים לקרוא להן.
// HAL: נורית RGB (אנודה משותפת) ומנוע רטט דרך L293D
#pragma once
#include <Arduino.h>

void hal_rgb_init();
void hal_rgb_set(uint8_t r, uint8_t g, uint8_t b);   // 0..255, 255 = מלא
void hal_rgb_dim(uint8_t pct);                       // עמעום (מצב לילה)

void hal_haptic_init();
// pattern: 16 מקטעים של 100ms, הביט השמאלי ראשון. ramp = עוצמה עולה (שעון מעורר)
void hal_haptic_start(uint16_t pattern, uint8_t pwr, bool ramp);
void hal_haptic_stop();
void hal_haptic_tick();                              // כל 100ms
bool hal_haptic_busy(uint32_t nowMs);                // פועל או דועך - להשתקת חיישן הנקישה
