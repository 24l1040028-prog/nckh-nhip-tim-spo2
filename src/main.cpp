#include <Arduino.h>

#include "config.h"
#include "readings.h"

#include "sensors.h"
#include "filters.h"
#include "beat.h"
#include "motion.h"
#include "sqi.h"
#include "kalman.h"
#include "spo2.h"
#include "safety.h"
#include "buzzer.h"
#include "display.h"
#include "logger.h"

// ============================================================================
// main.cpp - CHI DIEU PHOI. KHONG chua mot cong thuc xu ly tin hieu nao.
//
// Nhiem vu duy nhat cua file nay: goi cac module theo DUNG THU TU, moi mau mot
// lan, va gom ket qua lai cho man hinh va bo ghi log doc.
//
// THU TU CHUOI XU LY (moi mau di qua tuan tu tu tren xuong):
//
//   sensors    -> doc 2 cam bien, tach DC, chuan hoa ti le (I-DC)/DC
//   motion     -> tinh muc rung lac tu gia toc  (CHI de danh gia chat luong)
//   filters    -> loc thong dai Butterworth 0,5-8 Hz cho ca hai kenh
//   beat       -> SSF -> nguong thich nghi -> noi suy parabol -> khoang RR -> BPM tho
//   sqi        -> do lech + tuoi mau + do deu nhip, nhan cong chan chuyen dong
//   kalman     -> lam muot BPM, muc do lam muot tu dieu chinh theo SQI
//   spo2       -> ty le do/hong ngoai theo tung nhip
//   safety     -> kiem tra gioi han sinh ly (lop doc lap cuoi cung)
//   display    -> ve man hinh (5 lan/giay)
//   logger     -> ghi CSV neu dang bat
//
// CHAY MOT LUONG, KHONG chia hai core.
// Ban truoc chia hai task tren hai core de chay FFT rieng. Ban nay khong con
// FFT nen khong can - va bo di thi tranh duoc mot loi kho tim: hai task cung
// dung chung doi tuong Wire (bus I2C) ma khong co khoa bao ve.
// Tai CPU do duoc chi khoang 15%, trong do phan lon la ve man hinh OLED.
// ============================================================================

// --- Nhip lay mau ---
static uint32_t nextSampleUs = 0;
static float    g_fs = (float)SAMPLE_RATE_HZ;  // fs THUC, do luc khoi dong

// --- Bo loc cho hai kenh quang hoc ---
// Moi kenh mot doi tuong rieng de trang thai khong lan sang nhau, nhung CUNG
// mot bo he so - dieu nay bat buoc de ty le SpO2 tinh dung.
static BandpassFilter g_irFilter;
static BandpassFilter g_redFilter;

// --- Theo doi ngon tay ---
static bool     g_prevFinger      = false;
static uint32_t g_fingerStartMs   = 0;  // luc dat ngon tay
static uint32_t g_fingerLostMs    = 0;  // luc mat ngon tay

// --- Goi ket qua dung chung ---
static Readings g_readings;

// --- Dem tan so thuc de in ra moi giay ---
static uint32_t g_fsCount    = 0;
static uint32_t g_fsWindowMs = 0;

// --- DO THOI GIAN RA SO (tu dong, in ra Serial mot lan moi lan dat ngon tay) ---
//
// Day la so lieu QUAN TRONG NHAT cua ca thiet ke nay - toan bo cac ky thuat
// snap DC, AGC nhay mot buoc, nap trang thai bo loc, cua so SQI truot deu sinh
// ra de rut ngan hai con so nay. Bao cao NCKH can chung, do tren ca 3 nguoi.
//
// Do bang CHI SO MAU chia cho fs THUC, khong dung millis() - nen chinh xac toi
// 20 ms va khong bi anh huong boi viec ve man hinh chiem bus I2C.
static bool g_reportedHr   = false;
static bool g_reportedSpo2 = false;

// --- Dem lui thoi gian cho on dinh sau khi dat ngon tay ---
// > 0 nghia la dang cho. Xem BEAT_SETTLE_SAMPLES trong config.h.
static uint16_t g_settleCountdown = 0;

