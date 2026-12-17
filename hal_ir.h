// hal_ir.h - הממשק של hal_ir.cpp: רשימת הפונקציות שקבצים אחרים יכולים לקרוא להן.
// HAL: מקלט IR - עטיפה ל-IRremote ותרגום קוד שלט לפעולה
#pragma once
#include <Arduino.h>

enum : uint8_t {
  IRA_NONE = 0, IRA_ACK,
  IRA_REPLY1, IRA_REPLY2, IRA_REPLY3, IRA_REPLY4, IRA_REPLY5,
  IRA_ARM, IRA_LOG, IRA_OTHER
};

void    hal_ir_init();
uint8_t hal_ir_poll(uint8_t *rawCmd);   // מחזירה IRA_xxx
