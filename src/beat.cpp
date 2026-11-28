#include "beat.h"

#include <Arduino.h>
#include <math.h>

#include "config.h"

// ============================================================================
// beat.cpp - xem giai thich tong quat trong beat.h va config.h muc 9, 10, 11.
// ============================================================================

// Kich thuoc bo dem vong tron luu lich su SSF. Phai la LUY THUA CUA 2 de dung
// duoc phep "va bit" (& MASK) thay cho phep chia lay du (%) - nhanh hon nhieu.
// 64 mau = 1,28 giay, du de nhin lai qua khu tim dinh.
static const uint16_t SSF_HIST_SIZE = 64;
static const uint16_t SSF_HIST_MASK = SSF_HIST_SIZE - 1;

// --- Tham so phu thuoc fs, tinh mot lan trong beat_init() ---
static float    s_fs = (float)SAMPLE_RATE_HZ;
static uint16_t s_refractorySamples = 15;  // se tinh lai theo fs

// --- TANG 2: SSF (Slope Sum Function) ---
static float    s_prevX;                       // mau truoc do, de tinh do doc
static bool     s_havePrevX;
static float    s_slopeBuf[SSF_WINDOW_SAMPLES];  // vong dem cac phan tang
static uint8_t  s_slopeHead;
static uint8_t  s_slopeCount;                  // dem so o DA CO du lieu that
static float    s_ssfSum;                      // tong chay

// --- TANG 3: hai trung binh truot + nguong ---
static float    s_maPeakBuf[BEAT_MA_PEAK_SAMPLES];
static uint8_t  s_maPeakHead;
static uint8_t  s_maPeakCount;
static float    s_maPeakSum;

static float    s_maBeatBuf[BEAT_MA_BEAT_SAMPLES];
static uint8_t  s_maBeatHead;
static uint8_t  s_maBeatCount;
static float    s_maBeatSum;

static float    s_meanEma;      // muc trung binh chung cua SSF, de tinh khoang du tru
static bool     s_haveMeanEma;

// --- Trang thai khoi quan tam (block of interest) ---
static bool     s_inBlock;
static uint16_t s_blockWidth;
static float    s_blockMaxSsf;
static uint32_t s_blockMaxIndex;

// --- Lich su SSF de noi suy parabol ---
static float    s_ssfHist[SSF_HIST_SIZE];

// --- TANG 4/5: khoang RR ---
// LOI SO 1 TRONG DANH SACH LOI DA GAP: neu khoi tao moc nhip dau bang 0 thi
// khoang cach nhip dau tien se ra mot con so vo ly khong lo. Phai co CO RIENG
// danh dau "chua co nhip nao" va bo qua khoang cach dau tien.
static bool     s_haveFirstBeat;
static float    s_lastBeatIndex;
static uint32_t s_lastBeatSample;

static float    s_rrHist[RR_HISTORY_MAX];
static uint8_t  s_rrHead;
static uint8_t  s_rrCount;   // so o DA CO du lieu that - LOI SO 2: luon chia cho so nay

// Co cho phep ghi khoang RR vao lich su khong. main.cpp tat co nay khi tay dang
// cu dong. Xem giai thich day du trong beat.h.
static bool     s_rrAcceptEnabled = true;

// Dem so khoang RR bi loai LIEN TIEP. Xem RR_REJECT_STREAK_MAX trong config.h.
static uint8_t  s_rejectStreak = 0;

static BeatResult s_result;

// ----------------------------------------------------------------------------
// Ham phu: sap xep chen (insertion sort) tren mang nho.
// So phan tu toi da la 9 nen thuat toan O(n^2) hoan toan du nhanh, va no ngan
// gon de doc hon cac thuat toan sap xep phuc tap.
// ----------------------------------------------------------------------------
static void insertionSort(float *a, uint8_t n) {
  for (uint8_t i = 1; i < n; i++) {
    float key = a[i];
    int8_t j = (int8_t)i - 1;
    while (j >= 0 && a[j] > key) {
      a[j + 1] = a[j];
      j--;
    }
    a[j + 1] = key;
  }
}

