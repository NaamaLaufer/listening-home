// ====================================================================
//  beit_shomea.ino  -  הקובץ הראשי של בית שומע
//
//  מערכת התראות לחירשים וכבדי שמיעה: כל צליל בבית (פעמון, נקישה, אש)
//  הופך לאור צבעוני, לרטט ולטקסט על המסך. הדייר עונה בשלט.
//
//  מבנה הקוד בשתי שכבות:
//    hal_*  - שכבת החומרה: קוראת כפתורים וחיישנים, מדליקה נורית ומנוע.
//    app_*  - שכבת האפליקציה: מחליטה מה לעשות (מצבים, עדיפויות, יומן).
//    config.h - כל מספרי הפינים, הספים והזמנים במקום אחד.
//
//  עיקרון מרכזי: אין delay() בשום מקום. הלולאה רצה כל הזמן,
//  וכל משימה רצה בקצב שלה לפי millis() (כמו כמה שעוני עצר).
//  כך אף אירוע לא מתפספס, וזמן הסיבוב המקסימלי הוא כ-3ms.
// ====================================================================

// =====================================================================
//  בית שומע - מערכת התראות לחירשים וכבדי שמיעה
//  גרסה מלאה: כפתורים, נקישה, נורית, רטט, מסך, שלט, UART, גלאי אש עם
//  עדיפויות, תקלות (גלאי מנותק / רועש, כפתור תקוע, מסך), יומן,
//  ומההרחבות: מצב לילה, שעון מעורר, דריכה עם חיישן תנועה.
//
//  הלולאה הראשית לא קוראת ל-delay(). כל משימה רצה כשעבר הזמן שלה.
//  ספריות: IRremote 4.x, LiquidCrystal_I2C (Frank de Brabander), Wire
// =====================================================================
#include "config.h"
#include "hal_buttons.h"
#include "hal_knock.h"
#include "hal_ir.h"
#include "hal_outputs.h"
#include "hal_lcd.h"
#include "hal_sensors.h"
#include "app_events.h"
#include "app_state.h"
#include "app_clock.h"
#include "app_uart.h"
#include "app_ext.h"

uint32_t g_loopMaxUs = 0;            // הסיבוב הארוך ביותר מאז STATUS האחרון
int      g_ramMin    = 32767;        // ה-RAM הפנוי הנמוך ביותר שנמדד

static const uint8_t BTN_TO_EV[BTN_COUNT] = { EV_PACKAGE, EV_GUEST, EV_TECH, EV_URGENT };
static const char BN0[] PROGMEM = "PACKAGE";
static const char BN1[] PROGMEM = "GUEST";
static const char BN2[] PROGMEM = "TECH";
static const char BN3[] PROGMEM = "URGENT";
static const char *const BTN_NAMES[BTN_COUNT] PROGMEM = {BN0, BN1, BN2, BN3};

// המרחק בין ראש ה-Stack לסוף המשתנים הסטטיים (אין Heap - אין malloc ואין String)
extern int __heap_start, *__brkval;
// כמה RAM פנוי: המרחק בין סוף הערימה (heap) לראש המחסנית (stack).
// מודפס בשורת הסטטוס כדי להראות שאין דליפת זיכרון.
static int free_ram() {
  int v;
  return (int)&v - (__brkval == 0 ? (int)&__heap_start : (int)__brkval);
}

static uint32_t tDebounce = 0, tSlot = 0, tTherm = 0, tSec = 0, tBeat = 0, tPir = 0;

// setup - רץ פעם אחת בהדלקה:
// מאתחל את כל החומרה, מדפיס את הגרסה ומתחיל בדיקה עצמית
// (אדום, ירוק, כחול, רטט קצר) לפני שהמערכת מוכנה.
void setup() {
  hal_haptic_init();                 // ראשון: מוודא שהמנוע כבוי
  hal_rgb_init();
  Serial.begin(UART_BAUD);
  Serial.println(F("BEIT SHOMEA v0.8.2 full"));
  hal_buttons_init();
  hal_knock_init();
  hal_ir_init();
  hal_sensors_init();
  hal_lcd_init();
  if (!hal_lcd_ok()) Serial.println(F("FLT,LCD"));
  clock_init();
  state_init();                      // BOOT + בדיקה עצמית
  uint32_t now = millis();
  tDebounce = tSlot = tTherm = tSec = tBeat = tPir = now;
}

