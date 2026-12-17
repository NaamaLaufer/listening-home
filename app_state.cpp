// ====================================================================
//  app_state.cpp  -  מכונת המצבים, הלב של המערכת (שכבת אפליקציה)
//
//  מצבים:  BOOT -> IDLE -> NOTIFY -> ESCALATED
//                       ^________________|   (אישור מחזיר)
//           ואש מעבירה מכל מצב ל-EMERGENCY.
//
//  state_raise() - אירוע חדש נכנס.
//  state_ack()   - הדייר אישר/ענה בשלט.
//  state_tick100() - כל 100ms: רטט, הבהוב, הסלמה אחרי 30 שניות.
//  state_temp_second() - כל שנייה: בדיקת אש.
//  render() - מתרגם את המצב לפלטים: צבע, רטט ומסך.
// ====================================================================

#include "app_state.h"
#include "config.h"
#include "app_events.h"
#include "app_clock.h"
#include "app_log.h"
#include "hal_outputs.h"
#include "hal_lcd.h"
#include "hal_sensors.h"
#include "app_ext.h"

enum : uint8_t { ST_BOOT = 0, ST_IDLE, ST_NOTIFY, ST_ESCALATED, ST_EMERGENCY };
static const char S0[] PROGMEM = "BOOT";
static const char S1[] PROGMEM = "IDLE";
static const char S2[] PROGMEM = "NOTIFY";
static const char S3[] PROGMEM = "ESCALATED";
static const char S4[] PROGMEM = "EMERGENCY";
static const char *const ST_NAMES[] PROGMEM = {S0, S1, S2, S3, S4};

extern uint32_t g_loopMaxUs;
extern int      g_ramMin;

// ---- מצב ----
static uint8_t  s_state = ST_BOOT;
static uint16_t s_pending = 0;        // מסכת האירועים - שייכת רק ללולאה הראשית
static uint16_t s_escMask = 0;        // אירועים שהוסלמו (לתיעוד ביומן)
static uint32_t s_notifyMs = 0;
static uint16_t s_missed = 0;

// ---- תצוגת יומן על המסך ----
static int8_t   s_logView = -1;       // -1 = לא מוצג, אחרת מספר הרשומה (0 = האחרונה)
static uint32_t s_logViewMs = 0;

// ---- פלט נורית ----
static uint8_t  s_r, s_g, s_b, s_blink, s_blinkCnt;
static bool     s_blinkOn = true;

// ---- בדיקה עצמית ----
static bool     s_selftest = false;
static uint8_t  s_stStep = 0;

// ---- אש ----
static bool     s_fireCond = false, s_fireAcked = false;
static uint8_t  s_fireCount = 0;      // שניות רצופות שבהן תנאי האש מתקיים
static uint32_t s_fireOkMs = 0;
static uint8_t  s_fireRise = FIRE_RISE_DEFAULT;
static int16_t  s_hist[TEMP_HIST_SIZE];
static uint8_t  s_histHead = 0, s_histN = 0;

// ---- תקלת גלאי ----
static uint32_t s_faultAckMs = 0;
static bool     s_faultAcked = false;

// ================= עזרים =================
static void print_state_name() { Serial.print((const __FlashStringHelper *)pgm_read_word(&ST_NAMES[s_state])); }

// מדפיסה שורה בפורמט קבוע: TAG,EVENT,HH:MM:SS (למשל EVT,PACKAGE,16:30:05).
static void report(const __FlashStringHelper *tag, uint8_t ev) {
  char tb[9];
  clock_format(tb, clock_now());
  Serial.print(tag);  Serial.print(',');
  Serial.print(events_name(ev)); Serial.print(',');
  Serial.println(tb);
}

// מדליקה את הצבע השמור (או מכבה, בחצי 'כבוי' של הבהוב).
static void apply_rgb() {
  if (s_blinkOn) hal_rgb_set(s_r, s_g, s_b);
  else           hal_rgb_set(0, 0, 0);
}

// שומרת צבע וקצב הבהוב ומדליקה.
static void set_color(uint8_t r, uint8_t g, uint8_t b, uint8_t blink) {
  if (r == s_r && g == s_g && b == s_b && blink == s_blink) return;
  s_r = r; s_g = g; s_b = b; s_blink = blink;
  s_blinkCnt = 0; s_blinkOn = true;
  apply_rgb();
}

