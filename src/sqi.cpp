#include "sqi.h"

#include <math.h>

#include "config.h"
#include "motion.h"

// ============================================================================
// sqi.cpp - xem giai thich day du trong sqi.h va config.h muc 14.
//
// CUA SO TRUOT: giu SQI_WINDOW_SAMPLES mau gan nhat trong mot vong dem, va tinh
// lai chi so moi SQI_UPDATE_EVERY mau. Xem ly do trong config.h - ban dau dung
// cua so khong chong lan va do duoc phai mat 7 giay moi hien duoc nhip tim.
// ============================================================================

// --- Vong dem truot ---
static float    s_buf[SQI_WINDOW_SAMPLES];
static uint16_t s_head;    // vi tri ghi tiep theo
static uint16_t s_count;   // so o DA CO du lieu that (loi so 2: khong chia cho ca mang)
static uint16_t s_sinceUpdate;  // dem mau ke tu lan tinh gan nhat

// --- Ket qua ---
static float s_sqi;
static float s_pi;
static float s_skewScore;
static float s_piScore;
static float s_regScore;

// --- Danh gia tiep xuc theo DO ON DINH cua PI (them 12/09/2026) ---
// Vong dem 10 gia tri PI gan nhat, moi gia tri ung voi mot lan tinh lai
// (0,5 giay) -> 5 giay. Xem ly do va so do duoc o config.h, muc
// CONTACT_PI_HISTORY.
static float   s_piHist[CONTACT_PI_HISTORY];
static uint8_t s_piHistHead;
static uint8_t s_piHistCount;  // so o DA CO du lieu that (loi so 2)
static float   s_piCv;         // he so bien thien cua PI trong 5 giay
static bool    s_cvOk;         // CV dang dat chua - co do tre, xem updateContact()
static bool    s_sqiOk;        // SQI dang dat chua - co do tre
static uint8_t s_contact;      // CONTACT_CHECKING / WEAK / UNSTABLE / GOOD

// Kep mot gia tri vao khoang [lo, hi].
static float clampf(float v, float lo, float hi) {
  if (v < lo) return lo;
  if (v > hi) return hi;
  return v;
}

// ----------------------------------------------------------------------------
// Ghi gia tri SQI moi theo quy tac LEN NHANH, XUONG TU TU.
//
//   Len  : lay ngay gia tri moi - giu duoc toc do ra so
//   Xuong: loc mu, moi lan cap nhat (0,5 giay) chi tut mot phan
//
// Muc dich: mot cua so xau le te chi lam SQI hoi giam chu khong keo no ve 0.
// Neu KHONG co buoc nay thi SQI dao dong 0 <-> 80 moi nua giay, lam so tren man
// hinh an hien lien tuc VA lam bo loc Kalman nhay lung tung (xem config.h).
// Tin hieu xau THAT SU van keo duoc SQI xuong, chi mat khoang 1,5 giay.
// ----------------------------------------------------------------------------
static void applySqi(float rawSqi) {
  rawSqi = clampf(rawSqi, 0.0f, 100.0f);
  if (rawSqi >= s_sqi) {
    s_sqi = rawSqi;  // len: lay ngay
  } else {
    s_sqi = SQI_FALL_ALPHA * s_sqi + (1.0f - SQI_FALL_ALPHA) * rawSqi;  // xuong: tu tu
  }
}

