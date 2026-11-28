#include "spo2.h"

#include <Arduino.h>
#include <math.h>

#include "config.h"

// ============================================================================
// spo2.cpp - xem giai thich day du trong spo2.h va config.h muc 15.
// ============================================================================

// Bo dem vong tron luu tin hieu da loc cua ca hai kenh.
// Kich thuoc phai la LUY THUA CUA 2 de dung duoc phep "va bit" thay cho chia du.
static const uint16_t BUF_SIZE = WAVE_BUFFER_SAMPLES;  // 128 mau = 2,56 giay
static const uint16_t BUF_MASK = BUF_SIZE - 1;

static float    s_irBuf[BUF_SIZE];
static float    s_redBuf[BUF_SIZE];
static uint32_t s_lastIndex;
static bool     s_haveSamples;

// --- Nhip dang cho xu ly ---
// Dinh cua ham SSF nam tren SUON LEN, tuc SOM hon dinh tam thu that vai mau.
// Vi vay khi bo do nhip bao "co nhip", ta chua co du du lieu phia sau dinh de
// do bien do. Phai doi them mot chut.
static bool     s_pending;
static uint32_t s_pendingPeak;
static uint16_t s_pendingWait;

// So mau cho them sau khi co nhip, truoc khi do bien do. 20 mau = 0,4 giay o
// 50 Hz - du de dinh tam thu that va ca phan xuong sau no da nam trong bo dem.
static const uint16_t SPO2_BEAT_DELAY_SAMPLES = 20;

// Pham vi tim kiem quanh dinh SSF, tinh bang so mau.
// Dinh tam thu that thuong nam tu 2 mau TRUOC den 15 mau SAU dinh SSF.
// Chan song (day) thuong nam tu 25 mau truoc den 2 mau sau dinh SSF.
static const int16_t PEAK_SEARCH_BACK    = 2;
static const int16_t PEAK_SEARCH_FORWARD = 15;
static const int16_t FOOT_SEARCH_BACK    = 25;
static const int16_t FOOT_SEARCH_FORWARD = 2;

// --- Loc trung vi cac gia tri SpO2 ---
static float   s_medianBuf[SPO2_MEDIAN_COUNT];
static uint8_t s_medianHead;
static uint8_t s_medianCount;  // so o DA CO du lieu that (loi so 2)

static float s_lastR;
static float s_lastSpo2;
static bool  s_ready;

// Bien do dinh-day cua tung kenh o nhip gan nhat - chi de CHAN DOAN.
static float s_lastAcIr;
static float s_lastAcRed;

// Moc thoi gian lan CAP NHAT THAT SU gan nhat. Xem SPO2_STALE_MS trong config.h:
// da tung xay ra chuyen thiet bi hien 98% suot 30 giay trong khi thuc te no
// khong he do duoc gi - con so do la gia tri cu bi dong bang.
static uint32_t s_lastUpdateMs;
static bool     s_everUpdated;

void spo2_init() {
  spo2_reset();
}

void spo2_reset() {
  for (uint16_t i = 0; i < BUF_SIZE; i++) {
    s_irBuf[i]  = 0.0f;
    s_redBuf[i] = 0.0f;
  }
  s_lastIndex   = 0;
  s_haveSamples = false;

  s_pending     = false;
  s_pendingPeak = 0;
  s_pendingWait = 0;

  for (uint8_t i = 0; i < SPO2_MEDIAN_COUNT; i++) s_medianBuf[i] = 0.0f;
  s_medianHead  = 0;
  s_medianCount = 0;

  s_lastR     = 0.0f;
  s_lastSpo2  = 0.0f;
  s_ready     = false;
  s_lastAcIr  = 0.0f;
  s_lastAcRed = 0.0f;
  s_lastUpdateMs = 0;
  s_everUpdated  = false;
}

void spo2_pushSample(float irFiltered, float redFiltered, uint32_t index) {
  s_irBuf[index & BUF_MASK]  = irFiltered;
  s_redBuf[index & BUF_MASK] = redFiltered;
  s_lastIndex   = index;
  s_haveSamples = true;
}

void spo2_onBeat(uint32_t peakSample) {
  s_pending     = true;
  s_pendingPeak = peakSample;
  s_pendingWait = SPO2_BEAT_DELAY_SAMPLES;
}

