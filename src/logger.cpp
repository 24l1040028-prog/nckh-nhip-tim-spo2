#include "logger.h"

#include <Arduino.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "config.h"
#include "beat.h"
#include "kalman.h"
#include "sqi.h"
#include "spo2.h"
#include "safety.h"
#include "buzzer.h"

// ============================================================================
// logger.cpp - xem giao thuc trong logger.h.
// ============================================================================

static bool s_streaming = false;

// --- Gia tri tham chieu dang cho ghi vao dong CSV ke tiep ---
static bool  s_haveRef        = false;
static float s_pendingRefBpm  = 0.0f;
static float s_pendingRefSpo2 = 0.0f;

// --- Thong ke phien ---
static uint32_t s_sampleCount = 0;
static float    s_sqiSum      = 0.0f;
static uint32_t s_refCount    = 0;
static float    s_bpmErrSum   = 0.0f;
static float    s_spo2ErrSum  = 0.0f;
static uint32_t s_beatCount   = 0;

// --- Bo dem dong lenh ---
static char    s_cmdBuf[32];
static uint8_t s_cmdLen = 0;

// --- Thu coi bang lenh 'b' ---
// Moc thoi gian phai tat coi. 0 = khong dang thu.
// Lam kieu dem lui thay vi delay() de KHONG CHAN vong lap lay mau - dung quy
// uoc cua du an.
static uint32_t s_testUntilMs = 0;


static void printHelp() {
  Serial.println(F("# Lenh: c=bat/tat CSV | r <bpm> <spo2>=nhap tham chieu | s=thong ke"));
  Serial.println(F("#       z=do lai | b=thu coi | a=thu toan tuyen canh bao | ?=tro giup"));
}

void logger_begin() {
  s_streaming   = false;
  s_haveRef     = false;
  s_sampleCount = 0;
  s_sqiSum      = 0.0f;
  s_refCount    = 0;
  s_bpmErrSum   = 0.0f;
  s_spo2ErrSum  = 0.0f;
  s_beatCount   = 0;
  s_cmdLen      = 0;
  printHelp();
}

static void printHeader() {
  // Mot cot cho moi dai luong can de hieu chinh va de huan luyen mo hinh
  // Mahalanobis sau nay. Dong nay in dung mot lan khi bat luong.
  Serial.println(F("idx,ir_raw,red_raw,ir_dc,red_dc,ir_filt,ssf,thr,beat,rr_ms,"
                   "bpm_raw,bpm,unc,conf,spo2,R,pi,sqi,skew_score,pi_score,reg_score,"
                   "rmssd,sdnn,rr_cv,rr_n,accel_rms,still,trust,alarm,ref_bpm,ref_spo2,"
                   "pi_cv,contact"));
}

static void printStats(const Readings *r) {
  Serial.println(F("# ---- Thong ke phien ----"));
  Serial.print(F("#   So mau da ghi     : ")); Serial.println(s_sampleCount);
  Serial.print(F("#   So nhip da bat    : ")); Serial.println(s_beatCount);
  if (s_sampleCount > 0) {
    Serial.print(F("#   SQI trung binh    : "));
    Serial.println(s_sqiSum / (float)s_sampleCount, 1);
  }
  Serial.print(F("#   BPM hien tai      : ")); Serial.print(r->bpm, 1);
  Serial.print(F("  (+/- ")); Serial.print(r->uncertainty, 1); Serial.println(F(" bpm)"));
  Serial.print(F("#   SpO2 hien tai     : ")); Serial.println(r->spo2, 1);
  Serial.print(F("#   PI hien tai       : ")); Serial.println(r->pi, 3);
  Serial.print(F("#   RMSSD / SDNN      : "));
  Serial.print(r->rmssd, 1); Serial.print(F(" / ")); Serial.println(r->sdnn, 1);

  if (s_refCount > 0) {
    Serial.print(F("#   Sai so BPM  so voi may chuan (trung binh): "));
    Serial.println(s_bpmErrSum / (float)s_refCount, 2);
    Serial.print(F("#   Sai so SpO2 so voi may chuan (trung binh): "));
    Serial.println(s_spo2ErrSum / (float)s_refCount, 2);
    Serial.print(F("#   So lan nhap tham chieu: ")); Serial.println(s_refCount);
  } else {
    Serial.println(F("#   Chua nhap tham chieu nao (lenh: r <bpm> <spo2>)"));
  }
}

