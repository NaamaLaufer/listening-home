// ====================================================================
//  hal_knock.cpp  -  חיישן הנקישה בדלת (שכבת חומרה)
//
//  מתג רטט על פין D2, מחובר לפסיקה חיצונית INT0.
//  נקישה אחת גורמת לכמה קפיצות של המתג, ולכן סופרים 'פגיעות'
//  ומאחדים אותן לנקישה אחת. בזמן שהמנוע רוטט מתעלמים מהחיישן,
//  אחרת הרטט של המערכת עצמה נקלט כנקישה (באג אמיתי שתיקנו).
// ====================================================================

#include "hal_knock.h"
#include "config.h"

static volatile uint16_t s_hits = 0;
static volatile uint32_t s_firstUs = 0;

// פסיקת הנקישה (INT0, ירידה מ-1 ל-0).
// בפגיעה הראשונה שומרים את הזמן - ממנו נמדד זמן התגובה (LAT,KNOCK).
// אחר כך רק סופרים פגיעות. הבדיקה מול 0xFFFF מונעת גלישה של המונה.
static void knock_isr() {
  if (s_hits == 0) s_firstUs = micros();
  if (s_hits < 0xFFFF) s_hits++;
}

static bool     s_open = false;
static uint32_t s_openMs = 0;
static uint16_t s_lastHits = 0;

// אתחול: pull-up, מחיקת דגל פסיקה ישן (EIFR) - אחרת הפסיקה
// קופצת מיד בהדלקה - ורק אז חיבור הפסיקה.
void hal_knock_init() {
  pinMode(PIN_KNOCK, INPUT_PULLUP);
  delayMicroseconds(50);                 // ה-pull-up מתייצב
  EIFR = (1 << INTF0);                   // מוחקים דגל פסיקה ישן, אחרת היא קופצת מיד בחיבור
  attachInterrupt(digitalPinToInterrupt(PIN_KNOCK), knock_isr, FALLING);
}

// נקראת כל 10ms. מחזירה true כשזוהתה נקישה חדשה.
// suppress=true (המנוע רוטט / בדיקה עצמית): מוחקים את הפגיעות ולא מדווחים.
// אחרי נקישה יש 'זמן מת' של 500ms, כדי שנקישה אחת לא תיספר כמה פעמים.
bool hal_knock_poll(uint32_t nowMs, uint32_t *firstUs, bool suppress) {
  if (suppress) {                    // רטט עצמי של המנוע - לא נקישה בדלת
    noInterrupts();
    s_hits = 0;
    interrupts();
    s_open = false;
    return false;
  }
  noInterrupts();
  uint16_t hits = s_hits;
  uint32_t t = s_firstUs;
  interrupts();

  if (!s_open) {
    if (hits) { s_open = true; s_openMs = nowMs; *firstUs = t; return true; }
    return false;
  }
  if (nowMs - s_openMs >= KNOCK_WINDOW_MS) {    // סוף החלון: מאפסים
    noInterrupts();
    s_lastHits = s_hits;
    s_hits = 0;
    interrupts();
    s_open = false;
  }
  return false;
}

uint16_t hal_knock_last_hits() { return s_lastHits; }