// Trung vi cua cac khoang RR dang giu. Chi tinh tren s_rrCount phan tu THAT SU
// co du lieu - khong bao gio dung ca mang khi no chua day.
static float medianRR() {
  if (s_rrCount == 0) return 0.0f;

  float tmp[RR_HISTORY_MAX];
  for (uint8_t i = 0; i < s_rrCount; i++) tmp[i] = s_rrHist[i];
  insertionSort(tmp, s_rrCount);

  if (s_rrCount % 2 == 1) return tmp[s_rrCount / 2];
  return 0.5f * (tmp[s_rrCount / 2 - 1] + tmp[s_rrCount / 2]);
}

// Tinh cac chi so thong ke cua chuoi RR: he so bien thien, RMSSD, SDNN.
// RMSSD va SDNN la hai chi so bien thien nhip tim (HRV) chuan, se dung lam dac
// trung dau vao cho phan phat hien bat thuong Mahalanobis o giai doan sau.
static void updateRRStats() {
  s_result.rrCv  = 0.0f;
  s_result.rmssd = 0.0f;
  s_result.sdnn  = 0.0f;

  if (s_rrCount < 2) return;

  // Lay cac RR ra theo DUNG THU TU thoi gian (cu nhat truoc). Vong dem la kieu
  // vong tron nen phai tinh lai chi so bat dau.
  float ordered[RR_HISTORY_MAX];
  uint8_t start = (uint8_t)((s_rrHead + RR_HISTORY_MAX - s_rrCount) % RR_HISTORY_MAX);
  for (uint8_t i = 0; i < s_rrCount; i++) {
    ordered[i] = s_rrHist[(start + i) % RR_HISTORY_MAX];
  }

  float sum = 0.0f;
  for (uint8_t i = 0; i < s_rrCount; i++) sum += ordered[i];
  float mean = sum / (float)s_rrCount;

  float varSum = 0.0f;
  for (uint8_t i = 0; i < s_rrCount; i++) {
    float d = ordered[i] - mean;
    varSum += d * d;
  }
  float sd = sqrtf(varSum / (float)s_rrCount);

  s_result.sdnn = sd;
  if (mean > 1.0f) s_result.rrCv = sd / mean;

  // RMSSD: can bac hai cua trung binh binh phuong HIEU giua hai RR LIEN TIEP.
  float diffSqSum = 0.0f;
  for (uint8_t i = 1; i < s_rrCount; i++) {
    float d = ordered[i] - ordered[i - 1];
    diffSqSum += d * d;
  }
  s_result.rmssd = sqrtf(diffSqSum / (float)(s_rrCount - 1));
}

// Nap mot khoang RR moi vao lich su, sau khi da qua kiem tra.
static void pushRR(float rrMs) {
  s_rrHist[s_rrHead] = rrMs;
  s_rrHead = (uint8_t)((s_rrHead + 1) % RR_HISTORY_MAX);
  if (s_rrCount < RR_HISTORY_MAX) s_rrCount++;
}

// ----------------------------------------------------------------------------
// Kiem tra mot khoang RR co hop le khong. Hai lop:
//
// Lop 1 (sinh ly, luon bat): RR phai nam trong [RR_MIN_MS, RR_MAX_MS].
//   Dai nay la 300-2000 ms tuc 30-200 bpm - RONG HON HAN dai an toan 40-150 bpm.
//   Day khong phai ngau nhien: neu dai nay bang dung dai an toan thi nhip bat
//   thuong se bi loai ngay tai day va ham kiem tra an toan se khong bao gio
//   kich hoat duoc. Xem canh bao trong config.h muc 11.
//
// Lop 2 (thong ke, chi bat khi da co du RR): loai neu lech qua 30% so voi trung
//   vi hien tai. Mot khoang RR lech nhieu nhu vay thuong la do bo sot mot nhip
//   (RR gap doi) hoac dem them mot nhip gia (RR bang nua).
// ----------------------------------------------------------------------------
static bool rrIsAcceptable(float rrMs) {
  if (rrMs < (float)RR_MIN_MS || rrMs > (float)RR_MAX_MS) return false;

  if (s_rrCount >= RR_REJECT_MIN_COUNT) {
    float med = medianRR();
    if (med > 1.0f) {
      float diff = fabsf(rrMs - med);
      if (diff > RR_REJECT_FRACTION * med) return false;
    }
  }
  return true;
}