// הפלטים נגזרים מהמצב ומהאירוע החשוב ביותר - בלי לוגיקה כפולה
// render - מתרגמת את המצב לפלטים.
// לוקחת את האירוע העליון, ומדליקה את הצבע ואת דפוס הרטט שלו מהטבלה.
// בהסלמה: לבן מהבהב ורטט חזק. בחירום: אדום מהיר ורטט מלא.
static void render() {
  if (s_selftest) return;
  uint8_t top = events_top(s_pending);
  if (s_state == ST_BOOT || s_state == ST_IDLE || top == EV_NONE) {
    set_color(0, 0, 0, 0);
    hal_haptic_stop();
    return;
  }
  if (s_state == ST_EMERGENCY) {
    set_color(255, 0, 0, 1);
    hal_haptic_start(HAPTIC_URGENT_PATTERN, MOTOR_PWM_FULL, false);
    return;
  }
  if (s_state == ST_ESCALATED) {
    set_color(255, 255, 255, 2);
    hal_haptic_start(HAPTIC_URGENT_PATTERN, MOTOR_PWM_FULL, false);
    return;
  }
  EventInfo e;
  events_get(top, &e);
  set_color(e.r, e.g, e.b, e.blink);
  hal_haptic_start(e.pattern, MOTOR_PWM_NORMAL, top == EV_ALARM);
}

// בונה את שתי שורות המסך לפי המצב: READY + שעה, שם האירוע,
// FIRE!, MISSED, ARMED, או רשומה מהיומן בזמן דפדוף.
void state_lcd_refresh() {
  char line[24], hm[6];
  if (s_selftest) {
    hal_lcd_print_P(0, PSTR("SELF TEST..."));
    hal_lcd_print_P(1, PSTR(""));
    return;
  }
  if (s_logView >= 0 && s_state == ST_IDLE) {    // יומן: רשומה אחת על המסך
    uint32_t lt; uint8_t ty, fl;
    if (!log_get(s_logView, &lt, &ty, &fl)) {
      hal_lcd_print_P(0, PSTR("LOG IS EMPTY"));
      hal_lcd_print_P(1, PSTR(""));
      return;
    }
    char tb[9], nm[9];
    clock_format(tb, lt);
    snprintf(line, sizeof(line), "%u/%u %s", s_logView + 1, log_count(), tb);
    hal_lcd_print(0, line);
    strncpy_P(nm, (PGM_P)events_name(ty), 8); nm[8] = 0;
    uint8_t rp = (fl >> 4) & 7;
    char st[9];
    if (fl & LOGF_ESCALATED)  strcpy_P(st, PSTR("MISSED"));
    else if (rp)              { strncpy_P(st, (PGM_P)reply_name(rp), 8); st[8] = 0; }
    else                      strcpy_P(st, PSTR("OK"));
    snprintf(line, sizeof(line), "%-8s %s", nm, st);
    hal_lcd_print(1, line);
    return;
  }
  clock_format_hm(hm);
  uint8_t top = events_top(s_pending);
  if (s_state == ST_BOOT) {
    hal_lcd_print_P(0, PSTR("BEIT SHOMEA"));
  } else if (s_state == ST_IDLE || top == EV_NONE) {
    snprintf(line, sizeof(line), "%-11s%s", "READY", hm);
    hal_lcd_print(0, line);
  } else {
    char name[11];
    strncpy_P(name, events_lcd(top), 10);
    name[10] = 0;
    snprintf(line, sizeof(line), "%-11s%s", name, hm);
    hal_lcd_print(0, line);
  }
  // שורה שנייה: תקלת גלאי מוצגת תמיד
  if (hal_temp_fault())               hal_lcd_print_P(1, PSTR("FIRE SENSOR OFF"));
  else if (s_state == ST_EMERGENCY)   hal_lcd_print_P(1, PSTR("LEAVE THE HOUSE!"));
  else if (s_state == ST_ESCALATED)   hal_lcd_print_P(1, PSTR("!! NO RESPONSE"));
  else if (s_state == ST_NOTIFY)      hal_lcd_print_P(1, PSTR("PWR=OK 1-5=REPLY"));
  else if (s_missed) {
    snprintf(line, sizeof(line), "MISSED: %u", s_missed);
    hal_lcd_print(1, line);
  } else {                            // מנוחה: דריכה ושעון מעורר
    int16_t al = ext_alarm();
    char alm[12] = "";
    if (al >= 0) snprintf(alm, sizeof(alm), "AL %02d:%02d", al / 60, al % 60);
    snprintf(line, sizeof(line), "%-7s%s", ext_armed() ? "ARMED" : "", alm);
    hal_lcd_print(1, line);
  }
}

void state_reapply_outputs() { if (!s_selftest) apply_rgb(); }