// ----------------------------------------------------------------------------
// DANH GIA TIEP XUC - goi moi lan tinh lai (0,5 giay), SAU khi SQI da cap nhat.
//
// Thu tu xet:
//   1. PI qua yeu             -> WEAK      ("EP CHAT HON")
//   2. Chua du 5 giay du lieu -> CHECKING  ("DANG KIEM TRA")
//   3. PI on dinh VA SQI du   -> GOOD      ("TOT")
//      nguoc lai              -> UNSTABLE  ("CHUA ON DINH")
//
// DO TRE (hysteresis) o buoc 3: vao TOT phai qua nguong CHAT, nhung chi mat TOT
// khi vuot nguong LONG hon. Dung chung mot nguong thi CV dao dong quanh nguong
// se lam chu tren man hinh doi lien tuc - loi nhap nhay da gap 08/09.
//
// piSample: PI cua cua so vua tinh. Cua so bi chan vi PI vo ly (> 3,5%) thi
// truyen CHINH gia tri vo ly do vao, KHONG truyen PI cu. Ly do: truyen PI cu
// thi lich su trong nhu dung yen hoan toan -> CV thap -> bao TOT dung luc tin
// hieu vua bi giat. Truyen gia tri that thi CV vot len va bao "CHUA ON DINH"
// trong 5 giay - dung su that.
// ----------------------------------------------------------------------------
static void updateContact(float piSample) {
  s_piHist[s_piHistHead] = piSample;
  s_piHistHead = (uint8_t)((s_piHistHead + 1) % CONTACT_PI_HISTORY);
  if (s_piHistCount < CONTACT_PI_HISTORY) s_piHistCount++;

  // --- 1. PI qua yeu: bao ngay, khong can doi du 5 giay ---
  if (s_pi < PI_CONTACT_POOR) {
    s_contact = CONTACT_WEAK;
    return;
  }

  // --- 2. Chua du lich su thi chua ket luan ---
  if (s_piHistCount < CONTACT_PI_HISTORY) {
    s_contact = CONTACT_CHECKING;
    return;
  }

  // --- 3. He so bien thien CV = do lech chuan / trung binh ---
  float s1 = 0.0f, s2 = 0.0f;
  for (uint8_t i = 0; i < s_piHistCount; i++) {
    s1 += s_piHist[i];
    s2 += s_piHist[i] * s_piHist[i];
  }
  float n    = (float)s_piHistCount;
  float mean = s1 / n;
  float var  = s2 / n - mean * mean;
  if (var < 0.0f) var = 0.0f;  // sai so lam tron co the cho so am rat nho
  s_piCv = (mean > 1e-6f) ? sqrtf(var) / mean : 99.0f;

  // Hai cong co do tre, doc lap nhau.
  if (s_cvOk) {
    if (s_piCv > CONTACT_CV_LEAVE_GOOD) s_cvOk = false;
  } else {
    if (s_piCv <= CONTACT_CV_ENTER_GOOD) s_cvOk = true;
  }
  if (s_sqiOk) {
    if (s_sqi < CONTACT_SQI_LEAVE_GOOD) s_sqiOk = false;
  } else {
    if (s_sqi >= CONTACT_SQI_ENTER_GOOD) s_sqiOk = true;
  }

  s_contact = (s_cvOk && s_sqiOk) ? CONTACT_GOOD : CONTACT_UNSTABLE;
}

void sqi_init() {
  sqi_reset();
}

void sqi_reset() {
  for (uint16_t i = 0; i < SQI_WINDOW_SAMPLES; i++) s_buf[i] = 0.0f;
  s_head        = 0;
  s_count       = 0;
  s_sinceUpdate = 0;

  s_sqi       = 0.0f;
  s_pi        = 0.0f;
  s_skewScore = 0.0f;
  s_piScore   = 0.0f;
  s_regScore  = SQI_REG_NEUTRAL_SCORE;

  for (uint8_t i = 0; i < CONTACT_PI_HISTORY; i++) s_piHist[i] = 0.0f;
  s_piHistHead  = 0;
  s_piHistCount = 0;
  s_piCv        = 0.0f;
  s_cvOk        = false;
  s_sqiOk       = false;
  s_contact     = CONTACT_CHECKING;
}

