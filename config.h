// =====================================================================
//  config.h  -  בית שומע
//  כל מספרי הפינים, הספים ומחזורי הזמן מוגדרים כאן בלבד.
//  שכבת האפליקציה לא מכירה מספרי פינים - רק את השמות האלה.
// =====================================================================
#pragma once
#include <Arduino.h>

// ---------------- UART ----------------
#define UART_BAUD            115200UL
#define UART_LINE_MAX        32          // אורך שורת פקודה מקסימלי

// ---------------- פינים ----------------
// D0, D1 שמורים ל-UART
#define PIN_KNOCK            2           // מתג רטט, INT0, FALLING
#define PIN_IR_RX            3           // מקלט IR (IRremote משתמשת ב-Timer2)
#define PIN_BTN_TECH         4           // כפתור "טכנאי"  PCINT20
#define PIN_RGB_R            5           // Timer0 PWM
#define PIN_RGB_G            6           // Timer0 PWM
#define PIN_BTN_URGENT       7           // כפתור "דחוף"   PCINT23
#define PIN_595_LATCH        8           // ST_CP של שני האוגרים (PB0)
#define PIN_RGB_B            9           // Timer1 PWM
#define PIN_MOTOR_EN         10          // L293D EN1, Timer1 PWM (וגם SS - חייב OUTPUT)
#define PIN_595_DATA         11          // MOSI -> DS
#define PIN_PIR              12          // HC-SR501 OUT (MISO - קלט גם כש-SPI פעיל)
#define PIN_595_CLK          13          // SCK  -> SH_CP
#define PIN_THERM            A0
#define PIN_LDR              A1
#define PIN_BTN_PACKAGE      A2          // כפתור "משלוח" PCINT10
#define PIN_BTN_GUEST        A3          // כפתור "אורח"  PCINT11
// A4 = SDA, A5 = SCL  (קבועים בלוח)

// מסכות לפסיקות שינוי פין (קריאה ישירה מ-PINC / PIND)
#define BTN_PORTC_MASK       ((1 << PC2) | (1 << PC3))   // A2, A3
#define BTN_PORTD_MASK       ((1 << PD4) | (1 << PD7))   // D4, D7

// ---------------- שלט IR (נמדד בבדיקה 4, פרוטוקול NEC) ----------------
#define IR_CMD_ACK           0x45        // Power  - אישור
#define IR_CMD_REPLY1        0x0C        // 1 - "אני בא"
#define IR_CMD_REPLY2        0x18        // 2 - "רגע"
#define IR_CMD_REPLY3        0x5E        // 3 - "השאר ליד הדלת"
#define IR_CMD_REPLY4        0x08        // 4 - "לא עכשיו"
#define IR_CMD_REPLY5        0x1C        // 5 - "תודה"
#define IR_CMD_ARM           0x16        // 0 - דריכה (הרחבה)
#define IR_CMD_LOG           0x47        // Menu - "מה פספסתי"

// ---------------- מסך ----------------
#define LCD_I2C_ADDR         0x27        // אם הסורק מצא 0x3F - לשנות כאן
#define LCD_COLS             16
#define LCD_ROWS             2
#define I2C_CLOCK_HZ         400000UL
#define I2C_TIMEOUT_US       3000UL
#define LCD_RETRY_MS         5000UL

// ---------------- מחזורי זמן (ms) ----------------
#define T_MATRIX_ROW_US      1000UL      // שורה כל 1ms => 125Hz
#define T_DEBOUNCE_MS        10UL
#define DEBOUNCE_STABLE_CNT  3           // 3 x 10ms = 30ms יציבות
#define KNOCK_WINDOW_MS      1000UL
#define KNOCK_MASK_MS        500UL       // התעלמות מנקישות בזמן רטט ועוד חצי שנייה אחריו
#define T_PIR_MS             50UL
#define T_HAPTIC_SLOT_MS     100UL       // 16 מקטעים = 1.6 שניות
#define T_THERM_MS           250UL
#define T_LDR_MS             1000UL
#define T_CLOCK_MS           1000UL
#define T_HEARTBEAT_MS       5000UL
#define ESCALATE_MS          30000UL
#define FIRE_CLEAR_MS        30000UL
#define BTN_STUCK_MS         10000UL
#define LOG_VIEW_MS          8000UL      // יומן על המסך נסגר אחרי 8 שניות בלי לחיצה
#define FAULT_REMIND_MS      600000UL    // תזכורת לגלאי תקול: 10 דקות

// ---------------- ספים ----------------
#define THERM_ADC_MIN_OK     20
#define THERM_ADC_MAX_OK     1003
#define THERM_FAULT_COUNT    3           // 3 קריאות = 750ms
#define THERM_JUMP_ADC       60          // קפיצה מעל 60 בין דגימות (~5 מעלות ב-250ms) = מגע רופף
#define THERM_B              3950.0
#define THERM_R0             10000.0
#define THERM_T0_K           298.15
#define FIRE_ABS_C10         550         // 55.0 מעלות - סף מוחלט (עשיריות)
#define FIRE_RISE_DEFAULT    5           // מעלות ב-10 שניות (פקודת FIRE n)
#define FIRE_PERSIST_S       3           // התנאי חייב להתקיים 3 שניות ברצף (נגד מגע רופף)
// LDR בצד התחתון של המחלק: חושך = ערך גבוה. נמדד: ~380 באור חדר
#define LDR_NIGHT_ON         750         // מעל זה 3 שניות = לילה
#define LDR_NIGHT_OFF        650         // מתחת לזה 3 שניות = יום (היסטרזיס)
#define PIR_WARMUP_MS        60000UL     // חיישן התנועה מתייצב דקה אחרי הדלקה
#define ARM_DELAY_MS         10000UL     // 10 שניות להתרחק אחרי דריכה

// ---------------- עוצמות ----------------
#define MOTOR_PWM_NORMAL     255         // מלא: ב-178 פולסים קצרים לא הניעו את המנוע דרך ה-L293D
#define MOTOR_PWM_FULL       255
// הסלמה וחירום: 1.2 שניות רטט מלא ו-0.4 שניות שקט.
// הרעש החשמלי של המנוע חוסם את מקלט ה-IR; חלון השקט מאפשר לאשר בשלט.
#define HAPTIC_URGENT_PATTERN 0xFFF0
#define RGB_NIGHT_PCT        20

// ---------------- מאגרים ----------------
#define LOG_SIZE             16
#define TEMP_HIST_SIZE       16
