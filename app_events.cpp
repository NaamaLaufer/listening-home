// ====================================================================
//  app_events.cpp  -  טבלת האירועים והעדיפויות (שכבת אפליקציה)
//
//  לכל אירוע: צבע, דפוס רטט, הבהוב, ושמות להדפסה ולמסך.
//  כל אירוע הוא ביט במסכה של 16 ביט. ביט גבוה = חשוב יותר.
//  סדר מהנמוך לגבוה: שעון מעורר, נקישה, משלוח, טכנאי, אורח,
//  דחוף, תנועה, תקלת גלאי אש, אש.
//  הטבלה שמורה ב-Flash (PROGMEM) כדי לחסוך RAM.
// ====================================================================

#include "app_events.h"

// צבע (3 בתים) + דפוס (2 בתים) + הבהוב (בית) לכל אירוע, ב-Flash
static const EventInfo EV_TABLE[EV_COUNT] PROGMEM = {
  /* ALARM       */ {255,  60,   0, 0xFF00, 0},
  /* KNOCK       */ {  0, 255, 255, 0x9200, 0},
  /* PACKAGE     */ {  0, 255,   0, 0xA000, 0},
  /* TECH        */ {255, 160,   0, 0xCCC0, 0},
  /* GUEST       */ {  0,   0, 255, 0xFC00, 0},
  /* URGENT      */ {255, 255, 255, 0xEEEE, 2},
  /* MOTION      */ {160,   0, 255, 0xCCCC, 0},
  /* FIRE_SENSOR */ {255,   0,   0, 0xF0F0, 5},
  /* FIRE        */ {255,   0,   0, 0xFFFF, 1},
};

static const char N0[] PROGMEM = "ALARM";
static const char N1[] PROGMEM = "KNOCK";
static const char N2[] PROGMEM = "PACKAGE";
static const char N3[] PROGMEM = "TECH";
static const char N4[] PROGMEM = "GUEST";
static const char N5[] PROGMEM = "URGENT";
static const char N6[] PROGMEM = "MOTION";
static const char N7[] PROGMEM = "FIRE_SENSOR";
static const char N8[] PROGMEM = "FIRE";
static const char *const EV_NAMES[EV_COUNT] PROGMEM = {N0, N1, N2, N3, N4, N5, N6, N7, N8};

// המסך תומך רק בתווים לטיניים
static const char L0[] PROGMEM = "WAKE UP";
static const char L1[] PROGMEM = "KNOCK";
static const char L2[] PROGMEM = "PACKAGE";
static const char L3[] PROGMEM = "TECHNICIAN";
static const char L4[] PROGMEM = "GUEST";
static const char L5[] PROGMEM = "URGENT!";
static const char L6[] PROGMEM = "MOTION!";
static const char L7[] PROGMEM = "NO FIRE DT";
static const char L8[] PROGMEM = "FIRE!";
static const char *const EV_LCD[EV_COUNT] PROGMEM = {L0, L1, L2, L3, L4, L5, L6, L7, L8};

static const char R0[] PROGMEM = "NONE";
static const char R1[] PROGMEM = "COMING";
static const char R2[] PROGMEM = "WAIT";
static const char R3[] PROGMEM = "LEAVE";
static const char R4[] PROGMEM = "NOT_NOW";
static const char R5[] PROGMEM = "THANKS";
static const char *const REPLY_NAMES[6] PROGMEM = {R0, R1, R2, R3, R4, R5};

// מעתיקה את פרטי האירוע מה-Flash ל-RAM.
void events_get(uint8_t ev, EventInfo *out) {
  memcpy_P(out, &EV_TABLE[ev], sizeof(EventInfo));
}

// מוצאת את האירוע החשוב ביותר שממתין:
// סורקת את הביטים מהגבוה לנמוך ומחזירה את הראשון שדולק.
uint8_t events_top(uint16_t mask) {
  for (int8_t b = EV_COUNT - 1; b >= 0; --b)
    if (mask & (1u << b)) return b;
  return EV_NONE;
}

// מתרגמת שם (למשל PACKAGE) למספר אירוע - בשביל הפקודה SIM.
int8_t events_from_name(const char *s) {
  for (uint8_t i = 0; i < EV_COUNT; i++)
    if (strcmp_P(s, (PGM_P)pgm_read_word(&EV_NAMES[i])) == 0) return i;
  return -1;
}

// שם האירוע להדפסה ב-UART.
const __FlashStringHelper *events_name(uint8_t ev) {
  return (const __FlashStringHelper *)pgm_read_word(&EV_NAMES[ev]);
}

// שם האירוע הקצר למסך (עד 10 תווים).
PGM_P events_lcd(uint8_t ev) { return (PGM_P)pgm_read_word(&EV_LCD[ev]); }

// שם התשובה של הדייר: COMING, WAIT, LEAVE, NOT_NOW, THANKS.
const __FlashStringHelper *reply_name(uint8_t r) {
  if (r > 5) r = 0;
  return (const __FlashStringHelper *)pgm_read_word(&REPLY_NAMES[r]);
}