// Tinh lai toan bo chi so tren noi dung hien co cua vong dem.
// Quet lai ca cua so (toi da 75 phan tu) thay vi cong tru dan. Ly do: tong luy
// thua 3 neu cong vao tru ra lien tuc se tich luy sai so lam tron. Quet lai chi
// ton 75 phep tinh moi 25 mau = 3 phep moi mau - khong dang ke.
static void recompute(float rrCv, uint8_t rrCount) {
  float n = (float)s_count;

  // --- Trung binh, do lech chuan, mo-men bac 3, va bien do dinh-day ---
  float s1 = 0.0f, s2 = 0.0f, s3 = 0.0f;
  float vmin = s_buf[0], vmax = s_buf[0];
  for (uint16_t i = 0; i < s_count; i++) {
    float v = s_buf[i];
    s1 += v;
    s2 += v * v;
    s3 += v * v * v;
    if (v < vmin) vmin = v;
    if (v > vmax) vmax = v;
  }

  float mu = s1 / n;
  float m2 = s2 / n - mu * mu;
  if (m2 < 0.0f) m2 = 0.0f;  // sai so lam tron co the cho so am rat nho
  float sigma = sqrtf(m2);

  // ==========================================================================
  // THANH PHAN 2 (tinh truoc, vi no co quyen bo ca cua so): TUOI MAU
  //
  // Tin hieu dau vao DA duoc chuan hoa ti le o tang 0, tuc no chinh la
  // (I - DC)/DC. Vay bien do dinh-day cua no CHINH LA AC/DC - khong can chia
  // them lan nao nua. Nhan 100 de ra phan tram.
  // ==========================================================================
  float piNow = (vmax - vmin) * 100.0f;

  // CHAN GIA TRI VO LY. Neu PI vuot muc nay thi cua so nay bi hong: den bao hoa,
  // vua dat/nhac ngon tay, hoac muc DC chua duoi kip.
  //
  // LOI DA GAP THUC TE: khi den bi day len kich 255 lam cam bien bao hoa, PI
  // tinh ra 1342% ma SQI van bao 58-73 diem - chi so chat luong DANG NOI DOI.
  // Do la kieu hong nguy hiem nhat: he thong tu tin rang tin hieu tot trong khi
  // no la rac, roi cho phep cap nhat SpO2 va danh dau du lieu la dang tin.
  if (piNow > PI_SANITY_MAX_PERCENT) {
    // Cua so nay hong -> diem tho bang 0. NHUNG khong dap thang s_sqi ve 0:
    // dua 0 vao bo loc "len nhanh xuong tu tu" o cuoi ham thay vi vay.
    // Xem giai thich day du trong config.h muc SQI_FALL_ALPHA.
    applySqi(0.0f);
    updateContact(piNow);  // truyen PI VO LY that, khong truyen PI cu - xem updateContact()
    return;  // GIU nguyen vong dem - cua so truot se tu day cai xau ra ngoai
  }

  s_pi = piNow;
  s_piScore = clampf(s_pi / SQI_PI_REF_PERCENT, 0.0f, 1.0f) * 100.0f;

  // ==========================================================================
  // THANH PHAN 1: DO LECH (skewness)
  //
  //   do_lech = mo_men_bac_3 / sigma^3
  //   mo_men_bac_3 = S3/n - 3*mu*(S2/n) + 2*mu^3
  //
  // Day la cong thuc khai trien cua trung binh ((x - mu)/sigma)^3.
  //
  // Y nghia: song PPG sach co dinh nhon vot LEN TREN con phan day thi bet va
  // keo dai -> phan bo gia tri lech ve phia duong. Nhieu ngau nhien thi doi
  // xung -> do lech gan 0.
  //
  // LUU Y CUC TINH: cam bien phan xa cho song CHUC XUONG, nen tang 0 da nhan
  // PPG_SIGNAL_SIGN = -1 de lat lai. Neu quen buoc do thi do lech se AM va bi
  // phep kep duoi day ep ve 0 VINH VIEN - da gap that, xem config.h.
  // ==========================================================================
  float skew = 0.0f;
  if (sigma > 1e-12f) {
    float m3 = s3 / n - 3.0f * mu * (s2 / n) + 2.0f * mu * mu * mu;
    skew = m3 / (sigma * sigma * sigma);
  }
  s_skewScore = clampf(skew / SQI_SKEW_REF, 0.0f, 1.0f) * 100.0f;

  // ==========================================================================
  // THANH PHAN 3: DO DEU CUA NHIP
  //
  // Khi chua du 3 khoang RR: cho diem TRUNG TINH 50, khong thuong khong phat.
  // KHONG duoc cho 0 - neu cho 0 thi SQI bi dim trong nhung giay dau, va dieu
  // do lam CHAM dung cai ma ca thiet ke nay dang co gang tang toc.
  // ==========================================================================
  if (rrCount < 3) {
    s_regScore = SQI_REG_NEUTRAL_SCORE;
  } else {
    s_regScore = clampf(1.0f - rrCv / SQI_RR_CV_REF, 0.0f, 1.0f) * 100.0f;
  }

  // ==========================================================================
  // TONG HOP
  // ==========================================================================
  float raw = SQI_WEIGHT_SKEW * s_skewScore
            + SQI_WEIGHT_PI   * s_piScore
            + SQI_WEIGHT_REG  * s_regScore;

  // Cong chan chuyen dong: NHAN, khong cong. Chuyen dong khong phai "mot khia
  // canh chat luong" ma la dieu kien PHU DINH - tay dang cu dong thi moi chi so
  // kia deu vo nghia, du chung dep den dau.
  applySqi(raw * motion_getGate());
  updateContact(s_pi);
}

void sqi_update(float xFiltered, float rrCv, uint8_t rrCount) {
  // --- Nap mau moi vao vong dem truot ---
  s_buf[s_head] = xFiltered;
  s_head = (uint16_t)((s_head + 1) % SQI_WINDOW_SAMPLES);
  if (s_count < SQI_WINDOW_SAMPLES) s_count++;

  // --- Chua du du lieu toi thieu thi chua tinh ---
  if (s_count < SQI_MIN_SAMPLES) return;

  // --- Tinh lai moi SQI_UPDATE_EVERY mau ---
  s_sinceUpdate++;
  if (s_sinceUpdate < SQI_UPDATE_EVERY) return;
  s_sinceUpdate = 0;

  recompute(rrCv, rrCount);
}

float sqi_get()          { return s_sqi; }
float sqi_getPI()        { return s_pi; }
float sqi_getSkewScore() { return s_skewScore; }
float sqi_getPiScore()   { return s_piScore; }
float sqi_getRegScore()  { return s_regScore; }
float   sqi_getPiCv()    { return s_piCv; }
uint8_t sqi_getContact() { return s_contact; }
