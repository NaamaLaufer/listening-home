// ====================================================================
//  hal_sensors.cpp  -  חיישן חום, חיישן אור וחיישן תנועה (שכבת חומרה)
//
//  תרמיסטור (A0): נדגם כל 250ms. כל שנייה מחושב ממוצע ומומר למעלות.
//    ערך קיצוני (חוט מנותק/קצר) 3 פעמים ברצף = תקלה בחיישן.
//    קפיצה פתאומית = מגע רופף, לא אש - הקריאה נפסלת.
//  חיישן אור LDR (A1) וחיישן תנועה PIR (D12): קריאה פשוטה.
// ====================================================================

#include <math.h>
#include "hal_sensors.h"
#include "config.h"

static uint16_t s_adc = 0, s_sum = 0;
static uint8_t  s_n = 0, s_bad = 0, s_good = 0;
static bool     s_fault = false, s_valid = false;
static int16_t  s_c10 = 0;
static uint16_t s_prevAdc = 0;
static bool     s_havePrev = false, s_jumpThisSec = false;

// נקראת כל 250ms: דוגמת את התרמיסטור.
// מחזירה 1 = נכנסה תקלה, 2 = התקלה נגמרה, 0 = אין שינוי.
// secondReady=true כשיש ממוצע חדש של שנייה (4 דגימות) במעלות.
uint8_t hal_temp_sample(bool *secondReady) {
  *secondReady = false;
  uint8_t change = 0;
  uint16_t a = analogRead(PIN_THERM);
  s_adc = a;

  // קפיצה לא הגיונית: טמפרטורה אמיתית לא משתנה כמה מעלות ברבע שנייה.
  // קפיצה כזו = מגע רופף או כניסה "צפה" - לא אש.
  bool jump = s_havePrev && abs((int)a - (int)s_prevAdc) > THERM_JUMP_ADC;
  s_prevAdc = a;
  s_havePrev = true;
  if (jump) s_jumpThisSec = true;

  // ניתוק, קצר או רעש מתמשך: 3 קריאות פסולות ברצף = 750ms
  bool bad = (a < THERM_ADC_MIN_OK || a > THERM_ADC_MAX_OK) || jump;
  if (bad) {
    s_good = 0;
    if (s_bad < 255) s_bad++;
    if (!s_fault && s_bad >= THERM_FAULT_COUNT) { s_fault = true; change = 1; }
  } else {
    s_bad = 0;
    if (s_good < 255) s_good++;
    if (s_fault && s_good >= THERM_FAULT_COUNT) { s_fault = false; change = 2; }
  }

  s_sum += a;
  if (++s_n >= 4) {
    float avg = s_sum / 4.0;
    s_sum = 0; s_n = 0;
    // נוסחת מקדם B עם לוגריתם - פעם בשנייה בלבד, על הממוצע
    // שנייה עם קפיצה לא נכנסת לזיהוי אש
    if (!s_fault && !s_jumpThisSec && avg > 1.0 && avg < 1022.0) {
      float rt = THERM_R0 * avg / (1023.0 - avg);         // NTC בצד התחתון של המחלק
      float tk = 1.0 / (1.0 / THERM_T0_K + log(rt / THERM_R0) / THERM_B);
      float c  = tk - 273.15;
      s_c10 = (int16_t)(c * 10.0 + (c >= 0 ? 0.5 : -0.5));
      s_valid = true;
    } else {
      s_valid = false;
    }
    s_jumpThisSec = false;
    *secondReady = true;
  }
  return change;
}

// פונקציות קריאה קצרות: האם יש תקלה, האם הקריאה תקפה, הטמפרטורה (x10), ערך ה-ADC.
bool     hal_temp_fault() { return s_fault; }
bool     hal_temp_valid() { return s_valid; }
int16_t  hal_temp_c10()   { return s_c10; }
uint16_t hal_temp_adc()   { return s_adc; }

// חיישן תנועה, חיישן אור - קריאה ישירה.
void     hal_sensors_init() { pinMode(PIN_PIR, INPUT); }
uint16_t hal_light_read()   { return analogRead(PIN_LDR); }
bool     hal_pir_read()     { return digitalRead(PIN_PIR) == HIGH; }