// Trung binh 3 mau lien tiep quanh vi tri idx (idx-1, idx, idx+1).
// Dung de lay bien do dinh/day it nhay nhieu hon so voi lay mot mau don le.
static float avg3(const float *buf, int32_t idx) {
  float a = buf[(uint32_t)(idx - 1) & BUF_MASK];
  float b = buf[(uint32_t)(idx)     & BUF_MASK];
  float c = buf[(uint32_t)(idx + 1) & BUF_MASK];
  return (a + b + c) * (1.0f / 3.0f);
}

// Trung vi cua cac gia tri SpO2 dang giu. Chi tinh tren so phan tu THAT SU co.
static float medianSpo2() {
  float tmp[SPO2_MEDIAN_COUNT];
  for (uint8_t i = 0; i < s_medianCount; i++) tmp[i] = s_medianBuf[i];

  // Sap xep chen - toi da 9 phan tu nen rat nhanh.
  for (uint8_t i = 1; i < s_medianCount; i++) {
    float key = tmp[i];
    int8_t j = (int8_t)i - 1;
    while (j >= 0 && tmp[j] > key) {
      tmp[j + 1] = tmp[j];
      j--;
    }
    tmp[j + 1] = key;
  }

  if (s_medianCount % 2 == 1) return tmp[s_medianCount / 2];
  return 0.5f * (tmp[s_medianCount / 2 - 1] + tmp[s_medianCount / 2]);
}

