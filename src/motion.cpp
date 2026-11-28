#include "motion.h"

#include <math.h>

#include "config.h"

// ============================================================================
// motion.cpp - xem canh bao quan trong o dau file motion.h.
// Gia toc CHI vao SQI va cong chan. KHONG bao gio tru vao PPG.
// ============================================================================

// Vong dem do lon gia toc tren cua so 2 giay.
static float    s_magBuf[MOTION_WINDOW_SAMPLES];
static uint16_t s_head;
static uint16_t s_count;   // so o DA CO du lieu that (loi so 2: khong chia cho ca mang)
static float    s_sum;     // tong chay
static float    s_sumSq;   // tong binh phuong chay

static float s_rms;

void motion_init() {
  motion_reset();
}

void motion_reset() {
  for (uint16_t i = 0; i < MOTION_WINDOW_SAMPLES; i++) s_magBuf[i] = 0.0f;
  s_head   = 0;
  s_count  = 0;
  s_sum    = 0.0f;
  s_sumSq  = 0.0f;
  s_rms    = 0.0f;
}

void motion_update(float ax, float ay, float az) {
  // Do lon vector gia toc. Khi nam yen, gia tri nay bang khoang 1,0 (trong luc).
  float mag = sqrtf(ax * ax + ay * ay + az * az);

  if (s_count < MOTION_WINDOW_SAMPLES) {
    s_sum   += mag;
    s_sumSq += mag * mag;
    s_magBuf[s_head] = mag;
    s_count++;
  } else {
    float old = s_magBuf[s_head];
    s_sum   += mag - old;
    s_sumSq += mag * mag - old * old;
    s_magBuf[s_head] = mag;
  }
  s_head = (uint16_t)((s_head + 1) % MOTION_WINDOW_SAMPLES);

  // Do lech chuan = can bac hai cua (trung binh binh phuong - binh phuong trung binh).
  // Phep tru nay chinh la cach bo thanh phan trong luc ma khong can biet huong
  // cam bien dang quay ve dau.
  float n    = (float)s_count;
  float mean = s_sum / n;
  float var  = s_sumSq / n - mean * mean;
  if (var < 0.0f) var = 0.0f;  // sai so lam tron co the cho ra so am rat nho
  s_rms = sqrtf(var);
}

float motion_getRms() {
  return s_rms;
}

float motion_getGate() {
  if (s_rms <= MOTION_STILL_G) return 1.0f;
  if (s_rms >= MOTION_BLOCK_G) return 0.0f;
  // Doan chuyen tiep tuyen tinh giua hai nguong.
  return (MOTION_BLOCK_G - s_rms) / (MOTION_BLOCK_G - MOTION_STILL_G);
}

bool motion_isStill() {
  return s_rms < MOTION_STILL_G;
}
