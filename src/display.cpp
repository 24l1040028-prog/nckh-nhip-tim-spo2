#include "display.h"

#include <math.h>
#include <string.h>

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#include "config.h"

// ============================================================================
// display.cpp - xem bo cuc trong display.h.
//
// Bo dem khung hinh (1024 byte) do thu vien Adafruit cap phat MOT LAN trong
// display_begin(). KHONG co cap phat dong nao trong vong lap.
//
// SUA 10/09/2026: bo do thi song PPG o day man hinh theo yeu cau cua nhom.
// Nho vay hai con so chinh duoc phong to gap ruoi (co chu 3 thay vi 2), nhin
// tu xa doc duoc. Cung tiet kiem 512 byte bo dem song va bot ~25 dong ve.
// ============================================================================

static Adafruit_SSD1306 oled(OLED_WIDTH, OLED_HEIGHT, &Wire, -1);
static bool     s_ready      = false;
static uint32_t s_lastDrawMs = 0;
static bool     s_blinkOn    = false;

// Dang hien so hay dang hien "--". Bien nay nho trang thai giua cac lan ve, de
// lam NGUONG CO DO TRE: bat dau hien khi SQI vuot len tren SQI_MIN_TO_SHOW, va
// chi quay ve "--" khi SQI tut xuong duoi SQI_HIDE_BELOW (thap hon). Neu dung
// chung mot nguong thi gia tri dao dong quanh nguong do se lam so chop tat.
// PHAI xoa ve false khi mat ngon tay - neu khong, lan dat tay ke tiep se hien
// ngay so CU cua lan truoc.
static bool s_showing = false;

// --- TRANG THAI NGU CUA MAN HINH (them 16/10/2026) ---
// s_lastFingerMs = lan gan nhat THAY ngon tay. Khoi tao bang 0 nghia la "chua
// thay lan nao"; display_update() se dat moc that o lan goi dau tien.
static bool     s_asleep       = false;
static uint32_t s_lastFingerMs = 0;

bool display_begin() {
  // Tham so cuoi = false: Wire.begin() da duoc goi trong sensors_begin() roi,
  // khong goi lai keo reset lai bus.
  s_ready = oled.begin(SSD1306_SWITCHCAPVCC, ADDR_OLED, true, false);
  if (!s_ready) return false;

  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);
  oled.setTextSize(1);
  oled.display();
  return true;
}

void display_showMessage(const char *line1, const char *line2) {
  if (!s_ready) return;
  // Goi ham nay nghia la CO viec can bao cho nguoi dung thay - danh thuc man
  // hinh neu no dang ngu, neu khong thi ve xong ma khong ai nhin thay gi.
  display_wake();
  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setCursor(0, 20);
  oled.println(line1);
  if (line2 != nullptr) {
    oled.setCursor(0, 34);
    oled.println(line2);
  }
  oled.display();
}

// Ve mot so CO CHU 3 (to gap ruoi truoc day). Neu value <= 0 thi ve "--".
// Can phai theo LE PHAI de so 2 chu so va 3 chu so khong nhay qua nhay lai.
static void drawBigValue(int16_t xRight, int16_t y, float value) {
  oled.setTextSize(3);
  char buf[6];
  if (value > 0.0f) {
    int v = (int)lroundf(value);
    if (v > 999) v = 999;
    snprintf(buf, sizeof(buf), "%d", v);
  } else {
    snprintf(buf, sizeof(buf), "--");
  }
  // Co chu 3: moi ky tu rong 18 pixel (6 x 3).
  int16_t rong = (int16_t)(strlen(buf) * 18);
  oled.setCursor(xRight - rong, y);
  oled.print(buf);
}

// Ve so vach tin cay. Moi vach cao dan len - nhin la hieu ngay khong can doc chu.
static void drawConfidenceBars(int16_t x0, int16_t yBase, uint8_t confidence) {
  for (uint8_t i = 0; i < 3; i++) {
    int16_t h = (int16_t)(4 + i * 4);
    int16_t x = x0 + (int16_t)(i * 5);
    int16_t y = yBase - h;
    if (i < confidence) {
      oled.fillRect(x, y, 3, h, SSD1306_WHITE);
    } else {
      oled.drawRect(x, y, 3, h, SSD1306_WHITE);
    }
  }
}

// Man hinh canh bao: khung day nhap nhay + ly do o giua. Uu tien tuyet doi,
// che het moi thu khac de khong the bo qua duoc.
static void drawAlarm(const Readings *r) {
  oled.clearDisplay();

  if (s_blinkOn) {
    oled.fillRect(0, 0, OLED_WIDTH, OLED_HEIGHT, SSD1306_WHITE);
    oled.setTextColor(SSD1306_BLACK);
  } else {
    oled.drawRect(0, 0, OLED_WIDTH, OLED_HEIGHT, SSD1306_WHITE);
    oled.drawRect(1, 1, OLED_WIDTH - 2, OLED_HEIGHT - 2, SSD1306_WHITE);
    oled.setTextColor(SSD1306_WHITE);
  }

  oled.setTextSize(2);
  oled.setCursor(10, 8);
  oled.print(F("CANH BAO"));

  oled.setTextSize(1);
  oled.setCursor(10, 32);
  oled.print(r->alarmReason);

  oled.setCursor(10, 46);
  oled.print(F("HR "));
  if (r->bpm > 0.0f) oled.print((int)lroundf(r->bpm)); else oled.print(F("--"));
  oled.print(F("  O2 "));
  if (r->spo2 > 0.0f) oled.print((int)lroundf(r->spo2)); else oled.print(F("--"));

  oled.setTextColor(SSD1306_WHITE);  // tra lai mac dinh cho lan ve sau
  oled.display();
}

