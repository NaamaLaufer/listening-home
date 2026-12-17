// ====================================================================
//  app_ext.cpp  -  הרחבות: מצב לילה, דריכה, שעון מעורר (שכבת אפליקציה)
//
//  מצב לילה: חיישן האור מזהה חושך 3 שניות -> הנורית מתעמעמת ל-20%.
//  דריכה (מקש 0): אחרי 10 שניות, תנועה בבית = אירוע תנועה (סגול).
//  שעון מעורר: בשעה שנקבעה - רטט שמתחזק בהדרגה עד שמאשרים.
// ====================================================================

#include "app_ext.h"
#include "config.h"
#include "app_state.h"
#include "app_events.h"
#include "app_clock.h"
#include "hal_sensors.h"
#include "hal_outputs.h"

// ---------------- מצב לילה ----------------
static uint8_t  s_nightMode = NIGHT_AUTO;
static bool     s_night = false;
static uint8_t  s_nightCnt = 0;
static uint16_t s_light = 0;

// מדליק/מכבה מצב לילה: עמעום הנורית ל-20% ועדכון הפלטים.
static void apply_night(bool on) {
  if (on == s_night) return;
  s_night = on;
  hal_rgb_dim(on ? RGB_NIGHT_PCT : 100);
  state_reapply_outputs();                 // הנורית מתעדכנת מיד לעוצמה החדשה
  Serial.println(on ? F("NIGHT,ON") : F("NIGHT,OFF"));
  state_lcd_refresh();
}

// NIGHT ON / OFF / AUTO מהפקודות.
void ext_set_night_mode(uint8_t mode) {
  s_nightMode = mode;
  s_nightCnt = 0;
  if (mode == NIGHT_FORCE_ON)  apply_night(true);
  if (mode == NIGHT_FORCE_OFF) apply_night(false);
}

bool     ext_night() { return s_night; }
uint16_t ext_light() { return s_light; }

// ---------------- דריכה וחיישן תנועה ----------------
static bool     s_armed = false;
static uint32_t s_armMs = 0;
static bool     s_pirPrev = false;

// דריכה / ביטול. בדריכה יש 10 שניות לצאת מהחדר לפני שתנועה נספרת.
void ext_arm(bool on) {
  s_armed = on;
  s_armMs = millis();
  Serial.println(on ? F("ARM,ON,ACTIVE_IN_10S") : F("ARM,OFF"));
  state_lcd_refresh();
}

void ext_toggle_arm() { ext_arm(!s_armed); }
bool ext_armed()      { return s_armed; }

// כל 50ms: חיישן תנועה. מגיב רק לתחילת תנועה (מעבר 0->1),
// ורק אם דרוך, עברה דקת חימום מההדלקה, ועברו 10 שניות מהדריכה.
void ext_tick50(uint32_t now) {
  bool p = hal_pir_read();
  bool rising = p && !s_pirPrev;          // רק תחילת תנועה, לא כל עוד היא נמשכת
  s_pirPrev = p;
  if (!s_armed) return;
  if (now < PIR_WARMUP_MS) return;        // החיישן מתייצב בדקה הראשונה
  if (now - s_armMs < ARM_DELAY_MS) return;   // זמן להתרחק אחרי הדריכה
  if (rising) state_raise(EV_MOTION, micros(), F("PIR"));
}

// ---------------- שעון מעורר ----------------
static int16_t s_alarmMin = -1;
static int16_t s_firedMin = -1;

// קובע שעון מעורר (דקה ביום), או מבטל (1-).
void    ext_set_alarm(int16_t m) { s_alarmMin = m; s_firedMin = -1; state_lcd_refresh(); }
int16_t ext_alarm()              { return s_alarmMin; }

// כל שנייה: מצב לילה אוטומטי (3 שניות של חושך/אור עם היסטרזיס),
// ובדיקה אם הגיעה שעת השעון המעורר (פעם אחת ביום).
void ext_tick1s(uint32_t now) {
  (void)now;
  // אור: LDR בצד התחתון של המחלק - חושך = ערך גבוה. 3 שניות רצופות + היסטרזיס
  s_light = hal_light_read();
  if (s_nightMode == NIGHT_AUTO) {
    bool want = s_night ? (s_light >= LDR_NIGHT_OFF) : (s_light > LDR_NIGHT_ON);
    if (want != s_night) {
      if (++s_nightCnt >= 3) { s_nightCnt = 0; apply_night(want); }
    } else {
      s_nightCnt = 0;
    }
  }

  // שעון מעורר: פעם אחת בדקה שנקבעה, וחוזר כל יום
  if (s_alarmMin >= 0) {
    int16_t m = (int16_t)(clock_now() / 60);
    if (m == s_alarmMin && s_firedMin != m) {
      s_firedMin = m;
      Serial.println(F("ALARM,RING"));
      state_raise(EV_ALARM, 0, nullptr);
    }
    if (m != s_alarmMin) s_firedMin = -1;
  }
}