void spo2_update(float sqi, float pi, bool still, uint32_t msSinceFinger, bool adcOk) {
  if (!s_pending) return;

  if (s_pendingWait > 0) {
    s_pendingWait--;
    return;
  }
  s_pending = false;

  // ==========================================================================
  // CONG CHAN - kiem tra truoc khi tinh
  //
  // Neu khong du dieu kien: KHONG tinh, va GIU nguyen gia tri hop le gan nhat.
  // Tuyet doi khong bia so khi tin hieu qua yeu hoac tay dang cu dong.
  // ==========================================================================

  // Cho mau don day vao ngon tay. Trong 1-3 giay dau ke tu luc dat ngon tay,
  // bien do AC that su dang TANG DAN, nen ty le bien do giua hai kenh chua on
  // dinh. BPM tinh tu doan nay van dung (thoi diem dinh khong bi anh huong)
  // nhung SpO2 thi khong. Hai chi so ra o hai thoi diem khac nhau - dieu do la
  // DUNG, khong phai loi.
  if (msSinceFinger < SPO2_SETTLE_MS) return;

  // Bao hoa bo chuyen doi -> dinh song bi cat cut -> moi phep do bien do deu sai.
  // Day la kieu hong NGUY HIEM vi no van cho ra mot con so trong khoang hop le,
  // chi la con so do sai. Phai bo qua nhip nay.
  if (!adcOk) return;

  if (sqi < SQI_MIN_FOR_SPO2) return;
  if (!still) return;
  if (pi < SPO2_MIN_PI_PERCENT || pi > SPO2_MAX_PI_PERCENT) return;

  // ==========================================================================
  // TIM DINH VA DAY QUANH DINH CUA HAM SSF
  // ==========================================================================
  uint32_t peak = s_pendingPeak;

  // Kiem tra cac mau can dung van con trong bo dem (chua bi ghi de).
  // Bo dem dai 128 mau; neu nhip qua cu thi bo qua.
  if (s_lastIndex < peak) return;
  if ((s_lastIndex - peak) > (uint32_t)(BUF_SIZE - PEAK_SEARCH_FORWARD - 2)) return;
  // Can du cho de lui them 1 mau nua, vi avg3() doc ca mau truoc day song.
  if (peak < (uint32_t)(FOOT_SEARCH_BACK + 1)) return;

  // --- Tim chan song (gia tri nho nhat) ---
  int32_t footIdx = (int32_t)peak;
  float   footVal = s_irBuf[peak & BUF_MASK];
  for (int16_t d = -FOOT_SEARCH_BACK; d <= FOOT_SEARCH_FORWARD; d++) {
    uint32_t idx = (uint32_t)((int32_t)peak + d);
    if (idx > s_lastIndex) break;
    float v = s_irBuf[idx & BUF_MASK];
    if (v < footVal) {
      footVal = v;
      footIdx = (int32_t)idx;
    }
  }

  // --- Tim dinh tam thu (gia tri lon nhat) ---
  int32_t topIdx = (int32_t)peak;
  float   topVal = s_irBuf[peak & BUF_MASK];
  for (int16_t d = -PEAK_SEARCH_BACK; d <= PEAK_SEARCH_FORWARD; d++) {
    uint32_t idx = (uint32_t)((int32_t)peak + d);
    if (idx > s_lastIndex) break;
    float v = s_irBuf[idx & BUF_MASK];
    if (v > topVal) {
      topVal = v;
      topIdx = (int32_t)idx;
    }
  }

  // Dinh phai den SAU day. Neu khong thi doan nay khong phai mot nhip binh
  // thuong - bo qua.
  if (topIdx <= footIdx) return;

  // ==========================================================================
  // TINH TY LE R
  //
  // BAT BUOC lay bien do cua CA HAI KENH tai CUNG hai chi so mau footIdx va
  // topIdx. Neu tim dinh/day rieng cho kenh do thi do lech pha nho giua hai
  // kenh se lam R sai mot cach co he thong.
  // ==========================================================================
  // Lay TRUNG BINH 3 MAU quanh dinh va quanh day, thay vi dung dung mot mau.
  //
  // LY DO (sua 09/09/2026 sau khi doi chieu voi may kep ngon tay): bien do AC
  // truoc day lay bang dung MOT mau o dinh tru dung MOT mau o day. Voi PI chi
  // 0,1-0,4%, mot mau don le rat nhay nhieu. Do la ly do R do duoc trai rong
  // 0,30-0,56 - va DeltaR = 0,26 nhan he so 25 ra dung 6,5% SpO2, khop voi muc
  // lech 3-4% ma nhom quan sat duoc.
  //
  // Trung binh 3 mau giam nhieu khoang can bac hai cua 3 lan (~1,7 lan). No co
  // lam bien do giam mot chut do do cong cua dinh, NHUNG vi ap dung Y HET cho
  // ca hai kenh nen ty le R gan nhu khong doi - ma R moi la thu ta can.
  float acIr  = avg3(s_irBuf,  topIdx) - avg3(s_irBuf,  footIdx);
  float acRed = avg3(s_redBuf, topIdx) - avg3(s_redBuf, footIdx);

  s_lastAcIr  = acIr;   // luu de chan doan, ke ca khi khong du dieu kien cap nhat
  s_lastAcRed = acRed;

  if (acIr <= 1e-9f) return;  // bien do IR bang 0 -> khong the chia

  // Vi ca hai tin hieu da la (I - DC)/DC, bien do cua chung CHINH LA AC/DC.
  // Vay ty so duoi day chinh la R = (AC_red/DC_red) / (AC_ir/DC_ir).
  float R = acRed / acIr;

  s_lastR = R;  // luu lai de ghi CSV ke ca khi khong du dieu kien cap nhat

  // Chi chap nhan R trong khoang sinh ly hop ly.
  if (R < SPO2_R_MIN || R > SPO2_R_MAX) return;

  float spo2Raw = SPO2_COEFF_A - SPO2_COEFF_B * R;
  if (spo2Raw < SPO2_CLAMP_MIN) spo2Raw = SPO2_CLAMP_MIN;
  if (spo2Raw > SPO2_CLAMP_MAX) spo2Raw = SPO2_CLAMP_MAX;

  // --- Loc trung vi 9 nhip: chiu duoc toi da 4 gia tri hong ---
  s_medianBuf[s_medianHead] = spo2Raw;
  s_medianHead = (uint8_t)((s_medianHead + 1) % SPO2_MEDIAN_COUNT);
  if (s_medianCount < SPO2_MEDIAN_COUNT) s_medianCount++;

  s_lastSpo2 = medianSpo2();
  s_ready    = true;

  // Ghi moc thoi gian: day la lan cap nhat THAT SU. Ben goi dung
  // spo2_getAgeMs() de biet con so dang hien co con moi khong.
  s_lastUpdateMs = millis();
  s_everUpdated  = true;
}

float spo2_get()      { return s_ready ? s_lastSpo2 : 0.0f; }
float spo2_getR()     { return s_lastR; }
bool  spo2_isReady()  { return s_ready; }
float spo2_getAcIr()  { return s_lastAcIr; }
float spo2_getAcRed() { return s_lastAcRed; }

uint32_t spo2_getAgeMs(uint32_t nowMs) {
  if (!s_everUpdated) return 0xFFFFFFFFUL;  // chua tung co gia tri nao
  return nowMs - s_lastUpdateMs;
}