// ----------------------------------------------------------------------------
// Xac nhan mot nhip tai vi tri peakIndex (chi so mau, so nguyen).
// Tinh vi tri chinh xac bang noi suy parabol roi sinh ra khoang RR.
// ----------------------------------------------------------------------------
static void confirmBeat(uint32_t peakIndex) {
  // --- NOI SUY PARABOL 3 DIEM ---
  // Ba diem lien tiep quanh dinh tao thanh mot duong parabol. Dinh THAT cua
  // parabol do thuong khong roi dung vao mau nao, ma nam giua hai mau. Cong
  // thuc duoi day tim vi tri dinh that do:
  //     d = 0,5 * (y0 - y2) / (y0 - 2*y1 + y2)
  // trong do y0, y1, y2 la ba gia tri SSF lien tiep, y1 la mau cao nhat.
  // Ket qua d luon nam trong khoang [-0,5 ; +0,5].
  float y0 = s_ssfHist[(peakIndex - 1) & SSF_HIST_MASK];
  float y1 = s_ssfHist[(peakIndex)     & SSF_HIST_MASK];
  float y2 = s_ssfHist[(peakIndex + 1) & SSF_HIST_MASK];

  float denom = y0 - 2.0f * y1 + y2;
  float d = 0.0f;
  // Neu dinh bi "bet" (ba diem gan bang nhau) thi mau so tien ve 0 va ket qua
  // se vot ra vo cung. Khi do bo qua noi suy, dung thang vi tri mau.
  if (fabsf(denom) > 1e-9f) {
    d = 0.5f * (y0 - y2) / denom;
    if (d < -0.5f) d = -0.5f;
    if (d >  0.5f) d =  0.5f;
  }

  float beatIndex = (float)peakIndex + d;

  s_result.newBeat    = true;
  s_result.beatIndex  = beatIndex;
  s_result.peakSample = peakIndex;
  s_result.rrMs       = 0.0f;
  s_result.rrAccepted = false;

  if (!s_haveFirstBeat) {
    // NHIP DAU TIEN: chi ghi lai moc, KHONG sinh ra khoang RR nao.
    // Day chinh la cach xu ly loi so 1 trong danh sach loi da gap.
    s_haveFirstBeat  = true;
    s_lastBeatIndex  = beatIndex;
    s_lastBeatSample = peakIndex;
    return;
  }

  // --- Tinh khoang RR bang CHI SO MAU chia cho fs, KHONG dung millis() ---
  // Xem giai thich chi tiet trong sensors.h, truong 'index'.
  float rrMs = (beatIndex - s_lastBeatIndex) * 1000.0f / s_fs;

  s_lastBeatIndex  = beatIndex;
  s_lastBeatSample = peakIndex;
  s_result.rrMs    = rrMs;

  // CONG CHAN CHUYEN DONG: neu tay dang cu dong thi van ghi nhan da co mot dinh
  // (de moc thoi gian lien mach), nhung KHONG dua khoang RR nay vao lich su.
  // Nhip do rat co the la nhip gia do cu dong sinh ra, va no chi lech duoi 30%
  // so voi nhip that nen phep loai ngoai lai o duoi khong bat duoc.
  if (s_rrAcceptEnabled && rrIsAcceptable(rrMs)) {
    pushRR(rrMs);
    s_result.rrAccepted = true;
    s_rejectStreak = 0;
  } else if (s_rrAcceptEnabled) {
    // Bi loai. Neu LIEN TIEP nhieu khoang bi loai thi rat co the chinh TRUNG VI
    // dang sai chu khong phai cac phep do - xem RR_REJECT_STREAK_MAX trong
    // config.h. Xoa lich su de thoat khoi bay khoa cung.
    s_rejectStreak++;
    if (s_rejectStreak >= RR_REJECT_STREAK_MAX) {
      s_rrHead  = 0;
      s_rrCount = 0;
      s_rejectStreak = 0;
      s_result.bpmRaw = 0.0f;   // chua co so dang tin cho toi khi gom du RR moi
    }
  }
  // Neu bi loai: KHONG ghi vao lich su, giu nguyen cac gia tri cu. Nhung van
  // cap nhat s_lastBeatIndex o tren - vi dinh do co the la nhip that ma chi
  // khoang cach bi sai do bo sot nhip truoc do.

  s_result.rrCount = s_rrCount;
  updateRRStats();

  // CHI xuat BPM khi da co it nhat CONF_LOW_MIN_RR khoang RR.
  //
  // MOT khoang RR duy nhat khong du de tin: hai lan bat nhip gia lien tiep la ra
  // ngay mot con so vo ly (da do duoc 195 bpm ngay lan dau). Va ngay ca khi bat
  // dung, bien thien tu nhien giua hai nhip lien tiep luc nghi da la +/-3-5 bpm.
  if (s_rrCount >= CONF_LOW_MIN_RR) {
    float med = medianRR();
    if (med > 1.0f) {
      s_result.bpmRaw = 60000.0f / med;
    }
  }
}

