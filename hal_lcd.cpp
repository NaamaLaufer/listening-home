// ====================================================================
//  hal_lcd.cpp  -  מסך LCD 16x2 ב-I2C (שכבת חומרה)
//
//  כתיבת שורה שלמה לוקחת כ-11ms, וזה היה תוקע את הלולאה.
//  לכן שומרים 'מה רוצים להציג' ו'מה מוצג עכשיו',
//  ובכל סיבוב עושים פעולת I2C אחת קצרה: כותבים תו אחד שהשתנה, או מזיזים את הסמן.
//  אם המסך מתנתק - המערכת ממשיכה בלעדיו, ומנסה לחבר אותו כל 5 שניות.
// ====================================================================

#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "hal_lcd.h"
#include "config.h"

static LiquidCrystal_I2C s_lcd(LCD_I2C_ADDR, LCD_COLS, LCD_ROWS);
static char     s_want[LCD_ROWS][LCD_COLS];    // מה צריך להיות מוצג
static char     s_shown[LCD_ROWS][LCD_COLS];   // מה מוצג בפועל
static bool     s_ok = false;
static uint8_t  s_cur = 0xFF;                  // מיקום הסמן (0..31), 0xFF = לא ידוע
static uint32_t s_retryMs = 0;

// בודק אם המסך עונה ב-I2C.
static bool ping() {
  Wire.beginTransmission(LCD_I2C_ADDR);
  uint8_t r = Wire.endTransmission();
  if (Wire.getWireTimeoutFlag()) { Wire.clearWireTimeoutFlag(); return false; }
  return r == 0;
}

// מנסה לאתחל את המסך. מחזיר false אם הוא לא מחובר.
static bool try_init() {
  if (!ping()) return false;
  s_lcd.init();                                // חוסם כמה עשרות ms - רק באתחול ובהתאוששות
  s_lcd.backlight();
  Wire.setClock(I2C_CLOCK_HZ);                 // אחרי init, כי init קורא ל-Wire.begin
  Wire.setWireTimeout(I2C_TIMEOUT_US, true);
  memset(s_shown, 0, sizeof(s_shown));         // מכריח ציור מחדש של הכל
  s_cur = 0xFF;
  return true;
}

// אתחול ראשון: מגבלת זמן ל-I2C (3ms) כדי שמסך מנותק לא יתקע את המערכת.
void hal_lcd_init() {
  Wire.begin();
  Wire.setWireTimeout(I2C_TIMEOUT_US, true);
  memset(s_want, ' ', sizeof(s_want));
  s_ok = try_init();
}

bool hal_lcd_ok() { return s_ok; }

// לא כותבת למסך! רק שומרת את הטקסט הרצוי לשורה (0 או 1).
// הכתיבה בפועל נעשית בהדרגה ב-hal_lcd_tick.
void hal_lcd_print(uint8_t row, const char *text) {
  if (row >= LCD_ROWS) return;
  for (uint8_t i = 0; i < LCD_COLS; i++) s_want[row][i] = *text ? *text++ : ' ';
}

void hal_lcd_print_P(uint8_t row, PGM_P text) {
  if (row >= LCD_ROWS) return;
  for (uint8_t i = 0; i < LCD_COLS; i++) {
    char c = pgm_read_byte(text);
    if (c) text++;
    s_want[row][i] = c ? c : ' ';
  }
}

// נקראת בכל סיבוב: מוצאת תו שונה בין 'רצוי' ל'מוצג', ועושה פעולה אחת:
// כותבת אותו, או (אם הסמן לא במקום) רק מזיזה את הסמן אליו.
// כך פעולת I2C אחת קצרה לסיבוב, במקום 11ms לשורה.
void hal_lcd_tick() {
  if (!s_ok) return;
  uint8_t start = (s_cur < 32) ? s_cur : 0;
  for (uint8_t k = 0; k < 32; k++) {
    uint8_t idx = (start + k) & 31;
    uint8_t r = idx >> 4, c = idx & 15;
    if (s_want[r][c] == s_shown[r][c]) continue;
    if (idx == s_cur) {                        // הסמן כבר במקום: כותבים תו אחד
      s_lcd.write((uint8_t)s_want[r][c]);
      s_shown[r][c] = s_want[r][c];
      s_cur = (c == 15) ? 0xFF : idx + 1;      // בסוף שורה הסמן לא עובר לשורה הבאה
    } else {                                   // אחרת: רק מזיזים סמן בסיבוב הזה
      s_lcd.setCursor(c, r);
      s_cur = idx;
    }
    return;
  }
}

// נקראת כל שנייה: בודקת שהמסך עדיין מחובר.
// מחזירה 1 = התנתק עכשיו, 2 = חזר עכשיו, 0 = אין שינוי.
uint8_t hal_lcd_check(uint32_t nowMs) {
  if (s_ok) {
    if (!ping()) { s_ok = false; s_retryMs = nowMs; return 1; }
    return 0;
  }
  if (nowMs - s_retryMs >= LCD_RETRY_MS) {
    s_retryMs = nowMs;
    if (try_init()) { s_ok = true; return 2; }
  }
  return 0;
}
