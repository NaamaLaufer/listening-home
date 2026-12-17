// ====================================================================
//  app_clock.cpp  -  שעון תוכנה (שכבת אפליקציה)
//
//  אין רכיב שעון בערכה, אז השעה מחושבת מ-millis().
//  שומרים 'מה השעה הייתה' ו'מתי' - וכל השאר הוא חשבון.
//  מתאפס בכל הדלקה; מכוונים בפקודה TIME HH:MM:SS.
// ====================================================================

#include "app_clock.h"

static uint32_t s_baseSod = 0, s_baseMs = 0;

// השעון מתחיל ב-00:00:00 בהדלקה.
void clock_init() { s_baseMs = millis(); s_baseSod = 0; }

// השעה עכשיו, בשניות מתחילת היום (0-86399).
uint32_t clock_now() { return (s_baseSod + (millis() - s_baseMs) / 1000UL) % 86400UL; }

// כיוון השעון (פקודה TIME).
void clock_set(uint32_t sod) { s_baseSod = sod; s_baseMs = millis(); }

// מעצב שעה לטקסט HH:MM:SS (או HH:MM בפונקציה הבאה).
void clock_format(char *buf, uint32_t sod) {
  snprintf(buf, 9, "%02u:%02u:%02u",
           (unsigned)(sod / 3600), (unsigned)(sod / 60 % 60), (unsigned)(sod % 60));
}

void clock_format_hm(char *buf) {
  uint32_t s = clock_now();
  snprintf(buf, 6, "%02u:%02u", (unsigned)(s / 3600), (unsigned)(s / 60 % 60));
}