// ================= בדיקה עצמית =================
// בדיקה עצמית בהדלקה: אדום, ירוק, כחול, רטט - כדי לראות שהכל עובד.
void state_selftest_start() {
  s_selftest = true;
  s_stStep = 0;
  hal_haptic_stop();
  state_lcd_refresh();
}

static void selftest_done() {
  s_selftest = false;
  Serial.print(F("SELFTEST,DONE,lcd="));
  Serial.print(hal_lcd_ok() ? 1 : 0);
  Serial.print(F(",therm="));
  Serial.println(hal_temp_fault() ? 0 : 1);
  if (s_state == ST_BOOT) {                  // BOOT -> IDLE (או NOTIFY אם כבר יש אירוע)
    s_state = s_pending ? ST_NOTIFY : ST_IDLE;
    s_notifyMs = millis();
    Serial.print(F("STATE,"));
    print_state_name();
    Serial.println();
  }
  set_color(0, 0, 0, 0);
  render();
  state_lcd_refresh();
}

static void selftest_step() {
  uint8_t k = s_stStep++;
  if      (k == 0)  hal_rgb_set(255, 0, 0);
  else if (k == 3)  hal_rgb_set(0, 255, 0);
  else if (k == 6)  hal_rgb_set(0, 0, 255);
  else if (k == 9)  { hal_rgb_set(0, 0, 0); hal_haptic_start(0xFFFF, MOTOR_PWM_NORMAL, false); }
  else if (k == 12) { hal_haptic_stop(); selftest_done(); }
}

// ================= ממשק =================
// אתחול: מצב BOOT ותחילת הבדיקה העצמית.
void state_init() {
  s_state = ST_BOOT;
  Serial.println(F("STATE,BOOT"));
  state_selftest_start();
}

// state_raise - אירוע חדש נכנס (כפתור, נקישה, אש, תנועה...).
// 1. מדליקים את הביט שלו במסכת הממתינים.
// 2. מעבר מצב: אש -> EMERGENCY מכל מצב; רגיל -> NOTIFY;
//    אירוע חשוב יותר קוטע את ההתראה הנוכחית.
// 3. קודם render (אור ורטט) - ורק אחר כך הדפסה, כדי שזמן התגובה (LAT) יימדד נכון.
void state_raise(uint8_t ev, uint32_t srcUs, const __FlashStringHelper *latTag) {
  uint16_t bit = 1u << ev;
  if (s_pending & bit) return;               // כבר ממתין
  uint8_t prevTop = events_top(s_pending);
  s_pending |= bit;

  if (ev == EV_FIRE) {                       // אש: מכל מצב ל-EMERGENCY
    s_state = ST_EMERGENCY;
    s_fireAcked = false;
    s_fireOkMs = millis();
  } else if (s_state == ST_IDLE) {
    s_state = ST_NOTIFY;
    s_notifyMs = millis();
  } else if ((s_state == ST_NOTIFY || s_state == ST_ESCALATED) &&
             (prevTop == EV_NONE || ev > prevTop)) {
    s_state = ST_NOTIFY;                     // אירוע חשוב יותר קוטע את הקודם
    s_notifyMs = millis();
  }
  render();                                  // הפלטים קודם - ורק אז הדיווח
  uint32_t lat = srcUs ? micros() - srcUs : 0;

  report(F("EVT"), ev);
  if (ev == EV_FIRE) Serial.println(F("EMG,FIRE,ALL_OUTPUTS_ON"));
  if (srcUs && latTag) {
    Serial.print(F("LAT,")); Serial.print(latTag);
    Serial.print(F(",us=")); Serial.println(lat);
  }
  state_lcd_refresh();
}

