#include "safety.h"

#include "config.h"

// ============================================================================
// safety.cpp - xem hai cai bay da tranh, ghi o dau file safety.h.
// ============================================================================

// ----------------------------------------------------------------------------
// CAC HAM THUAN TUY
// Khong doc bien toan cuc nao, khong luu nho gi, khong goi ham nao khac.
// ----------------------------------------------------------------------------

bool safety_isBradycardia(float bpm) {
  // bpm <= 0 nghia la "chua do duoc", khong phai "nhip bang 0".
  if (bpm <= 0.0f) return false;
  return bpm < SAFE_BPM_MIN;
}

bool safety_isTachycardia(float bpm) {
  if (bpm <= 0.0f) return false;
  return bpm > SAFE_BPM_MAX;
}

bool safety_isHypoxemia(float spo2) {
  if (spo2 <= 0.0f) return false;
  return spo2 < SAFE_SPO2_MIN;
}

bool safety_isOutOfRange(float bpm, float spo2) {
  return safety_isBradycardia(bpm)
      || safety_isTachycardia(bpm)
      || safety_isHypoxemia(spo2);
}

// ----------------------------------------------------------------------------
// PHAN CO TRANG THAI - giu dieu kien lien tuc truoc khi bao dong
// ----------------------------------------------------------------------------

static bool     s_conditionActive;   // dieu kien bat thuong dang dung
static uint32_t s_conditionStartMs;  // luc no bat dau dung
static bool     s_alarming;
static const char *s_reason;

void safety_init() {
  safety_reset();
}

void safety_reset() {
  s_conditionActive  = false;
  s_conditionStartMs = 0;
  s_alarming         = false;
  s_reason           = "";
}

// Moc thoi gian het han cua che do thu. 0 = khong thu.
static uint32_t s_forceUntilMs = 0;

void safety_forceTest(uint32_t nowMs, uint32_t durationMs) {
  s_forceUntilMs = nowMs + durationMs;
  if (s_forceUntilMs == 0) s_forceUntilMs = 1;  // tranh trung voi gia tri "khong thu"
}

bool safety_isTesting() {
  return s_forceUntilMs != 0;
}

void safety_update(uint32_t nowMs, float bpm, float spo2) {
  bool bad = safety_isOutOfRange(bpm, spo2);

  // Che do thu: gia lap dieu kien bat thuong. Phan con lai cua ham chay NHU
  // THAT - van phai giu du SAFE_HOLD_MS moi bao dong. Xem safety.h.
  if (s_forceUntilMs != 0) {
    if ((int32_t)(nowMs - s_forceUntilMs) >= 0) {
      s_forceUntilMs = 0;   // het gio thu
    } else {
      bad = true;
    }
  }

  if (!bad) {
    // Dieu kien khong con dung -> huy bo dem, tat bao dong ngay.
    s_conditionActive = false;
    s_alarming        = false;
    s_reason          = "";
    return;
  }

  if (!s_conditionActive) {
    // Vua bat dau bat thuong -> ghi lai moc thoi gian, chua bao dong voi.
    s_conditionActive  = true;
    s_conditionStartMs = nowMs;
  }

  // Chi bao dong khi dieu kien da dung LIEN TUC du lau. Chong bao dong gia do
  // mot phep do sai le te.
  if ((nowMs - s_conditionStartMs) >= SAFE_HOLD_MS) {
    s_alarming = true;

    // Xac dinh ly do cu the de hien len man hinh. Thu tu uu tien: thieu oxy la
    // nguy hiem nhat nen xet truoc.
    if (s_forceUntilMs != 0) {
      s_reason = "DANG THU (lenh a)";
    } else if (safety_isHypoxemia(spo2)) {
      s_reason = "SpO2 THAP";
    } else if (safety_isTachycardia(bpm)) {
      s_reason = "NHIP NHANH";
    } else if (safety_isBradycardia(bpm)) {
      s_reason = "NHIP CHAM";
    } else {
      s_reason = "BAT THUONG";
    }
  }
}

bool safety_isAlarming() {
  return s_alarming;
}

const char* safety_getReason() {
  return s_reason;
}