// ----------------------------------------------------------------------------
// CAC HAM CONG KHAI
// ----------------------------------------------------------------------------

void beat_init(float fs) {
  s_fs = fs;

  // Doi thoi gian tro tu mili giay sang so mau, theo fs THUC.
  float refr = (float)BEAT_REFRACTORY_MS * fs / 1000.0f;
  s_refractorySamples = (uint16_t)(refr + 0.5f);
  if (s_refractorySamples < 1) s_refractorySamples = 1;

  beat_reset();
}

void beat_reset() {
  s_prevX     = 0.0f;
  s_havePrevX = false;

  for (uint8_t i = 0; i < SSF_WINDOW_SAMPLES; i++) s_slopeBuf[i] = 0.0f;
  s_slopeHead  = 0;
  s_slopeCount = 0;
  s_ssfSum     = 0.0f;

  for (uint8_t i = 0; i < BEAT_MA_PEAK_SAMPLES; i++) s_maPeakBuf[i] = 0.0f;
  s_maPeakHead  = 0;
  s_maPeakCount = 0;
  s_maPeakSum   = 0.0f;

  for (uint8_t i = 0; i < BEAT_MA_BEAT_SAMPLES; i++) s_maBeatBuf[i] = 0.0f;
  s_maBeatHead  = 0;
  s_maBeatCount = 0;
  s_maBeatSum   = 0.0f;

  s_meanEma     = 0.0f;
  s_haveMeanEma = false;

  s_inBlock       = false;
  s_blockWidth    = 0;
  s_blockMaxSsf   = 0.0f;
  s_blockMaxIndex = 0;

  for (uint16_t i = 0; i < SSF_HIST_SIZE; i++) s_ssfHist[i] = 0.0f;

  s_haveFirstBeat  = false;
  s_lastBeatIndex  = 0.0f;
  s_lastBeatSample = 0;

  for (uint8_t i = 0; i < RR_HISTORY_MAX; i++) s_rrHist[i] = 0.0f;
  s_rrHead  = 0;
  s_rrCount = 0;
  s_rrAcceptEnabled = true;
  s_rejectStreak = 0;

  s_result.newBeat    = false;
  s_result.beatIndex  = 0.0f;
  s_result.peakSample = 0;
  s_result.rrMs       = 0.0f;
  s_result.rrAccepted = false;
  s_result.bpmRaw     = 0.0f;
  s_result.rrCount    = 0;
  s_result.rrCv       = 0.0f;
  s_result.rmssd      = 0.0f;
  s_result.sdnn       = 0.0f;
  s_result.ssf        = 0.0f;
  s_result.threshold  = 0.0f;
}

