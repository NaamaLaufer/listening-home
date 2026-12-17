// app_log.h - הממשק של app_log.cpp: רשימת הפונקציות שקבצים אחרים יכולים לקרוא להן.
// אפליקציה: יומן אירועים במאגר מעגלי של 16 רשומות (96 בתים)
#pragma once
#include <Arduino.h>

#define LOGF_ACK        0x01
#define LOGF_ESCALATED  0x02
// ביטים 4-6: קוד התשובה למבקר (0 = בלי תשובה)

void log_add(uint8_t type, uint8_t flags);
void    log_print();
uint8_t log_count();
// i = 0 הוא האירוע האחרון, 1 הקודם לו וכן הלאה
bool    log_get(uint8_t i, uint32_t *t, uint8_t *type, uint8_t *flags);