void display_sleep() {
  if (!s_ready || s_asleep) return;
  oled.ssd1306_command(SSD1306_DISPLAYOFF);
  s_asleep = true;
}

void display_wake() {
  if (!s_ready || !s_asleep) return;
  oled.ssd1306_command(SSD1306_DISPLAYON);
  s_asleep = false;
  // Noi dung trong bo dem khung hinh KHONG mat khi tat man, nen bat len la hien
  // lai dung anh cu. Ep ve lai ngay o lan goi toi bang cach lui moc thoi gian,
  // de nguoi dung khong kip thay anh cu cua lan do truoc.
  s_lastDrawMs = millis() - DISPLAY_INTERVAL_MS;
}

bool display_isAsleep() {
  return s_asleep;
}

void display_update(const Readings *r) {
  if (!s_ready) return;

  uint32_t now = millis();

  // ==========================================================================
  // QUAN LY NGU / THUC - chay TRUOC phep gian nhip ve ben duoi, de khi dat
  // ngon tay thi man hinh bat len NGAY o vong loop ke tiep, khong phai cho het
  // DISPLAY_INTERVAL_MS.
  // ==========================================================================
  if (r->finger || r->alarming) {
    // Co ngon tay, hoac dang bao dong (bao dong thi BAT BUOC phai nhin thay).
    s_lastFingerMs = now;
    display_wake();
  } else {
    if (s_lastFingerMs == 0) s_lastFingerMs = now;   // moc dau tien sau khi bat may
    if ((now - s_lastFingerMs) >= DISPLAY_SLEEP_AFTER_MS) {
      display_sleep();
    }
  }
  if (s_asleep) return;   // dang ngu thi khong ve gi ca - bo luon 23 ms day I2C

  if (now - s_lastDrawMs < DISPLAY_INTERVAL_MS) return;
  s_lastDrawMs = now;
  s_blinkOn = !s_blinkOn;

  // --- Canh bao an toan chiem toan man hinh ---
  if (r->alarming) {
    drawAlarm(r);
    return;
  }

  oled.clearDisplay();

  // --- Chua dat ngon tay ---
  if (!r->finger) {
    s_showing = false;  // xoa co, neu khong lan dat tay sau se hien ngay so cu
    oled.setTextSize(2);
    oled.setCursor(6, 16);
    oled.println(F("Dat"));
    oled.setCursor(6, 38);
    oled.println(F("ngon tay"));
    oled.display();
    return;
  }

  // --- Quyet dinh hien so hay hien "--", CO DO TRE (hysteresis) ---
  // Hai nguong khac nhau: bat dau hien khi vuot SQI_MIN_TO_SHOW, chi tat khi
  // tut duoi SQI_HIDE_BELOW. Dung chung mot nguong thi so se chop tat lien tuc.
  if (s_showing) {
    if (r->sqi < SQI_HIDE_BELOW) s_showing = false;
  } else {
    if (r->sqi >= SQI_MIN_TO_SHOW) s_showing = true;
  }
  bool lowQuality = !s_showing;

  // ==========================================================================
  // DONG 1 (y = 0..23): NHIP TIM
  // ==========================================================================
  oled.setTextSize(1);
  oled.setCursor(0, 8);
  oled.print(F("HR"));
  drawBigValue(88, 0, lowQuality ? 0.0f : r->bpm);
  oled.setTextSize(1);
  oled.setCursor(92, 8);
  oled.print(F("bpm"));
  drawConfidenceBars(112, 20, lowQuality ? 0 : r->confidence);

  // ==========================================================================
  // DONG 2 (y = 26..49): SpO2
  // ==========================================================================
  oled.setTextSize(1);
  oled.setCursor(0, 34);
  oled.print(F("O2"));
  drawBigValue(88, 26, lowQuality ? 0.0f : r->spo2);
  oled.setTextSize(1);
  oled.setCursor(92, 34);
  oled.print(F("%"));
  // Dau "cu" = con so nay la GIA TRI CU, chua cap nhat lau. Bat buoc phai bao
  // cho nguoi dung biet - xem SPO2_STALE_MS trong config.h.
  if (r->spo2Stale && r->spo2 > 0.0f && !lowQuality) {
    oled.setCursor(92, 44);
    oled.print(F("cu"));
  }

  // ==========================================================================
  // DONG 3 (y = 54..63): DONG TRANG THAI
  // Uu tien: canh bao giu yen tay > chat luong tiep xuc > pin
  // ==========================================================================
  oled.drawFastHLine(0, 52, OLED_WIDTH, SSD1306_WHITE);
  oled.setTextSize(1);
  oled.setCursor(0, 55);

  if (r->motionHold) {
    oled.print(F("GIU YEN TAY"));
  } else {
    // Danh gia tiep xuc theo DO ON DINH cua PI, KHONG theo do lon cua PI.
    // Ban cu bao TOT khi PI >= 1,00 va da bao TOT dung luc tiep xuc dang xau.
    // Xem so lieu o config.h, muc CONTACT_PI_HISTORY.
    // Dong dai nhat "PI 1.23 DANG KIEM TRA" = 21 ky tu x 6 pixel = 126 < 128.
    oled.print(F("PI "));
    oled.print(r->pi, 2);
    oled.print(F(" "));
    switch (r->contact) {
      case CONTACT_WEAK:     oled.print(F("EP CHAT HON"));   break;
      case CONTACT_UNSTABLE: oled.print(F("CHUA ON DINH"));  break;
      case CONTACT_GOOD:     oled.print(F("TOT"));           break;
      default:               oled.print(F("DANG KIEM TRA")); break;
    }
  }

  oled.display();
}
