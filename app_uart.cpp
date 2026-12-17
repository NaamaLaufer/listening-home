// ====================================================================
//  app_uart.cpp  -  פקודות טקסט מהמחשב (שכבת אפליקציה)
//
//  פקודות: STATUS, LOG, ACK, TIME, ALARM, NIGHT, ARM, DISARM, SIM, FIRE, SELFTEST, HELP.
//  התווים נאספים למערך בגודל קבוע (בלי String, כדי לא לפצל את הזיכרון).
//  כל פקודה נבדקת: תחביר, טווח ואורך. שגיאה -> ERR עם סיבה, ושום דבר לא משתנה.
// ====================================================================

#include "app_uart.h"
#include "config.h"
#include "app_state.h"
#include "app_events.h"
#include "app_clock.h"
#include "app_ext.h"

extern uint32_t g_loopMaxUs;

static char    s_buf[UART_LINE_MAX + 1];
static uint8_t s_len = 0;
static bool    s_over = false;

// תשובות קבועות: OK, או ERR עם קוד השגיאה.
static void ok()                                    { Serial.println(F("OK")); }
static void err(const __FlashStringHelper *code)    { Serial.print(F("ERR ")); Serial.println(code); }

static bool is_digit(char c) { return c >= '0' && c <= '9'; }

// שתי ספרות -> מספר, או -1
// ממיר שתי ספרות למספר (למשל "07" -> 7), או 1- אם זה לא ספרות.
static int8_t two_digits(const char *p) {
  if (!is_digit(p[0]) || !is_digit(p[1])) return -1;
  return (p[0] - '0') * 10 + (p[1] - '0');
}

// handle - מפענח פקודה אחת: מפריד בין שם הפקודה לפרמטר,
// בודק כל פרמטר מול הטווח החוקי, ומבצע. כל שגיאה -> ERR וסיבה.
static void handle(char *line) {
  char *arg = strchr(line, ' ');
  if (arg) *arg++ = 0;                       // line = פקודה, arg = שאר השורה

  if (!strcmp_P(line, PSTR("STATUS"))) {
    if (arg) { err(F("BAD_ARG")); return; }
    state_print_status();
    g_loopMaxUs = 0;                         // מדידה חדשה מכאן והלאה
    ok();
  } else if (!strcmp_P(line, PSTR("LOG"))) {
    if (arg) { err(F("BAD_ARG")); return; }
    state_show_missed();
    ok();
  } else if (!strcmp_P(line, PSTR("ACK"))) {
    if (arg) { err(F("BAD_ARG")); return; }
    if (state_ack(0, 0) == ACK_NO_EVENT) err(F("NO_EVENT"));
    else ok();
  } else if (!strcmp_P(line, PSTR("TIME"))) {
    // בדיוק HH:MM:SS - 8 תווים, כל ספרה נבדקת מול הטווח
    if (!arg || strlen(arg) != 8 || arg[2] != ':' || arg[5] != ':') { err(F("BAD_ARG")); return; }
    int8_t h = two_digits(arg), m = two_digits(arg + 3), s = two_digits(arg + 6);
    if (h < 0 || h > 23 || m < 0 || m > 59 || s < 0 || s > 59) { err(F("BAD_ARG")); return; }
    clock_set((uint32_t)h * 3600UL + (uint32_t)m * 60UL + s);
    state_lcd_refresh();
    ok();
  } else if (!strcmp_P(line, PSTR("FIRE"))) {
    // מספר שלם 1..20
    if (!arg) { err(F("BAD_ARG")); return; }
    uint8_t n = strlen(arg);
    int v = -1;
    if (n == 1 && is_digit(arg[0])) v = arg[0] - '0';
    else if (n == 2) v = two_digits(arg);
    if (v < 1 || v > 20) { err(F("BAD_ARG")); return; }
    state_set_fire_rise((uint8_t)v);
    ok();
  } else if (!strcmp_P(line, PSTR("SELFTEST"))) {
    if (arg) { err(F("BAD_ARG")); return; }
    if (state_is_emergency()) { err(F("BUSY")); return; }
    ok();
    state_selftest_start();
  } else if (!strcmp_P(line, PSTR("SIM"))) {
    if (!arg) { err(F("BAD_ARG")); return; }
    int8_t ev = events_from_name(arg);
    if (ev < 0) { err(F("BAD_ARG")); return; }
    ok();
    state_raise((uint8_t)ev, 0, nullptr);
  } else if (!strcmp_P(line, PSTR("NIGHT"))) {
    // NIGHT ON | OFF | AUTO
    if      (arg && !strcmp_P(arg, PSTR("ON")))   ext_set_night_mode(NIGHT_FORCE_ON);
    else if (arg && !strcmp_P(arg, PSTR("OFF")))  ext_set_night_mode(NIGHT_FORCE_OFF);
    else if (arg && !strcmp_P(arg, PSTR("AUTO"))) ext_set_night_mode(NIGHT_AUTO);
    else { err(F("BAD_ARG")); return; }
    ok();
  } else if (!strcmp_P(line, PSTR("ALARM"))) {
    // ALARM HH:MM | OFF
    if (arg && !strcmp_P(arg, PSTR("OFF"))) { ext_set_alarm(-1); ok(); return; }
    if (!arg || strlen(arg) != 5 || arg[2] != ':') { err(F("BAD_ARG")); return; }
    int8_t h = two_digits(arg), m = two_digits(arg + 3);
    if (h < 0 || h > 23 || m < 0 || m > 59) { err(F("BAD_ARG")); return; }
    ext_set_alarm(h * 60 + m);
    ok();
  } else if (!strcmp_P(line, PSTR("ARM"))) {
    if (arg) { err(F("BAD_ARG")); return; }
    ext_arm(true);
    ok();
  } else if (!strcmp_P(line, PSTR("DISARM"))) {
    if (arg) { err(F("BAD_ARG")); return; }
    ext_arm(false);
    ok();
  } else if (!strcmp_P(line, PSTR("HELP"))) {
    Serial.println(F("CMDS: STATUS LOG ACK TIME hh:mm:ss FIRE n SELFTEST SIM ev"));
    Serial.println(F("      NIGHT on|off|auto ALARM hh:mm|off ARM DISARM"));
    ok();
  } else {
    err(F("CMD_UNKNOWN"));
  }
}

// אוסף תווים מה-Serial עד סוף שורה.
// שורה ארוכה מדי -> ERR TOO_LONG, והמאגר אף פעם לא גולש.
// אותיות קטנות הופכות לגדולות, כך ש-status ו-STATUS זהים.
void uart_poll() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r') continue;
    if (c == '\n') {
      s_buf[s_len] = 0;
      if (s_over)     err(F("TOO_LONG"));    // מה שמעבר למגבלה נזרק עד סוף השורה
      else if (s_len) handle(s_buf);
      s_len = 0;
      s_over = false;
      continue;
    }
    if (s_len < UART_LINE_MAX) s_buf[s_len++] = (c >= 'a' && c <= 'z') ? c - 32 : c;
    else s_over = true;                      // המאגר לעולם לא גולש
  }
}
