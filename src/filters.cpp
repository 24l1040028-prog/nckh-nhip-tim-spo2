#include "filters.h"

#include <math.h>

#include "config.h"

// ============================================================================
// filters.cpp - phan giai thich day du nam trong filters.h va config.h muc 8.
// ============================================================================

// 2*pi viet san. Khong dung hang so PI cua Arduino vi no la kieu double, ma
// double tren ESP32-S3 duoc MO PHONG BANG PHAN MEM (cham gap khoang 50 lan so
// voi float). Moi con so trong file nay deu co hau to 'f' de bat buoc trinh
// bien dich dung float 32-bit - loai ma con chip co mach nhan phan cung.
static const float TWO_PI_F = 6.28318530717958647692f;

void biquad_design(Biquad *f, uint8_t kind, float fc, float q, float fs) {
  float w0    = TWO_PI_F * fc / fs;
  float cosw0 = cosf(w0);
  float sinw0 = sinf(w0);
  float alpha = sinw0 / (2.0f * q);

  float b0, b1, b2;
  if (kind == 1) {  // thong cao (high-pass)
    b0 =  (1.0f + cosw0) * 0.5f;
    b1 = -(1.0f + cosw0);
    b2 =  (1.0f + cosw0) * 0.5f;
  } else {          // thong thap (low-pass)
    b0 = (1.0f - cosw0) * 0.5f;
    b1 =  1.0f - cosw0;
    b2 = (1.0f - cosw0) * 0.5f;
  }
  float a0 = 1.0f + alpha;
  float a1 = -2.0f * cosw0;
  float a2 = 1.0f - alpha;

  // Chuan hoa tat ca theo a0 de a0 tro thanh 1 - nho vay ham xu ly khong phai
  // chia moi mau.
  f->b0 = b0 / a0;
  f->b1 = b1 / a0;
  f->b2 = b2 / a0;
  f->a1 = a1 / a0;
  f->a2 = a2 / a0;

  f->z1 = 0.0f;
  f->z2 = 0.0f;
}

void biquad_reset(Biquad *f) {
  f->z1 = 0.0f;
  f->z2 = 0.0f;
}

float biquad_process(Biquad *f, float x) {
  // Direct Form II Transposed:
  //   y      = b0*x + z1
  //   z1_moi = b1*x - a1*y + z2
  //   z2_moi = b2*x - a2*y
  float y = f->b0 * x + f->z1;
  f->z1 = f->b1 * x - f->a1 * y + f->z2;
  f->z2 = f->b2 * x - f->a2 * y;
  return y;
}

void biquad_prime(Biquad *f, float x0) {
  // Muc tieu: dat z1, z2 sao cho khi dau vao giu nguyen bang x0 thi bo loc dang
  // o trang thai XAC LAP (khong con qua do). Xem giai thich day du trong
  // filters.h.
  //
  // Do loi tai tan so 0 (DC) cua mot khau biquad:
  //     G_dc = (b0 + b1 + b2) / (1 + a1 + a2)
  // Voi thong cao thi tu so bang 0 nen G_dc = 0.
  // Voi thong thap thi G_dc = 1.
  float num = f->b0 + f->b1 + f->b2;
  float den = 1.0f + f->a1 + f->a2;

  float y0;
  if (fabsf(den) < 1e-12f) {
    y0 = 0.0f;  // truong hop suy bien, khong xay ra voi he so hop le
  } else {
    y0 = (num / den) * x0;
  }

  // Giai nguoc tu phuong trinh Direct Form II Transposed o trang thai xac lap
  // (dau ra y0 khong doi, dau vao x0 khong doi):
  //     y0 = b0*x0 + z1              ->  z1 = y0 - b0*x0
  //     z1 = b1*x0 - a1*y0 + z2      ->  z2 = z1 - b1*x0 + a1*y0
  f->z1 = y0 - f->b0 * x0;
  f->z2 = f->z1 - f->b1 * x0 + f->a1 * y0;
}

void bandpass_init(BandpassFilter *f, float fs) {
  biquad_design(&f->hpf, 1, BANDPASS_HPF_FC_HZ, BUTTER2_Q, fs);
  biquad_design(&f->lpf, 0, BANDPASS_LPF_FC_HZ, BUTTER2_Q, fs);
}

void bandpass_reset(BandpassFilter *f) {
  biquad_reset(&f->hpf);
  biquad_reset(&f->lpf);
}

void bandpass_prime(BandpassFilter *f, float x0) {
  // Khau thong cao nhan x0, va vi do loi DC cua no bang 0 nen dau ra xac lap
  // cua no bang 0. Do do khau thong thap phia sau phai duoc nap voi dau vao 0.
  biquad_prime(&f->hpf, x0);
  biquad_prime(&f->lpf, 0.0f);
}

float bandpass_process(BandpassFilter *f, float x) {
  // Thu tu BAT BUOC: chan troi duong nen truoc (thong cao), roi moi chan nhieu
  // tan cao (thong thap). Lam nguoc lai thi khau thong thap phai xu ly ca thanh
  // phan mot chieu rat lon, de bi mat do chinh xac so hoc.
  float y = biquad_process(&f->hpf, x);
  return biquad_process(&f->lpf, y);
}
