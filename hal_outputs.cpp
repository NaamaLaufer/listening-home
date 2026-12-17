// ====================================================================
//  hal_outputs.cpp  -  נורית RGB ומנוע רטט (שכבת חומרה)
//
//  נורית: שלושה ערוצי PWM (אדום D5, ירוק D6, כחול D9), עם עמעום למצב לילה.
//  רטט: המנוע דרך L293D, פין D10 (PWM).
//  דפוס רטט = מספר של 16 ביט. כל ביט = 100ms. 1 = רטט, 0 = שקט.
//  דוגמה: משלוח 0xA000 = 1010 0000 0000 0000 = שני רטטים קצרים.
// ====================================================================

#include "hal_outputs.h"
#include "config.h"

// ---------------- RGB ----------------
static uint8_t s_dim = 100;

// מעמעם ערך צבע לפי אחוז העמעום (מצב לילה).
static uint8_t scale(uint8_t v) { return (uint16_t)v * s_dim / 100; }

// אתחול פיני הנורית וכיבוי.
void hal_rgb_init() {
  pinMode(PIN_RGB_R, OUTPUT);
  pinMode(PIN_RGB_G, OUTPUT);
  pinMode(PIN_RGB_B, OUTPUT);
  hal_rgb_set(0, 0, 0);
}

// אנודה משותפת: ערוץ נדלק ב-LOW. ההיפוך נמצא רק כאן.
// מדליק צבע. הנורית היא 'אנודה משותפת', ולכן הערך הפוך: 255 = כבוי.
void hal_rgb_set(uint8_t r, uint8_t g, uint8_t b) {
  analogWrite(PIN_RGB_R, 255 - scale(r));
  analogWrite(PIN_RGB_G, 255 - scale(g));
  analogWrite(PIN_RGB_B, 255 - scale(b));
}

// קובע אחוז בהירות (100 רגיל, 20 בלילה).
void hal_rgb_dim(uint8_t pct) { s_dim = pct > 100 ? 100 : pct; }

// ---------------- מנוע רטט ----------------
static uint16_t s_pat = 0;
static uint8_t  s_pwr = 0, s_slot = 0, s_rampStep = 0;
static bool     s_ramp = false, s_active = false;

// מפעיל את המנוע לפי הביט של המקטע הנוכחי בדפוס.
// ramp = עוצמה שעולה בהדרגה (שעון מעורר).
static void apply() {
  bool on = s_pat & (0x8000u >> s_slot);
  uint8_t p = s_pwr;
  if (s_ramp) { uint16_t v = 120 + (uint16_t)s_rampStep * 3; p = v > 255 ? 255 : v; }
  analogWrite(PIN_MOTOR_EN, on ? p : 0);
}

// אתחול פין המנוע וכיבוי.
void hal_haptic_init() {
  pinMode(PIN_MOTOR_EN, OUTPUT);      // גם SS של SPI - חייב להיות OUTPUT
  analogWrite(PIN_MOTOR_EN, 0);
}

// מתחיל דפוס רטט: pattern (16 ביט), עוצמה, והאם לעלות בהדרגה.
void hal_haptic_start(uint16_t pattern, uint8_t pwr, bool ramp) {
  if (s_active && pattern == s_pat && pwr == s_pwr && ramp == s_ramp) return;   // כבר מנגן
  s_pat = pattern; s_pwr = pwr; s_ramp = ramp;
  s_slot = 0; s_rampStep = 0; s_active = true;
  apply();                            // מיד, בלי לחכות למקטע הבא
}

static uint32_t s_stopMs = 0;

// עוצר את הרטט ושומר מתי עצר.
void hal_haptic_stop() {
  if (s_active) s_stopMs = millis();
  s_active = false;
  analogWrite(PIN_MOTOR_EN, 0);
}

// המנוע פועל, או נעצר לפני פחות מ-KNOCK_MASK_MS (הרטט עוד דועך)
// האם המנוע רוטט עכשיו, או עצר לפני פחות מחצי שנייה.
// משמש להשתקת חיישן הנקישה - כדי שהרטט שלנו לא ייחשב כנקישה.
bool hal_haptic_busy(uint32_t nowMs) {
  return s_active || (nowMs - s_stopMs < KNOCK_MASK_MS);
}

// נקראת כל 100ms: עוברת למקטע הבא בדפוס (16 מקטעים = 1.6 שניות במחזור).
void hal_haptic_tick() {
  if (!s_active) return;
  s_slot = (s_slot + 1) & 15;
  if (s_rampStep < 45) s_rampStep++;
  apply();
}