// state_ack - הדייר אישר בשלט (Power) או ענה (1-5).
// מסירים רק את האירוע העליון ורושמים אותו ביומן עם התשובה.
// אם נשאר אירוע נוסף - מודפס NEXT והמערכת עוברת אליו.
// בחירום: אישור לבד לא משתיק - צריך גם 30 שניות של טמפרטורה תקינה.
uint8_t state_ack(uint8_t reply, uint32_t srcUs) {
  if (s_state == ST_EMERGENCY) {
    s_fireAcked = true;                      // אישור לבד לא משתיק אש שעדיין קיימת
    if (s_fireCond) Serial.println(F("INFO,FIRE_ACK,WAIT_TEMP_NORMAL"));
    else            Serial.println(F("INFO,FIRE_ACK,CLEAR_IN_30S"));
    return ACK_OK;
  }
  if (s_state != ST_NOTIFY && s_state != ST_ESCALATED) return ACK_NO_EVENT;
  uint8_t top = events_top(s_pending);
  if (top == EV_NONE) return ACK_NO_EVENT;

  uint16_t bit = 1u << top;
  bool esc = s_escMask & bit;
  s_pending &= ~bit;
  s_escMask &= ~bit;
  if (top == EV_FIRE_SENSOR) { s_faultAcked = true; s_faultAckMs = millis(); }

  s_state = s_pending ? ST_NOTIFY : ST_IDLE;
  s_notifyMs = millis();
  render();                                  // המנוע והנורית נעצרים כאן
  uint32_t lat = srcUs ? micros() - srcUs : 0;

  log_add(top, LOGF_ACK | (esc ? LOGF_ESCALATED : 0) | ((reply & 7) << 4));
  char tb[9];
  clock_format(tb, clock_now());
  Serial.print(F("ACK,")); Serial.print(events_name(top));
  Serial.print(','); Serial.print(tb);
  if (reply) { Serial.print(F(",REPLY=")); Serial.print(reply_name(reply)); }
  if (esc)   Serial.print(F(",ESCALATED"));
  Serial.println();
  if (srcUs) { Serial.print(F("LAT,ACK,us=")); Serial.println(lat); }
  if (s_pending) report(F("NEXT"), events_top(s_pending));
  state_lcd_refresh();
  return ACK_OK;
}

// כל 100ms: מקטע רטט, הבהוב, ובדיקת הסלמה:
// התראה שלא נענתה 30 שניות -> ESCALATED, נספרת כ'פוספסה' (MISSED).
void state_tick100(uint32_t now) {
  if (s_selftest) { hal_haptic_tick(); selftest_step(); return; }
  hal_haptic_tick();
  if (s_blink && ++s_blinkCnt >= s_blink) {
    s_blinkCnt = 0;
    s_blinkOn = !s_blinkOn;
    apply_rgb();
  }
  if (s_state == ST_NOTIFY && now - s_notifyMs >= ESCALATE_MS) {
    uint8_t top = events_top(s_pending);
    s_state = ST_ESCALATED;
    s_escMask |= (1u << top);
    s_missed++;
    render();
    report(F("ESC"), top);
    state_lcd_refresh();
  }
}

// כל שנייה: תזכורת לגלאי אש מנותק (כל 10 דקות), יציאה מחירום
// (אחרי אישור + 30 שניות תקינות), וסגירת תצוגת היומן אחרי 8 שניות.
void state_tick1s(uint32_t now) {
  if (s_logView >= 0 && (now - s_logViewMs >= LOG_VIEW_MS || s_state != ST_IDLE)) s_logView = -1;
  // תזכורת לגלאי תקול: חוזרת כל 10 דקות אחרי אישור
  if (hal_temp_fault() && s_faultAcked &&
      !(s_pending & (1u << EV_FIRE_SENSOR)) && now - s_faultAckMs >= FAULT_REMIND_MS) {
    s_faultAcked = false;
    state_raise(EV_FIRE_SENSOR, 0, nullptr);
  }
  // יציאה מחירום: אישור + טמפרטורה תקינה במשך 30 שניות
  if (s_state == ST_EMERGENCY && s_fireAcked && !s_fireCond && now - s_fireOkMs >= FIRE_CLEAR_MS) {
    s_pending &= ~(1u << EV_FIRE);
    log_add(EV_FIRE, LOGF_ACK);
    s_state = s_pending ? ST_NOTIFY : ST_IDLE;
    s_notifyMs = now;
    render();
    report(F("CLEAR"), EV_FIRE);
  }
  state_lcd_refresh();
}

// כל שנייה: האם יש אש?
// תנאי: מעל 55 מעלות, או עלייה מהירה תוך 10 שניות.
// מכריזים רק אחרי 3 שניות רצופות - כדי לא להתריע בגלל רעש או מגע רופף.
void state_temp_second() {
  if (!hal_temp_valid()) { s_histN = 0; s_fireCond = false; s_fireCount = 0; return; }
  int16_t c10 = hal_temp_c10();
  s_hist[s_histHead] = c10;
  s_histHead = (s_histHead + 1) % TEMP_HIST_SIZE;
  if (s_histN < TEMP_HIST_SIZE) s_histN++;

  bool cond = (c10 >= FIRE_ABS_C10);
  if (s_histN > 10) {                         // עלייה מהירה: השוואה ל-10 שניות אחורה
    uint8_t old = (s_histHead + TEMP_HIST_SIZE - 1 - 10) % TEMP_HIST_SIZE;
    if (c10 - s_hist[old] >= (int16_t)s_fireRise * 10) cond = true;
  }
  s_fireCond = cond;
  // אש אמיתית מחממת ברציפות: מכריזים רק אחרי FIRE_PERSIST_S שניות רצופות
  if (cond) { if (s_fireCount < 255) s_fireCount++; }
  else      s_fireCount = 0;
  if (cond) {
    s_fireOkMs = millis();
    if (s_fireCount >= FIRE_PERSIST_S && !(s_pending & (1u << EV_FIRE)))
      state_raise(EV_FIRE, micros(), F("FIRE"));
  }
}

