// hal_lcd.h - הממשק של hal_lcd.cpp: רשימת הפונקציות שקבצים אחרים יכולים לקרוא להן.
// HAL: מסך LCD1602 ב-I2C - תור שינויים, פעולת I2C אחת בכל סיבוב לולאה
#pragma once
#include <Arduino.h>

void    hal_lcd_init();
bool    hal_lcd_ok();
void    hal_lcd_print(uint8_t row, const char *text);   // ממלא שורה ברווחים
void    hal_lcd_print_P(uint8_t row, PGM_P text);
void    hal_lcd_tick();                     // בכל סיבוב: תו אחד או הזזת סמן אחת
uint8_t hal_lcd_check(uint32_t nowMs);      // כל שנייה. 1 = נפל, 2 = חזר, 0 = ללא שינוי