// Dem lui sau khi gap mau cham tran bo chuyen doi. Trong khoang nay KHONG tinh
// SpO2, vi dinh song bi cat cut lam moi phep do bien do sai - va kieu hong nay
// nguy hiem o cho no van cho ra mot con so trong khoang hop le.
// 100 mau = 2 giay, du de AGC keo do sang xuong va tin hieu on dinh lai.
static uint16_t g_satCountdown = 0;

// Muc do tin cay CAO NHAT dat duoc trong lan do vua roi.
// Dung de quyet dinh co duoc phep giu lai gia tri BPM cu khi dat lai ngon tay
// hay khong - xem giai thich o cho goi kalman_softReset().
static uint8_t g_lastSessionBestConf = CONF_NONE;

// In mot moc thoi gian do duoc.
static void reportMilestone(const __FlashStringHelper *what, uint32_t sampleIndex) {
  Serial.print(F("# [DO THOI GIAN] "));
  Serial.print(what);
  Serial.print(F(" sau "));
  Serial.print((float)sampleIndex / g_fs, 2);
  Serial.println(F(" giay ke tu luc dat ngon tay"));
}

static SensorSample g_sample;

// ----------------------------------------------------------------------------
// Xoa toan bo trang thai do luong. Goi khi dat ngon tay hoac mat ngon tay.
// ----------------------------------------------------------------------------
static void resetPipeline() {
  beat_reset();
  sqi_reset();
  spo2_reset();
  motion_reset();
  safety_reset();
}

// ----------------------------------------------------------------------------
// Bao dong bang coi va mo-to rung.
// ----------------------------------------------------------------------------
// Moi hieu biet ve "muc dien nao la keu" nam trong buzzer.cpp. O day chi goi
// buzzer_on() / buzzer_off(), khong bao gio dung digitalWrite cho chan coi.
// Mo-to rung thi khac: no la dong co mot chieu, dung digitalWrite binh thuong.
static void updateAlarmOutputs(bool alarming) {
  static bool     lastState = false;
  static uint32_t lastToggleMs = 0;
  static bool     pulseOn = false;

  if (!alarming) {
    if (lastState) {
      buzzer_off();
      digitalWrite(PIN_MOTOR, LOW);
      lastState = false;
      pulseOn = false;
    }
    return;
  }

  uint32_t now = millis();
  if (!lastState) {
    // Vua bat dau bao dong - keu ngay lap tuc, khong cho het chu ky.
    lastState    = true;
    pulseOn      = true;
    lastToggleMs = now;
    buzzer_on();
    digitalWrite(PIN_MOTOR, HIGH);
    return;
  }

  // Keu ngat quang: de nhan biet hon keu lien tuc, va do ton dien hon.
  uint16_t chuKy = pulseOn ? BUZZER_ON_MS : BUZZER_OFF_MS;
  if (now - lastToggleMs >= chuKy) {
    lastToggleMs = now;
    pulseOn = !pulseOn;
    if (pulseOn) {
      buzzer_on();
    } else {
      buzzer_off();
    }
    digitalWrite(PIN_MOTOR, pulseOn ? HIGH : LOW);
  }
}

