// ====================================================================
//  hal_ir.cpp  -  מקלט השלט (שכבת חומרה)
//
//  מקבל קוד NEC מהשלט (ספריית IRremote, פין D3)
//  ומתרגם אותו לפעולה: Power=אישור, 1-5=תשובות, 0=דריכה, Menu=יומן.
//  שאר הקוד לא יודע מה הקודים של השלט - רק את שם הפעולה.
// ====================================================================

// IRremote.hpp מכילה גם מימוש, ולכן נכללת בקובץ אחד בלבד בפרויקט.
// Arduino.h חייב להיכלל לפניה: בקובץ cpp הסביבה לא מוסיפה אותו אוטומטית.
#include <Arduino.h>
#include <IRremote.hpp>
#include "hal_ir.h"
#include "config.h"

// מפעיל את מקלט השלט (בלי הבהוב לד המשוב של הספרייה).
void hal_ir_init() {
  // DISABLE_LED_FEEDBACK: אחרת הספרייה מהבהבת ב-D13, שהוא SCK של המטריצה
  IrReceiver.begin(PIN_IR_RX, DISABLE_LED_FEEDBACK);
}

// בודק אם הגיע קוד מהשלט ומתרגם אותו לפעולה (IRA_*).
// קוד חוזר (החזקת מקש) - מתעלמים. מקש לא מוכר מסומן IRA_OTHER ולא עושה כלום.
uint8_t hal_ir_poll(uint8_t *rawCmd) {
  if (!IrReceiver.decode()) return IRA_NONE;
  uint8_t act = IRA_NONE;
  IRData &d = IrReceiver.decodedIRData;
  if (d.protocol == NEC && !(d.flags & IRDATA_FLAGS_IS_REPEAT)) {
    uint8_t c = (uint8_t)d.command;
    *rawCmd = c;
    switch (c) {
      case IR_CMD_ACK:    act = IRA_ACK;    break;
      case IR_CMD_REPLY1: act = IRA_REPLY1; break;
      case IR_CMD_REPLY2: act = IRA_REPLY2; break;
      case IR_CMD_REPLY3: act = IRA_REPLY3; break;
      case IR_CMD_REPLY4: act = IRA_REPLY4; break;
      case IR_CMD_REPLY5: act = IRA_REPLY5; break;
      case IR_CMD_ARM:    act = IRA_ARM;    break;
      case IR_CMD_LOG:    act = IRA_LOG;    break;
      default:            act = IRA_OTHER;  break;
    }
  }
  IrReceiver.resume();
  return act;
}
