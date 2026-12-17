// app_uart.h - הממשק של app_uart.cpp: רשימת הפונקציות שקבצים אחרים יכולים לקרוא להן.
// אפליקציה: קריאת שורה מה-UART, פענוח ובדיקת פקודות - בלי String ובלי sscanf
#pragma once
#include <Arduino.h>

void uart_poll();