// גלאי האש התנתק / חזר: מעלה או מוריד את אירוע 'תקלת גלאי'.
void state_temp_fault(bool on) {
  uint16_t bit = 1u << EV_FIRE_SENSOR;
  if (on) {
    Serial.print(F("FLT,TEMP_SENSOR,adc="));
    Serial.println(hal_temp_adc());
    s_faultAcked = false;
    state_raise(EV_FIRE_SENSOR, 0, nullptr);
  } else {
    Serial.println(F("CLEAR_FLT,TEMP_SENSOR"));
    s_pending &= ~bit;
    s_escMask &= ~bit;
    s_faultAcked = false;
    if ((s_state == ST_NOTIFY || s_state == ST_ESCALATED) && !s_pending) s_state = ST_IDLE;
    render();
    state_lcd_refresh();
  }
}

// שורת STS: מצב, אירועים ממתינים, טמפרטורה, אור, לילה, דריכה,
// שעון מעורר, זמן סיבוב מקסימלי ו-RAM פנוי.
void state_print_status() {
  char hx[5];
  snprintf(hx, sizeof(hx), "%04X", s_pending);
  Serial.print(F("STS,")); print_state_name();
  Serial.print(F(",ev=0x")); Serial.print(hx);
  Serial.print(F(",missed=")); Serial.print(s_missed);
  Serial.print(F(",t="));
  if (hal_temp_fault() || !hal_temp_valid()) Serial.print(F("--"));
  else {
    int16_t c = hal_temp_c10();
    if (c < 0) { Serial.print('-'); c = -c; }
    Serial.print(c / 10); Serial.print('.'); Serial.print(c % 10);
  }
  Serial.print(F(",night="));  Serial.print(ext_night() ? 1 : 0);
  Serial.print(F(",light="));  Serial.print(ext_light());
  Serial.print(F(",armed="));  Serial.print(ext_armed() ? 1 : 0);
  Serial.print(F(",pir="));    Serial.print(hal_pir_read() ? 1 : 0);
  Serial.print(F(",alarm="));
  int16_t al = ext_alarm();
  if (al < 0) Serial.print(F("OFF"));
  else { char b[8]; snprintf(b, sizeof(b), "%02d:%02d", al / 60, al % 60); Serial.print(b); }
  Serial.print(F(",loopMaxUs="));
  Serial.print(g_loopMaxUs);
  Serial.print(F(",ramFree="));
  Serial.println(g_ramMin);
}

// שאלות קצרות על המצב, לשימוש קבצים אחרים.
bool state_is_emergency() { return s_state == ST_EMERGENCY; }
bool state_is_booting()   { return s_state == ST_BOOT || s_selftest; }

// קובע כמה מעלות עלייה תוך 10 שניות נחשבות אש (פקודה FIRE n).
void state_set_fire_rise(uint8_t deg) { s_fireRise = deg; s_histN = 0; }

// מדפיס את היומן ומאפס את מונה ה-MISSED.
void state_show_missed() {
  log_print();
  s_missed = 0;
  state_lcd_refresh();
}

// מקש Menu: לחיצה ראשונה - האירוע האחרון על המסך, כל לחיצה - הקודם לו.
void state_menu_key() {
  if (s_state != ST_IDLE) return;              // בזמן התראה המקש לא מסתיר אותה
  if (s_logView < 0) {                         // לחיצה ראשונה: היומן נפתח, ומודפס גם ל-UART
    s_logView = 0;
    log_print();
    s_missed = 0;
  } else if (++s_logView >= (int8_t)log_count()) {
    s_logView = -1;                            // אחרי הרשומה האחרונה - חזרה למסך הרגיל
  }
  s_logViewMs = millis();
  state_lcd_refresh();
}

// Power בזמן דפדוף ביומן - סוגר את היומן (ולא מאשר אירוע).
bool state_log_view_exit() {
  if (s_logView < 0) return false;
  s_logView = -1;
  state_lcd_refresh();
  return true;
}