static void handleCommand(const char *cmd, const Readings *r) {
  if (strcmp(cmd, "c") == 0) {
    s_streaming = !s_streaming;
    if (s_streaming) printHeader();
    Serial.print(F("# Luong CSV: "));
    Serial.println(s_streaming ? F("BAT") : F("TAT"));

  } else if (strcmp(cmd, "z") == 0) {
    beat_reset();
    kalman_reset();
    sqi_reset();
    spo2_reset();
    safety_reset();
    Serial.println(F("# Da xoa toan bo bo loc, do lai tu dau"));

  } else if (strcmp(cmd, "s") == 0) {
    printStats(r);

  } else if (strcmp(cmd, "b") == 0) {
    // Thu rieng COI va MO-TO RUNG. Can co lenh nay vi neu khong, muon nghe duoc
    // coi thi phai lam cho BPM hoac SpO2 that su ra ngoai gioi han an toan va
    // giu lien tuc 5 giay - rat kho lam co y.
    //
    // Muon thu TOAN TUYEN canh bao (qua ca ham kiem tra an toan) thi dung lenh
    // 'a' chu khong phai lenh nay.
    if (r->alarming) {
      Serial.println(F("# Dang co canh bao that - khong thu luc nay."));
    } else {
      buzzer_on();
      digitalWrite(PIN_MOTOR, HIGH);
      s_testUntilMs = millis() + BUZZER_TEST_MS;
      Serial.print(F("# Thu coi + mo-to rung "));
      Serial.print(BUZZER_TEST_MS);
      Serial.println(F(" ms. Phai keu roi TU TAT."));
    }

  } else if (strcmp(cmd, "a") == 0) {
    // Thu TOAN TUYEN canh bao, khac han lenh 'b' chi bat coi truc tiep.
    // Xem giai thich trong safety.h.
    // 20 giay, khong phai 9. LY DO (do duoc 12/09/2026): safety_update() chi
    // chay khi CO NGON TAY va DA QUA 2 giay cho on dinh. Lan thu dau dat 9 giay,
    // nhung ngon tay den o giay 2,8 -> cong 2 giay cho on dinh -> dieu kien chi
    // duoc giu 4,2 giay, trong khi SAFE_HOLD_MS yeu cau 5 giay lien tuc.
    // Canh bao khong kich hoat - dung nhu thiet ke, nhung lam bai thu vo nghia.
    safety_forceTest(millis(), 20000);
    Serial.println(F("# === THU TOAN TUYEN CANH BAO (20 giay) ==="));
    Serial.println(F("# DAT NGON TAY LEN TRUOC va giu yen suot bai thu."));
    Serial.println(F("# Mat ngon tay la canh bao bi tat - dung nhu thiet ke."));
    Serial.println(F("# Du kien: im khoang 5 giay (dang giu dieu kien lien tuc),"));
    Serial.println(F("# roi coi keu ngat quang + man hinh chuyen khung CANH BAO,"));
    Serial.println(F("# den giay thu 20 thi tu tat het."));

  } else if (strcmp(cmd, "?") == 0) {
    printHelp();

  } else if (cmd[0] == 'r') {
    int bpm = 0, sp = 0;
    if (sscanf(cmd + 1, "%d %d", &bpm, &sp) == 2) {
      s_pendingRefBpm  = (float)bpm;
      s_pendingRefSpo2 = (float)sp;
      s_haveRef = true;

      // Cong don thong ke sai so ngay bang gia tri dang do duoc.
      if (r->bpm > 0.0f && r->spo2 > 0.0f) {
        s_refCount++;
        s_bpmErrSum  += fabsf(r->bpm - (float)bpm);
        s_spo2ErrSum += fabsf(r->spo2 - (float)sp);
      }
      Serial.print(F("# Ghi tham chieu vao dong ke tiep: "));
      Serial.print(bpm); Serial.print(F(" bpm, "));
      Serial.print(sp);  Serial.println(F(" %"));
    } else {
      Serial.println(F("# Sai cu phap. Vi du:  r 75 98"));
    }

  } else {
    Serial.println(F("# Lenh khong ro."));
    printHelp();
  }
}