// ============================================================================
// SETUP - chay MOT LAN khi cap dien
// ============================================================================
void setup() {
  Serial.begin(SERIAL_BAUD);
  uint32_t t0 = millis();
  while (!Serial && (millis() - t0) < 2000) {
    // cho cong USB san sang, toi da 2 giay
  }

  // SUA 16/10/2026: bo PIN_LED. Den bao trang thai da go khoi so do mach, va
  // GPIO2 cu cua no bay gio la chan COI - xem giai thich trong config.h muc 1.
  pinMode(PIN_MOTOR, OUTPUT);
  digitalWrite(PIN_MOTOR, LOW);

  // COI: phai goi buzzer_begin(), TUYET DOI khong tu dat muc dien o day.
  //
  // LOI DA GAP (10/09/2026): cho nay truoc viet digitalWrite(PIN_BUZZER, LOW)
  // voi y dinh "tat coi cho chac". Nhung coi duoc dau NGUOC CUC nen LOW chinh la
  // muc KEU -> coi ru len ngay tu luc cap dien va khong bao gio tat, du moi logic
  // bao dong deu dung.
  // Kien thuc "muc nao la keu" chi duoc nam o DUNG MOT CHO: buzzer.cpp.
  buzzer_begin();

  Serial.println();
  Serial.println(F("# ================================================================"));
  Serial.println(F("# Gang tay do nhip tim & SpO2 - chuoi loc nhieu tang"));
  Serial.println(F("#"));
  Serial.println(F("# Chuoi xu ly:"));
  Serial.println(F("#   tang 0: tach DC + chuan hoa ti le (I-DC)/DC"));
  Serial.println(F("#   tang 1: Butterworth thong dai 0,5-8 Hz (2 khau biquad)"));
  Serial.println(F("#   tang 2: Slope Sum Function  - loai song dicrotic"));
  Serial.println(F("#   tang 3: nguong thich nghi   - khong co nguong cung nao"));
  Serial.println(F("#   tang 4: noi suy parabol     - sai so vi tri dinh ~4 ms"));
  Serial.println(F("#   tang 5: loc khoang RR + trung vi"));
  Serial.println(F("#   tang 6: Kalman 1 chieu, do lam muot theo chat luong tin hieu"));
  Serial.println(F("# ================================================================"));

  if (!sensors_begin()) {
    Serial.println(F("# CANH BAO: co cam bien khong phan hoi. Van chay tiep."));
  }
  if (!display_begin()) {
    Serial.println(F("# CANH BAO: khong khoi tao duoc OLED. Van chay tiep."));
  } else {
    display_showMessage("Dang do fs...", "Cho 3 giay");
  }

  // --- Do tan so lay mau THUC ---
  // Moi he so bo loc VA moi moc thoi gian nhip deu tinh theo con so nay.
  // Sai fs 1% = sai BPM khoang 0,7 bpm - day la nguon sai so HE THONG lon nhat
  // cua ca may, lon hon moi loai nhieu cong lai.
  g_fs = sensors_measureFs();

  // --- Khoi tao cac module theo fs THUC ---
  bandpass_init(&g_irFilter,  g_fs);
  bandpass_init(&g_redFilter, g_fs);
  beat_init(g_fs);
  motion_init();
  sqi_init();
  kalman_init();
  spo2_init();
  safety_init();
  logger_begin();

  // Xoa goi ket qua
  g_readings.bpm         = 0.0f;
  g_readings.bpmRaw      = 0.0f;
  g_readings.spo2        = 0.0f;
  g_readings.R           = 0.0f;
  g_readings.pi          = 0.0f;
  g_readings.sqi         = 0.0f;
  g_readings.piCv        = 0.0f;
  g_readings.contact     = CONTACT_CHECKING;
  g_readings.confidence  = CONF_NONE;
  g_readings.uncertainty = 0.0f;
  g_readings.skewScore   = 0.0f;
  g_readings.piScore     = 0.0f;
  g_readings.regScore    = 0.0f;
  g_readings.rmssd       = 0.0f;
  g_readings.sdnn        = 0.0f;
  g_readings.rrCv        = 0.0f;
  g_readings.rrCount     = 0;
  g_readings.finger      = false;
  g_readings.accelRms    = 0.0f;
  g_readings.still       = false;
  g_readings.alarming    = false;
  g_readings.alarmReason = "";
  g_readings.irFiltered  = 0.0f;
  g_readings.trustworthy = false;

  Serial.println(F("# San sang. Dat ngon tro len cam bien."));
  Serial.println(F("# Go 'c' roi Enter de bat dau ghi CSV."));

  nextSampleUs = micros() + SAMPLE_PERIOD_US;
  g_fsWindowMs = millis();
}

