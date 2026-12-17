// ====================================================================
//  hal_buttons.cpp  -  ארבעת כפתורי הדלת (שכבת חומרה)
//
//  משלוח (A2), אורח (A3), טכנאי (D4), דחוף (D7).
//  1. פסיקת PCINT רושמת רק 'היה מעבר' ואת הזמן המדויק (micros).
//  2. בלולאה, כל 10ms: סינון קפיצות (debounce) - 3 קריאות זהות ברצף.
//  3. כפתור לחוץ יותר מ-10 שניות = 'תקוע': מנתקים את הפסיקה שלו
//     כדי שלא יציף את המערכת, ומחזירים כשהוא משתחרר.
// ====================================================================

#include "hal_buttons.h"
#include "config.h"

static const uint8_t BTN_PINS[BTN_COUNT] = {
  PIN_BTN_PACKAGE, PIN_BTN_GUEST, PIN_BTN_TECH, PIN_BTN_URGENT
};

// ---- משותף ל-ISR: רק "מה קרה ומתי" ----
static volatile uint8_t  s_prevC   = BTN_PORTC_MASK;
static volatile uint8_t  s_prevD   = BTN_PORTD_MASK;
static volatile bool     s_edge    = false;
static volatile uint32_t s_pressUs = 0;

// פסיקה של פורט C (כפתורי משלוח ואורח).
// קצרה בכוונה: רק מזהה מי עבר מ-1 ל-0 (לחיצה, כי יש pull-up) ושומרת את הזמן.
ISR(PCINT1_vect) {                       // פורט C: A2, A3
  uint8_t now  = PINC & BTN_PORTC_MASK;
  uint8_t fell = s_prevC & ~now;         // מעבר 1->0 = לחיצה (pull-up)
  s_prevC = now;
  if (fell) { s_edge = true; s_pressUs = micros(); }
}

// פסיקה של פורט D (כפתורי טכנאי ודחוף). אותו רעיון בדיוק.
ISR(PCINT2_vect) {                       // פורט D: D4, D7
  uint8_t now  = PIND & BTN_PORTD_MASK;
  uint8_t fell = s_prevD & ~now;
  s_prevD = now;
  if (fell) { s_edge = true; s_pressUs = micros(); }
}

// קריאה ואיפוס בקטע קריטי: משתנה של 4 בתים לא נקרא אטומית במעבד 8 ביט
// קוראת את מה שהפסיקה רשמה, בתוך 'קטע קריטי' (noInterrupts).
// למה? משתנה של 4 בתים נקרא בכמה פעולות במעבד 8 ביט,
// ופסיקה באמצע הייתה משאירה ערך שבור.
static bool take_edge(uint32_t *us) {
  noInterrupts();
  bool e = s_edge;
  *us = s_pressUs;
  s_edge = false;
  interrupts();
  return e;
}

// ---- מצב סינון (שייך רק ללולאה הראשית) ----
static uint8_t  s_stable[BTN_COUNT];
static bool     s_pressed[BTN_COUNT];
static bool     s_stuck[BTN_COUNT];
static uint32_t s_downMs[BTN_COUNT];
static uint32_t s_lastUs = 0;
static uint8_t  s_stuckNew = 0, s_unstuckNew = 0;

// מדליקה או מכבה את הפסיקה של כפתור אחד (לניתוק כפתור תקוע).
static void pcint_enable(uint8_t i, bool en) {
  switch (i) {
    case BTN_PACKAGE: if (en) PCMSK1 |= (1 << PCINT10); else PCMSK1 &= ~(1 << PCINT10); break;
    case BTN_GUEST:   if (en) PCMSK1 |= (1 << PCINT11); else PCMSK1 &= ~(1 << PCINT11); break;
    case BTN_TECH:    if (en) PCMSK2 |= (1 << PCINT20); else PCMSK2 &= ~(1 << PCINT20); break;
    case BTN_URGENT:  if (en) PCMSK2 |= (1 << PCINT23); else PCMSK2 &= ~(1 << PCINT23); break;
  }
  if (en) {                              // סנכרון המצב הקודם, כדי לא לייצר קצה מדומה
    noInterrupts();
    s_prevC = PINC & BTN_PORTC_MASK;
    s_prevD = PIND & BTN_PORTD_MASK;
    interrupts();
  }
}

// אתחול: pull-up פנימי לכל כפתור והפעלת פסיקות PCINT.
void hal_buttons_init() {
  for (uint8_t i = 0; i < BTN_COUNT; i++) pinMode(BTN_PINS[i], INPUT_PULLUP);
  s_prevC = PINC & BTN_PORTC_MASK;
  s_prevD = PIND & BTN_PORTD_MASK;
  PCICR  |= (1 << PCIE1) | (1 << PCIE2);
  PCMSK1 |= (1 << PCINT10) | (1 << PCINT11);   // A2, A3
  PCMSK2 |= (1 << PCINT20) | (1 << PCINT23);   // D4, D7
}

// נקראת כל 10ms מהלולאה.
// מחזירה מסכת ביטים של כפתורים שנלחצו עכשיו (אחרי סינון קפיצות),
// ובודקת אם כפתור לחוץ יותר מ-10 שניות (תקוע).
uint8_t hal_buttons_poll(uint32_t nowMs, uint32_t *pressUs) {
  uint32_t us;
  if (take_edge(&us)) s_lastUs = us;

  uint8_t newMask = 0;
  for (uint8_t i = 0; i < BTN_COUNT; i++) {
    bool low = (digitalRead(BTN_PINS[i]) == LOW);
    if (!low) {
      if (s_stuck[i]) { s_stuck[i] = false; pcint_enable(i, true); s_unstuckNew |= (1 << i); }
      s_stable[i] = 0;
      s_pressed[i] = false;
      continue;
    }
    if (s_stable[i] < DEBOUNCE_STABLE_CNT) s_stable[i]++;
    if (s_stable[i] == DEBOUNCE_STABLE_CNT && !s_pressed[i]) {
      s_pressed[i] = true;
      s_downMs[i] = nowMs;
      newMask |= (1 << i);
    }
    if (s_pressed[i] && !s_stuck[i] && nowMs - s_downMs[i] >= BTN_STUCK_MS) {
      s_stuck[i] = true;
      pcint_enable(i, false);            // לא להציף פסיקות מכפתור תקוע
      s_stuckNew |= (1 << i);
    }
  }
  *pressUs = s_lastUs;
  return newMask;
}

// מחזירות ומאפסות את רשימת הכפתורים שנתקעו / השתחררו (להדפסת FLT / CLEAR_FLT).
uint8_t hal_buttons_take_stuck()   { uint8_t m = s_stuckNew;   s_stuckNew = 0;   return m; }
uint8_t hal_buttons_take_unstuck() { uint8_t m = s_unstuckNew; s_unstuckNew = 0; return m; }