void logger_poll(const Readings *r) {
  // --- Ket thuc dot thu coi (neu dang thu) ---
  if (s_testUntilMs != 0 && (int32_t)(millis() - s_testUntilMs) >= 0) {
    s_testUntilMs = 0;
    buzzer_off();
    digitalWrite(PIN_MOTOR, LOW);
  }

  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c == '\r') continue;
    if (c == '\n') {
      s_cmdBuf[s_cmdLen] = '\0';
      if (s_cmdLen > 0) handleCommand(s_cmdBuf, r);
      s_cmdLen = 0;
    } else if (s_cmdLen < sizeof(s_cmdBuf) - 1) {
      s_cmdBuf[s_cmdLen++] = c;
    }
  }
}

void logger_writeSample(uint32_t index, uint32_t irRaw, uint32_t redRaw,
                        float irDc, float redDc, float ssf, float threshold,
                        bool newBeat, float rrMs, const Readings *r) {
  // Cong don thong ke khi co ngon tay, ke ca luc chua bat luong CSV, de lenh
  // 's' luc nao cung co so lieu.
  if (r->finger) {
    s_sampleCount++;
    s_sqiSum += r->sqi;
    if (newBeat) s_beatCount++;
  }

  if (!s_streaming) return;
  if (!r->finger) return;  // khong ghi dong toan so 0 luc khong co ngon tay

  float refBpm = 0.0f, refSpo2 = 0.0f;
  if (s_haveRef) {
    refBpm   = s_pendingRefBpm;
    refSpo2  = s_pendingRefSpo2;
    s_haveRef = false;  // chi ghi vao dung mot dong roi xoa
  }

  Serial.print(index);            Serial.print(',');
  Serial.print(irRaw);            Serial.print(',');
  Serial.print(redRaw);           Serial.print(',');
  Serial.print(irDc, 1);          Serial.print(',');
  Serial.print(redDc, 1);         Serial.print(',');
  Serial.print(r->irFiltered, 6); Serial.print(',');
  Serial.print(ssf, 6);           Serial.print(',');
  Serial.print(threshold, 6);     Serial.print(',');
  Serial.print(newBeat ? 1 : 0);  Serial.print(',');
  Serial.print(rrMs, 1);          Serial.print(',');
  Serial.print(r->bpmRaw, 1);     Serial.print(',');
  Serial.print(r->bpm, 1);        Serial.print(',');
  Serial.print(r->uncertainty, 2);Serial.print(',');
  Serial.print(r->confidence);    Serial.print(',');
  Serial.print(r->spo2, 1);       Serial.print(',');
  Serial.print(r->R, 4);          Serial.print(',');
  Serial.print(r->pi, 4);         Serial.print(',');
  Serial.print(r->sqi, 1);        Serial.print(',');
  Serial.print(r->skewScore, 1);  Serial.print(',');
  Serial.print(r->piScore, 1);    Serial.print(',');
  Serial.print(r->regScore, 1);   Serial.print(',');
  Serial.print(r->rmssd, 1);      Serial.print(',');
  Serial.print(r->sdnn, 1);       Serial.print(',');
  Serial.print(r->rrCv, 4);       Serial.print(',');
  Serial.print(r->rrCount);       Serial.print(',');
  Serial.print(r->accelRms, 4);   Serial.print(',');
  Serial.print(r->still ? 1 : 0); Serial.print(',');
  Serial.print(r->trustworthy ? 1 : 0); Serial.print(',');
  Serial.print(r->alarming ? 1 : 0);    Serial.print(',');
  Serial.print(refBpm, 0);        Serial.print(',');
  Serial.print(refSpo2, 0);       Serial.print(',');
  // Hai cot them 12/09/2026, dat O CUOI de khong lam lech chi so cac cot cu
  // (ghi_du_lieu.py dang doc cot 16 = pi, cot 17 = sqi theo vi tri).
  Serial.print(r->piCv, 3);       Serial.print(',');
  Serial.println(r->contact);
}

bool logger_isStreaming() {
  return s_streaming;
}
