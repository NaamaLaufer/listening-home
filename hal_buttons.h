// hal_buttons.h - הממשק של hal_buttons.cpp: רשימת הפונקציות שקבצים אחרים יכולים לקרוא להן.
// HAL: ארבעת כפתורי המבקר (פסיקות שינוי פין + סינון רעידות + כפתור תקוע)
#pragma once
#include <Arduino.h>

enum : uint8_t { BTN_PACKAGE = 0, BTN_GUEST, BTN_TECH, BTN_URGENT, BTN_COUNT };

void    hal_buttons_init();
// קריאה כל T_DEBOUNCE_MS. מחזירה מסכה של לחיצות תקפות חדשות.
// *pressUs = חותמת הזמן שנשמרה ב-ISR ברגע הלחיצה (למדידת זמן תגובה)
uint8_t hal_buttons_poll(uint32_t nowMs, uint32_t *pressUs);
uint8_t hal_buttons_take_stuck();     // כפתורים שנתקעו מאז הקריאה הקודמת
uint8_t hal_buttons_take_unstuck();   // כפתורים ששוחררו אחרי שנתקעו