// loop - הלולאה הראשית. רצה אלפי פעמים בשנייה, בלי לחכות אף פעם.
// בכל סיבוב: שלט, פקודות, ותו אחד למסך.
// כל משימה אחרת רצה רק כשעבר הזמן שלה (10ms / 50ms / 100ms / 250ms / 1s).
void loop() {
  uint32_t t0 = micros();
  uint32_t now = millis();

  // ---- בכל סיבוב: שלט, UART ופעולת מסך אחת ----
  uint8_t raw;
  uint8_t act = hal_ir_poll(&raw);
  if (act != IRA_NONE) {
    uint32_t irUs = micros();
    if (act == IRA_ACK) {
      if (state_log_view_exit()) {}                // Power סוגר את היומן
      else if (state_ack(0, irUs) == ACK_NO_EVENT) Serial.println(F("INFO,IR_ACK,NO_EVENT"));
    } else if (act >= IRA_REPLY1 && act <= IRA_REPLY5) {
      state_ack(act - IRA_REPLY1 + 1, irUs);       // תשובה = גם אישור
    } else if (act == IRA_LOG) {
      state_menu_key();                            // Menu: דפדוף ביומן על המסך
    } else if (act == IRA_ARM) {
      ext_toggle_arm();                            // מקש 0: דריכה / ביטול
    }
  }
  uart_poll();
  hal_lcd_tick();

  // ---- כל 10ms: כפתורים ונקישה ----
  if (now - tDebounce >= T_DEBOUNCE_MS) {
    tDebounce = now;
    uint32_t pressUs;
    uint8_t m = hal_buttons_poll(now, &pressUs);
    for (uint8_t i = 0; i < BTN_COUNT; i++)
      if (m & (1 << i)) state_raise(BTN_TO_EV[i], pressUs, F("BTN"));

    uint8_t st = hal_buttons_take_stuck();
    uint8_t un = hal_buttons_take_unstuck();
    for (uint8_t i = 0; i < BTN_COUNT; i++) {
      if (st & (1 << i)) { Serial.print(F("FLT,BTN_STUCK,"));       Serial.println((const __FlashStringHelper *)pgm_read_word(&BTN_NAMES[i])); }
      if (un & (1 << i)) { Serial.print(F("CLEAR_FLT,BTN_STUCK,")); Serial.println((const __FlashStringHelper *)pgm_read_word(&BTN_NAMES[i])); }
    }

    uint32_t knockUs;
    bool knockMute = hal_haptic_busy(now) || state_is_booting();
    if (hal_knock_poll(now, &knockUs, knockMute)) state_raise(EV_KNOCK, knockUs, F("KNOCK"));
  }

  // ---- כל 50ms: חיישן תנועה ----
  if (now - tPir >= T_PIR_MS) {
    tPir = now;
    ext_tick50(now);
  }

  // ---- כל 100ms: מקטע רטט, הבהוב, הסלמה ----
  if (now - tSlot >= T_HAPTIC_SLOT_MS) {
    tSlot = now;
    state_tick100(now);
  }

  // ---- כל 250ms: דגימת תרמיסטור ----
  if (now - tTherm >= T_THERM_MS) {
    tTherm = now;
    bool second;
    uint8_t ch = hal_temp_sample(&second);
    if (ch == 1) state_temp_fault(true);
    if (ch == 2) state_temp_fault(false);
    if (second) state_temp_second();
  }

  // ---- כל שנייה: שעון, מסך, RAM ----
  if (now - tSec >= T_CLOCK_MS) {
    tSec = now;
    uint8_t lc = hal_lcd_check(now);
    if (lc == 1) Serial.println(F("FLT,LCD"));
    if (lc == 2) Serial.println(F("CLEAR_FLT,LCD"));
    ext_tick1s(now);
    state_tick1s(now);
    int fr = free_ram();
    if (fr < g_ramMin) g_ramMin = fr;
  }

  // ---- כל 5 שניות: דופק לב ----
  if (now - tBeat >= T_HEARTBEAT_MS) {
    tBeat = now;
    state_print_status();
  }

  uint32_t dt = micros() - t0;
  if (dt > g_loopMaxUs) g_loopMaxUs = dt;
}
