#include "kalman.h"

#include <math.h>

#include "config.h"

// ============================================================================
// kalman.cpp - xem giai thich day du trong kalman.h va config.h muc 13.
// ============================================================================

static float s_x;      // gia tri BPM da loc (trang thai)
static float s_p;      // phuong sai cua trang thai - "ta dang khong chac chan bao nhieu"
static bool  s_ready;  // da co phep do hop le nao chua

void kalman_init() {
  kalman_reset();
}

void kalman_reset() {
  s_x     = 0.0f;
  s_p     = KALMAN_P0;
  s_ready = false;
}

void kalman_softReset() {
  // Giu s_x (gia tri BPM cu) nhung noi rong do khong chac chan ra mot chut.
  // Neu chua tung co gia tri thi coi nhu reset hoan toan.
  if (!s_ready) {
    kalman_reset();
    return;
  }
  s_p = KALMAN_P_REACQUIRE;
}

void kalman_update(float bpmMeasured, float sqi) {
  if (bpmMeasured <= 0.0f) return;

  // --- Phep do DAU TIEN: lay thang, khong loc gi ---
  // Neu lay trung binh voi gia tri khoi tao 0 thi so dau tien se bang mot nua
  // gia tri that - dung dang cua loi so 2 trong danh sach loi da gap.
  //
  // NHUNG phai DU CHAT LUONG moi duoc nhan.
  // LOI DA GAP: truoc day doan nay nam TRUOC phan kiem tra SQI nen phep do dau
  // tien duoc nhan VO DIEU KIEN. Do duoc thuc te: mot phep do co SQI = 9 (rac)
  // duoc lay lam gia tri khoi dau -> ra 42,2 bpm -> ngay sau do SQI tut duoi
  // nguong dong bang -> con so rac do bi giu nguyen suot 20 GIAY.
  // Gia tri khoi dau anh huong rat lau nen no phai dat chuan CAO HON mot phep
  // do thuong, chu khong phai thap hon.
  if (!s_ready) {
    if (sqi < KALMAN_MIN_SQI_INIT) return;  // chua du tot - cho phep do sau
    s_x     = bpmMeasured;
    s_p     = KALMAN_P0;
    s_ready = true;
    return;
  }

  // --- BUOC 1: DU DOAN ---
  // Nhip tim that co the da thay doi ke tu lan do truoc, nen do khong chac chan
  // cua ta tang len mot luong Q.
  s_p = s_p + KALMAN_Q;

  // CHAN TREN cho do khong chac chan.
  // P0 la muc "ta chua biet gi ca". Do khong chac chan khong the te hon the,
  // nen khong co ly do gi de P vuot qua no.
  //
  // LOI DA GAP: khi SQI dao dong lam bo loc dong bang nhieu lan lien tiep, P cu
  // cong don Q moi lan ma khong co gioi han. Den luc tin hieu tot tro lai, he so
  // Kalman K = P/(P+R) tien ve 1, nghia la bo loc VUT BO gia tri cu va nhay
  // thang toi phep do tho gan nhat - ke ca khi phep do do xau. Nguoi dung thay
  // so nhay lung tung va "khong dung".
  if (s_p > KALMAN_P0) s_p = KALMAN_P0;

  // --- Tin hieu qua xau: CHI du doan, KHONG cap nhat ---
  // So tren man hinh dung yen thay vi nhay lung tung theo nhieu. Nhung s_p van
  // vua tang o tren, nen khi tin hieu tot tro lai, he so Kalman se lon va bo loc
  // bat kip ngay.
  if (sqi < KALMAN_FREEZE_SQI) return;

  // --- BUOC 2: TINH R THEO SQI ---
  //   R = R_MIN + R_SPAN * (1 - SQI/100)^2
  // Dung binh phuong chu khong phai bac nhat: vung SQI cao rat nhay (tin hieu
  // that sach thi bam gan nhu tuc thoi), vung SQI thap thi R bao hoa muot chu
  // khong vot vo han nhu cong thuc 1/SQI.
  float s = sqi;
  if (s < KALMAN_SQI_FLOOR) s = KALMAN_SQI_FLOOR;
  if (s > 100.0f)           s = 100.0f;
  float e = 1.0f - s / 100.0f;
  float r = KALMAN_R_MIN + KALMAN_R_SPAN * e * e;

  // --- BUOC 3: CAP NHAT ---
  float k = s_p / (s_p + r);           // he so Kalman, luon nam trong (0, 1)
  s_x = s_x + k * (bpmMeasured - s_x);  // keo gia tri cu ve phia phep do moi
  s_p = (1.0f - k) * s_p;               // do khong chac chan giam xuong
}

float kalman_getBpm() {
  return s_ready ? s_x : 0.0f;
}

float kalman_getUncertainty() {
  return sqrtf(s_p);
}

bool kalman_isReady() {
  return s_ready;
}
