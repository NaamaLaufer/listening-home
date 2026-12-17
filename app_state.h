// app_state.h - הממשק של app_state.cpp: רשימת הפונקציות שקבצים אחרים יכולים לקרוא להן.
// אפליקציה: מכונת המצבים, מסכת האירועים, הפלטים והמסך
#pragma once
#include <Arduino.h>

enum : uint8_t { ACK_OK = 0, ACK_NO_EVENT };

void    state_init();                     // מתחיל ב-BOOT עם בדיקה עצמית
// הפעלת אירוע. srcUs = חותמת ISR (0 אם אין), latTag = שם למדידת זמן תגובה
void    state_raise(uint8_t ev, uint32_t srcUs, const __FlashStringHelper *latTag);
uint8_t state_ack(uint8_t reply, uint32_t srcUs);   // reply 0 = אישור בלבד, 1..5 = תשובה
void    state_tick100(uint32_t now);      // כל 100ms: רטט, הבהוב, הסלמה
void    state_tick1s(uint32_t now);       // כל שנייה: מסך, אש, תזכורת תקלה
void    state_temp_second();              // אחרי ממוצע טמפרטורה חדש
void    state_temp_fault(bool on);
void    state_print_status();
void    state_selftest_start();
bool    state_is_emergency();
bool    state_is_booting();               // BOOT או בדיקה עצמית - חיישן הנקישה מושתק
void    state_set_fire_rise(uint8_t deg);
void    state_show_missed();              // פקודת LOG: יומן ל-UART
void    state_menu_key();                 // מקש Menu: דפדוף ביומן על המסך
bool    state_log_view_exit();            // Power בזמן תצוגת יומן: יוצא, מחזיר true
void    state_lcd_refresh();
void    state_reapply_outputs();          // אחרי שינוי עוצמה (מצב לילה)