const BeatResult* beat_update(float x, uint32_t index) {
  // Ba truong nay chi co y nghia DUNG MOT MAU (mau vua xac nhan nhip). Xoa ngay
  // dau ham; neu co nhip thi confirmBeat() se dat lai.
  //
  // LOI GHI LOG DA GAP: truoc day chi xoa newBeat ma khong xoa rrMs, nen cot
  // rr_ms trong file CSV lap lai gia tri cu o MOI dong. Khi phan tich file thi
  // tuong nhu co hang tram khoang RR trong khi thuc te chi co hon chuc - de dan
  // den ket luan sai ve chat luong bo do nhip.
  s_result.newBeat    = false;
  s_result.rrMs       = 0.0f;
  s_result.rrAccepted = false;

  // ==========================================================================
  // TANG 2 - SLOPE SUM FUNCTION
  // ==========================================================================
  float slope = 0.0f;
  if (s_havePrevX) {
    float diff = x - s_prevX;
    // CHI cong phan doc LEN. Doc xuong coi nhu bang 0. Day la toan bo bi quyet
    // cua SSF: suon len tam thu doc gap 3-4 lan suon len cua song dicrotic,
    // nen sau khi cong don chi phan doc len, khoang cach giua chung gian rong ra.
    if (diff > 0.0f) slope = diff;
  }
  s_prevX     = x;
  s_havePrevX = true;

  // Tong chay: cong phan tang moi vao, tru phan tang cu nhat ra khoi cua so.
  // Nho vay moi mau chi ton 1 phep cong va 1 phep tru, khong can vong lap.
  if (s_slopeCount < SSF_WINDOW_SAMPLES) {
    s_ssfSum += slope;
    s_slopeBuf[s_slopeHead] = slope;
    s_slopeCount++;
  } else {
    s_ssfSum -= s_slopeBuf[s_slopeHead];
    s_ssfSum += slope;
    s_slopeBuf[s_slopeHead] = slope;
  }
  s_slopeHead = (uint8_t)((s_slopeHead + 1) % SSF_WINDOW_SAMPLES);

  float ssf = s_ssfSum;
  if (ssf < 0.0f) ssf = 0.0f;  // an toan truoc sai so lam tron

  // --- BINH PHUONG (bat buoc, theo dung thuat toan TERMA goc) ---
  //
  // LOI DA GAP THUC TE (nap thu 08/09/2026): lan viet dau tien BO SOT buoc nay.
  // Hau qua do duoc: bo do nhip chi bat duoc 12 nhip trong 14,4 giay (= 50/phut)
  // trong khi nhip that khoang 75-85 - tuc BO SOT khoang 40% so nhip. Co khoang
  // trong RR toi 6,3 giay (mat lien cả chuc nhip). Chuoi RR loan -> do deu nhip
  // luon = 0 -> SQI khong bao gio vuot 60 -> SpO2 bi chan hoan toan.
  // MOT loi nay gay ra ca ba trieu chung.
  //
  // TAI SAO BINH PHUONG LAI CAN: nguong o tang 3 so sanh hai trung binh truot
  // voi nhau. Neu dinh nhip chi cao gap 3 lan nen nhieu thi hai trung binh do
  // rat gan nhau va nguong hay bi truot. Binh phuong len thi ty le do thanh
  // 3^2 = 9 lan - khoang cach gian ra theo LUY THUA 2, nen nguong bat rat chac.
  // Day chinh la ly do Elgendi 2013 dat phep binh phuong vao thuat toan goc.
  float y = ssf * ssf;

  s_ssfHist[index & SSF_HIST_MASK] = y;
  s_result.ssf = y;  // ghi ra CSV gia tri DA binh phuong, de so sanh duoc voi nguong

  // ==========================================================================
  // TANG 3 - HAI TRUNG BINH TRUOT VA NGUONG THICH NGHI
  //
  // LOI SO 2 TRONG DANH SACH LOI DA GAP: neu chia tong cho KICH THUOC MANG khi
  // mang chua day thi ket qua bi keo tut xuong cho toi luc day. Vi vay moi
  // trung binh o day deu chia cho SO PHAN TU THAT SU CO (s_maPeakCount,
  // s_maBeatCount), khong phai cho kich thuoc mang.
  // ==========================================================================
  if (s_maPeakCount < BEAT_MA_PEAK_SAMPLES) {
    s_maPeakSum += y;
    s_maPeakBuf[s_maPeakHead] = y;
    s_maPeakCount++;
  } else {
    s_maPeakSum -= s_maPeakBuf[s_maPeakHead];
    s_maPeakSum += y;
    s_maPeakBuf[s_maPeakHead] = y;
  }
  s_maPeakHead = (uint8_t)((s_maPeakHead + 1) % BEAT_MA_PEAK_SAMPLES);
  float maPeak = s_maPeakSum / (float)s_maPeakCount;

  if (s_maBeatCount < BEAT_MA_BEAT_SAMPLES) {
    s_maBeatSum += y;
    s_maBeatBuf[s_maBeatHead] = y;
    s_maBeatCount++;
  } else {
    s_maBeatSum -= s_maBeatBuf[s_maBeatHead];
    s_maBeatSum += y;
    s_maBeatBuf[s_maBeatHead] = y;
  }
  s_maBeatHead = (uint8_t)((s_maBeatHead + 1) % BEAT_MA_BEAT_SAMPLES);
  float maBeat = s_maBeatSum / (float)s_maBeatCount;

  // Muc trung binh chung cua SSF, cap nhat cham. Dung de tao mot khoang du tru
  // nho phia tren maBeat, tranh viec nhieu li ti cung vuot nguong.
  // Khoi tao bang chinh gia tri dau tien (khong phai 0) - lai la loi so 2.
  if (!s_haveMeanEma) {
    s_meanEma     = y;
    s_haveMeanEma = true;
  } else {
    s_meanEma = 0.99f * s_meanEma + 0.01f * y;
  }

  float threshold = maBeat + BEAT_THRESHOLD_BETA * s_meanEma;
  s_result.threshold = threshold;

  // ==========================================================================
  // TIM "KHOI QUAN TAM" (block of interest)
  // Mot doan lien tuc ma maPeak vuot len tren nguong. Dinh nam trong doan do.
  // ==========================================================================
  bool above = (maPeak > threshold);

  if (above) {
    if (!s_inBlock) {
      // Bat dau mot khoi moi
      s_inBlock       = true;
      s_blockWidth    = 0;
      s_blockMaxSsf   = y;
      s_blockMaxIndex = index;
    }
    s_blockWidth++;
    if (y > s_blockMaxSsf) {
      s_blockMaxSsf   = y;
      s_blockMaxIndex = index;
    }
  } else if (s_inBlock) {
    // Khoi vua ket thuc - bay gio moi quyet dinh no co phai mot nhip khong.
    s_inBlock = false;

    // Loc 1: khoi qua hep chi la mot gai nhieu ngan, khong phai nhip.
    bool wideEnough = (s_blockWidth >= BEAT_MIN_BLOCK_SAMPLES);

    // Loc 2: THOI GIAN TRO. Sau mot nhip, cam nhan nhip moi trong 300 ms.
    // Day la tuyen phong thu THU BA chong dem doi nhip (thu nhat la SSF lam bep
    // song dicrotic, thu hai la nguong thich nghi).
    bool refractoryOk = true;
    if (s_haveFirstBeat) {
      uint32_t since = s_blockMaxIndex - s_lastBeatSample;
      refractoryOk = (since >= s_refractorySamples);
    }

    // Loc 3: phai co san mau ke tiep sau dinh de noi suy parabol. Vi khoi da
    // ket thuc nen index hien tai chac chan lon hon s_blockMaxIndex, dieu kien
    // nay luon dung - kiem tra cho chac.
    bool haveNextSample = (index > s_blockMaxIndex);

    // Loc 4: NGUONG PHAI DA "AM" DU.
    //
    // LOI DA GAP THUC TE (09/09/2026): nhom bao "so HR dau tien bi lech".
    // Nguyen nhan: ngay sau beat_reset(), hai trung binh truot deu RONG. Trung
    // binh dai (maBeat) luc do duoc tinh tren vai mau le te chu khong phai tren
    // tron mot chu ky nhip, nen nguong maBeat + beta*mean HOAN TOAN VO NGHIA
    // trong khoang 0,66 giay dau. Nhip "bat" duoc trong khoang do la nhip GIA,
    // va no roi dung vao con so hien ra dau tien.
    //
    // Day chinh la LOI SO 2 trong danh sach loi cu cua du an (trung binh tinh
    // tren mang chua day), chi khac cho ap dung.
    //
    // Cach sua: chua nhan nhip nao cho toi khi cua so dai da day du BEAT_MA_BEAT
    // _SAMPLES mau. Ton them 0,66 giay nhung bo han duoc nhip gia dau tien.
    bool thresholdReady = (s_maBeatCount >= BEAT_MA_BEAT_SAMPLES);

    if (wideEnough && refractoryOk && haveNextSample && thresholdReady &&
        s_blockMaxSsf > 0.0f) {
      confirmBeat(s_blockMaxIndex);
    }
  }

  return &s_result;
}

const BeatResult* beat_getResult() {
  return &s_result;
}

void beat_setRRAccept(bool enabled) {
  s_rrAcceptEnabled = enabled;
}

uint8_t beat_confidence(float sqi) {
  if (s_rrCount < CONF_LOW_MIN_RR || s_result.bpmRaw <= 0.0f) return CONF_NONE;
  if (s_rrCount >= CONF_HIGH_MIN_RR && sqi >= CONF_HIGH_MIN_SQI) return CONF_HIGH;
  if (s_rrCount >= CONF_MEDIUM_MIN_RR) return CONF_MEDIUM;
  return CONF_LOW;
}