// ============================================================================
// LOOP - chay lien tuc, KHONG BAO GIO dung delay()
// ============================================================================
void loop() {
  uint32_t nowUs = micros();

  // ------------------------------------------------------------------------
  // NHIP LAY MAU
  // Dung so sanh kieu (int32_t)(a - b) >= 0 thay vi a >= b, de van dung khi bo
  // dem micros() quay vong ve 0 (khoang 71 phut mot lan).
  // ------------------------------------------------------------------------
  if ((int32_t)(nowUs - nextSampleUs) >= 0) {
    nextSampleUs += SAMPLE_PERIOD_US;
    // Neu bi tre qua nhieu (vi du vua ve xong man hinh), dat lai moc thay vi co
    // chay bu don dap.
    if ((int32_t)(nowUs - nextSampleUs) > (int32_t)(SAMPLE_RESYNC_LATE * SAMPLE_PERIOD_US)) {
      nextSampleUs = nowUs + SAMPLE_PERIOD_US;
    }

    // Doc HET cac mau dang cho trong FIFO. Quan trong: khi vua ve xong man hinh
    // (chiem bus I2C khoang 23 ms), FIFO se don lai vai mau. Ta phai lay het
    // chung ra, va vi moc thoi gian tinh theo CHI SO MAU chu khong phai
    // millis(), viec doc don cum nay hoan toan khong lam sai khoang RR.
    while (sensors_read(&g_sample)) {
      g_fsCount++;
      uint32_t nowMs = millis();

      // ================== THEO DOI NGON TAY ==================
      if (g_sample.justAcquired) {
        g_fingerStartMs = nowMs;
        g_reportedHr    = false;   // do lai thoi gian cho lan dat ngon tay nay
        g_reportedSpo2  = false;
        g_settleCountdown = BEAT_SETTLE_SAMPLES;
        resetPipeline();

        // Nap trang thai xac lap cho bo loc. Vi muc DC vua duoc snap nen mau
        // chuan hoa dau tien bang 0, khong co cu giat nao - nhung van goi cho
        // dung nguyen tac va de phong truong hop khac.
        bandpass_prime(&g_irFilter,  g_sample.ir_norm);
        bandpass_prime(&g_redFilter, g_sample.red_norm);

        // --- Co duoc giu lai gia tri BPM cu khong? ---
        //
        // Y dinh ban dau: dat lai ngon tay trong vong 10 giay thi rat co the van
        // la nguoi do, nen giu gia tri cu de ra so nhanh hon.
        //
        // LOI DA GAP THUC TE: nhom bao "lan 1 lan 2 dung, cang thu nhieu cang
        // sai". Nguyen nhan chinh la day - neu lan do truoc ra so SAI thi lan sau
        // THUA KE luon cai sai do, va phai mat nhieu nhip moi keo ve duoc. Thu
        // lien tuc thi loi chong len nhau.
        //
        // CACH SUA: chi giu lai gia tri cu khi lan do truoc that su TOT (da dat
        // 3 vach tin cay). Neu lan truoc chua bao gio dat 3 vach thi coi nhu
        // khong dang tin -> quen han, do lai tu dau.
        bool recentlyLost = (g_fingerLostMs > 0 && (nowMs - g_fingerLostMs) < REACQUIRE_WINDOW_MS);
        if (recentlyLost && g_lastSessionBestConf >= CONF_HIGH) {
          kalman_softReset();
        } else {
          kalman_reset();
        }
        g_lastSessionBestConf = CONF_NONE;  // bat dau theo doi lai cho lan nay
      }
      if (g_prevFinger && !g_sample.finger) {
        g_fingerLostMs = nowMs;
      }
      g_prevFinger = g_sample.finger;

      // ================== TANG: CHUYEN DONG ==================
      // Luon cap nhat, ke ca khi khong co ngon tay.
      motion_update(g_sample.ax, g_sample.ay, g_sample.az);

      if (!g_sample.finger) {
        // Khong co ngon tay: khong chay chuoi loc. Xoa cac gia tri hien thi de
        // khong hien so "ma" cua lan do truoc.
        g_readings.finger      = false;
        g_readings.bpm         = 0.0f;
        g_readings.bpmRaw      = 0.0f;
        g_readings.spo2        = 0.0f;
        g_readings.pi          = 0.0f;
        g_readings.sqi         = 0.0f;
        g_readings.piCv        = 0.0f;
        g_readings.contact     = CONTACT_CHECKING;
        g_readings.confidence  = CONF_NONE;
        g_readings.irFiltered  = 0.0f;
        g_readings.trustworthy = false;
        g_readings.alarming    = false;
        g_readings.alarmReason = "";
        g_readings.accelRms    = motion_getRms();
        g_readings.still       = motion_isStill();
        g_readings.motionHold  = false;
        continue;
      }

      // ================== TANG 1: LOC THONG DAI ==================
      // Chay bo loc LUON, ke ca trong giai doan cho on dinh - de bo loc "am"
      // san, khong bi qua do vao dung luc bat dau do that.
      float irF  = bandpass_process(&g_irFilter,  g_sample.ir_norm);
      float redF = bandpass_process(&g_redFilter, g_sample.red_norm);

      // ================== GIAI DOAN CHO ON DINH ==================
      // Trong ~2 giay dau, muc DC con dang bam theo ngon tay dang ep xuong nen
      // tin hieu ra khoi bo loc con bi meo. Neu cho bo do nhip an du lieu nay,
      // no se bat ra "nhip" gia - da do duoc 195 bpm ngay lan do dau tien.
      // Xem BEAT_SETTLE_SAMPLES trong config.h.
      if (g_settleCountdown > 0) {
        g_settleCountdown--;
        if (g_settleCountdown == 0) {
          // Vua het thoi gian cho: xoa sach trang thai hai module de chung bat
          // dau tu du lieu SACH, khong mang theo trung binh truot bi nhiem ban.
          beat_reset();
          sqi_reset();
        }
        // Van nap mau vao bo dem song cua SpO2 de no co du lieu san.
        spo2_pushSample(irF, redF, g_sample.index);
        g_readings.finger     = true;
        g_readings.irFiltered = irF;
        g_readings.accelRms   = motion_getRms();
        g_readings.still      = motion_isStill();
        g_readings.motionHold = false;
        g_readings.contact    = CONTACT_CHECKING;
        continue;
      }

      // ================== CONG CHAN CHUYEN DONG ==================
      // Thiet bi nay CHI DO O TRANG THAI NGHI. Neu tay dang cu dong - du chi la
      // cu dong tinh tien nhe va van giu tiep xuc - thi van chay bo do dinh
      // (de giu trang thai bo loc lien mach) nhung KHONG ghi khoang RR moi.
      // So tren man hinh se GIU NGUYEN gia tri tot cuoi cung thay vi bi so rac
      // ghi de len.
      //
      // Day la CONG CHAN, khong phai bu nhieu: khong co tin hieu nao tu gia toc
      // bi tru vao PPG. Xem rang buoc de tai trong CLAUDE.md.
      bool stillNow = motion_isStill();
      beat_setRRAccept(stillNow);

      // ================== TANG 2-5: TIM NHIP VA TINH BPM ==================
      const BeatResult *beat = beat_update(irF, g_sample.index);

      // ================== SpO2: nap mau, danh dau nhip ==================
      spo2_pushSample(irF, redF, g_sample.index);
      if (beat->newBeat) {
        spo2_onBeat(beat->peakSample);
      }

      // ================== CHI SO CHAT LUONG ==================
      sqi_update(irF, beat->rrCv, beat->rrCount);
      float sqi = sqi_get();
      float pi  = sqi_getPI();

      // ================== TANG 6: KALMAN ==================
      // Chi cap nhat khi vua co mot nhip VA khoang RR do duoc chap nhan.
      if (beat->newBeat && beat->rrAccepted && beat->bpmRaw > 0.0f) {
        kalman_update(beat->bpmRaw, sqi);
      }

      // ================== SpO2: tinh ==================
      // Neu gan day co mau cham tran bo chuyen doi thi bo qua, vi dinh song bi
      // cat cut lam ty le R sai hoan toan.
      if (g_sample.saturated) g_satCountdown = BEAT_SETTLE_SAMPLES;
      if (g_satCountdown > 0) g_satCountdown--;

      uint32_t msSinceFinger = nowMs - g_fingerStartMs;
      spo2_update(sqi, pi, stillNow, msSinceFinger, g_satCountdown == 0);

      // ================== GOM KET QUA ==================
      g_readings.finger      = true;
      g_readings.irFiltered  = irF;
      g_readings.bpmRaw      = beat->bpmRaw;
      g_readings.bpm         = kalman_getBpm();
      g_readings.uncertainty = kalman_getUncertainty();
      // --- SpO2 kem theo TUOI cua no ---
      // Neu qua lau chua cap nhat that su thi KHONG duoc hien nhu mot phep do
      // moi. Xem SPO2_STALE_MS trong config.h: da tung hien 98% suot 30 giay
      // trong khi may kep doi chieu da tut xuong 96%.
      uint32_t spo2Age = spo2_getAgeMs(nowMs);
      g_readings.spo2Stale = (spo2Age > SPO2_STALE_MS);
      if (spo2Age > SPO2_EXPIRE_MS) {
        g_readings.spo2 = 0.0f;   // qua han han - khong hien nua, tha "--" con hon so sai
      } else {
        g_readings.spo2 = spo2_get();
      }
      g_readings.R           = spo2_getR();
      g_readings.pi          = pi;
      g_readings.sqi         = sqi;
      g_readings.piCv        = sqi_getPiCv();
      g_readings.contact     = sqi_getContact();
      g_readings.confidence  = beat_confidence(sqi);
      // Ghi nho muc tin cay cao nhat dat duoc trong lan do nay.
      if (g_readings.confidence > g_lastSessionBestConf) {
        g_lastSessionBestConf = g_readings.confidence;
      }
      g_readings.skewScore   = sqi_getSkewScore();
      g_readings.piScore     = sqi_getPiScore();
      g_readings.regScore    = sqi_getRegScore();
      g_readings.rmssd       = beat->rmssd;
      g_readings.sdnn        = beat->sdnn;
      g_readings.rrCv        = beat->rrCv;
      g_readings.rrCount     = beat->rrCount;
      g_readings.accelRms    = motion_getRms();
      g_readings.still       = stillNow;
      // Dang tam dung do vi cu dong (va da tung co so de giu). Dung de bao cho
      // nguoi dung biet so dang DUNG YEN co chu dich, khong phai may bi treo.
      g_readings.motionHold  = (!stillNow) && (g_readings.bpm > 0.0f);

      // Danh dau cua so du tin cay cho mo hinh Mahalanobis o giai doan sau.
      g_readings.trustworthy = (sqi >= SQI_MIN_FOR_FEATURE)
                            && motion_isStill()
                            && (beat->rrCount >= FEATURE_MIN_RR)
                            && (g_readings.confidence == CONF_HIGH);

      // ================== LOP AN TOAN SINH LY ==================
      // Doc lap hoan toan: khong phu thuoc SQI, khong phu thuoc muc tin cay.
      // Xem giai thich hai cai bay da tranh o dau file safety.h.
      safety_update(nowMs, g_readings.bpm, g_readings.spo2);
      g_readings.alarming    = safety_isAlarming();
      g_readings.alarmReason = safety_getReason();

      // ================== DO THOI GIAN RA SO ==================
      // Dung DUNG dieu kien ma man hinh dung de quyet dinh hien so hay hien "--",
      // de con so do duoc phan anh trai nghiem THAT cua nguoi dung, khong phai
      // mot moc noi bo nao khac.
      if (!g_reportedHr && g_readings.sqi >= SQI_MIN_TO_SHOW && g_readings.bpm > 0.0f) {
        g_reportedHr = true;
        reportMilestone(F("HIEN NHIP TIM"), g_sample.index);
      }
      if (!g_reportedSpo2 && g_readings.spo2 > 0.0f) {
        g_reportedSpo2 = true;
        reportMilestone(F("HIEN SpO2    "), g_sample.index);
      }

      // ================== GHI CSV ==================
      logger_writeSample(g_sample.index, g_sample.ir_raw, g_sample.red_raw,
                         g_sample.ir_dc, g_sample.red_dc,
                         beat->ssf, beat->threshold,
                         beat->newBeat, beat->rrMs, &g_readings);
    }

    sensors_updateAGC();
  }

  // ------------------------------------------------------------------------
  // NGOAI NHIP LAY MAU - cac viec khong can chay dung 50 Hz
  // ------------------------------------------------------------------------
  logger_poll(&g_readings);
  display_update(&g_readings);
  updateAlarmOutputs(g_readings.alarming);

  // --- Moi 1 giay: in mot dong trang thai ---
  //
  // SUA 16/10/2026: da BO dong dao muc den LED o day.
  // Den LED khong con trong so do mach, va chan GPIO2 cu cua no bay gio la
  // chan COI. Neu con dao muc moi giay thi coi se keu 1 giay im 1 giay mai mai
  // - dung trieu chung da gap tu 12/10 den 16/10/2026.
  uint32_t nowMs = millis();
  if (nowMs - g_fsWindowMs >= 1000) {
    float fsNow = (float)g_fsCount * 1000.0f / (float)(nowMs - g_fsWindowMs);
    g_fsWindowMs = nowMs;
    g_fsCount = 0;

    // Khong in dong trang thai khi dang ghi CSV - se lam ban file.
    if (!logger_isStreaming()) {
      // ir_raw giup nhin thay ngon tay co lam cam bien "sang len" khong.
      // KHONG co ngon tay: ir_raw khoang 1000-1500.
      // Dat ngon tay dung cach: phai len hang chuc nghin.
      // Neu dat ngon tay ma so nay khong nhuc nhich -> cam bien sai huong,
      // con phim bao ve chua boc, hoac dat nham thiet bi khac.
      Serial.print(F("# fs="));       Serial.print(fsNow, 1);
      Serial.print(F(" ir="));        Serial.print(g_sample.ir_raw);
      Serial.print(F(" den="));       Serial.print(sensors_getBrightness());
      Serial.print(F(" | ngon_tay=")); Serial.print(g_readings.finger ? F("CO") : F("khong"));
      Serial.print(F(" | HR="));      Serial.print(g_readings.bpm, 0);
      Serial.print(F("+-"));          Serial.print(g_readings.uncertainty, 1);
      Serial.print(F(" vach="));      Serial.print(g_readings.confidence);
      Serial.print(F(" | SpO2="));    Serial.print(g_readings.spo2, 0);
      if (g_readings.spo2Stale && g_readings.spo2 > 0.0f) Serial.print(F("*CU"));
      // CHAN DOAN SpO2: binh thuong acIr phai LON HON acRed dang ke (R ~ 0,44).
      // Neu hai so nay xap xi nhau thi R tien ve 1,0 va SpO2 tut xuong ~85%.
      Serial.print(F(" R="));         Serial.print(g_readings.R, 3);
      Serial.print(F(" (ir="));       Serial.print(spo2_getAcIr(), 4);
      Serial.print(F(" red="));       Serial.print(spo2_getAcRed(), 4);
      Serial.print(F(")"));
      if (g_satCountdown > 0) Serial.print(F(" [CHAM TRAN ADC]"));
      Serial.print(F(" | PI="));      Serial.print(g_readings.pi, 3);
      // Danh gia tiep xuc theo DO ON DINH cua PI - xem CONTACT_PI_HISTORY trong config.h
      Serial.print(F(" cv="));        Serial.print(g_readings.piCv, 2);
      if (g_readings.finger) {
        switch (g_readings.contact) {
          case CONTACT_WEAK:     Serial.print(F("<EP CHAT HON>"));   break;
          case CONTACT_UNSTABLE: Serial.print(F("<CHUA ON DINH>"));  break;
          case CONTACT_GOOD:     Serial.print(F("<TOT>"));           break;
          default:               Serial.print(F("<dang kiem tra>")); break;
        }
      }
      Serial.print(F(" | SQI="));     Serial.print(g_readings.sqi, 0);
      Serial.print(F(" | rung="));    Serial.print(g_readings.accelRms, 3);
      if (g_readings.motionHold) Serial.print(F(" [GIU YEN TAY]"));
      if (g_readings.alarming) {
        Serial.print(F("  *** CANH BAO: "));
        Serial.print(g_readings.alarmReason);
        Serial.print(F(" ***"));
      }
      Serial.println();
    }
  }
}
