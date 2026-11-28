#include "buzzer.h"

#include <Arduino.h>

#include "config.h"

// ============================================================================
// buzzer.cpp - xem giai thich day du va lich su loi trong buzzer.h.
//
// TOAN BO kien thuc ve "keu nghia la muc dien nao" nam trong DUNG file nay.
// Cho nao khac trong chuong trinh chi duoc goi buzzer_on() / buzzer_off().
// ============================================================================

// Muc dien lam coi KEU va muc lam coi IM.
// Voi coi dau nguoc cuc (BUZZER_ACTIVE_LOW = true): keu o LOW, im o HIGH.
static inline uint8_t mucKeu() { return BUZZER_ACTIVE_LOW ? LOW  : HIGH; }
static inline uint8_t mucIm()  { return BUZZER_ACTIVE_LOW ? HIGH : LOW;  }

void buzzer_begin() {
  pinMode(PIN_BUZZER, OUTPUT);
  // Dat ve trang thai IM NGAY LAP TUC.
  // LOI DA GAP: truoc day setup() dat chan ve LOW voi y dinh "tat coi", nhung
  // vi coi dau nguoc cuc nen LOW chinh la muc KEU -> coi ru len tu luc cap dien
  // va khong bao gio tat.
  digitalWrite(PIN_BUZZER, mucIm());
}

void buzzer_on() {
  if (BUZZER_NEEDS_TONE) {
    // Coi THU DONG: can xung vuong moi rung ra tieng.
    tone(PIN_BUZZER, BUZZER_FREQ_HZ);
  } else {
    // Coi CHU DONG: chi can dat dung muc dien.
    pinMode(PIN_BUZZER, OUTPUT);
    digitalWrite(PIN_BUZZER, mucKeu());
  }
}

void buzzer_off() {
  if (BUZZER_NEEDS_TONE) {
    noTone(PIN_BUZZER);
  }
  // pinMode() PHAI goi sau noTone(): tren ESP32, tone() dieu khien chan qua bo
  // tao xung phan cung LEDC, va noTone() khong phai luc nao cung nha chan ve che
  // do GPIO thuong. Khong gianh lai chan thi digitalWrite() ben duoi vo tac dung.
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, mucIm());
}
