#include "sensors.h"

#include <Wire.h>

#include "MAX30105.h"  // thu vien SparkFun; ten lop la MAX30105 nhung chay ok cho MAX30102
#include "config.h"

// ============================================================================
// sensors.cpp - TANG 0. Xem giai thich tong quat trong sensors.h.
// ============================================================================

static MAX30105 particleSensor;

// --- Trang thai AGC ---
static uint8_t  ledBrightness   = AGC_BRIGHTNESS_INIT;
static uint32_t lastAgcMs       = 0;
static uint8_t  agcJumpCount    = 0;  // da nhay bao nhieu lan trong lan dat ngon tay nay
static uint16_t samplesSinceFinger = 0;   // dem mau ke tu luc phat hien ngon tay

// --- Trang thai tach DC bang EMA ---
static float irDc    = 0.0f;
static float redDc   = 0.0f;
static bool  dcReady = false;  // false = chua co mau nao, lan dau gan thang gia tri tho

// --- Trang thai phat hien ngon tay (co tre + chong rung) ---
static bool     fingerPresent  = false;
static uint8_t  belowExitCount = 0;  // dem so mau lien tuc nam duoi nguong ra
static uint32_t fingerLostMs   = 0;  // moc thoi gian mat ngon tay, de biet khi nao tra do sang ve muc khoi tao

// Co bao "vua co mau cham tran bo chuyen doi". sensors_updateAGC() doc co nay
// de giam do sang NGAY, khong cho het chu ky 300 ms.
static bool saturatedRecently = false;

// --- Bo dem so thu tu mau ---
static uint32_t sampleIndex = 0;

// ============================================================================
// MPU6050 - doc thang thanh ghi qua Wire, khong dung thu vien
//
// Cach lam: MPU6050 co mot day "o nho" duoc danh so, goi la thanh ghi. Muon
// chinh hay doc gi thi noi dia chi o nho do roi ghi/doc.
// ============================================================================

static const uint8_t MPU_REG_PWR_MGMT_1   = 0x6B;  // nguon / che do ngu
static const uint8_t MPU_REG_SMPLRT_DIV   = 0x19;  // chia tan so lay mau
static const uint8_t MPU_REG_CONFIG       = 0x1A;  // bo loc thong thap so
static const uint8_t MPU_REG_ACCEL_CONFIG = 0x1C;  // tam do gia toc
static const uint8_t MPU_REG_ACCEL_XOUT_H = 0x3B;  // byte dau cua 6 byte gia toc

static bool mpuWrite(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(ADDR_MPU6050);
  Wire.write(reg);
  Wire.write(value);
  return Wire.endTransmission() == 0;
}

static bool mpuBegin() {
  // Danh thuc cam bien. Luc moi cap dien no nam o che do ngu.
  if (!mpuWrite(MPU_REG_PWR_MGMT_1, 0x00)) return false;
  delay(10);  // delay o day duoc phep: dang khoi tao, chua vao vong lap chinh

  // Bo loc thong thap ~21 Hz. Bat buoc: ta lay mau 50 Hz nen theo Nyquist, moi
  // thanh phan tren 25 Hz se bi "gap" xuong thanh nhieu gia trong dai nhip tim.
  mpuWrite(MPU_REG_CONFIG, MPU_DLPF_CFG);

  // Chia tan so noi bo 1000 Hz cho (1 + 19) -> dung 50 Hz, khop MAX30102.
  mpuWrite(MPU_REG_SMPLRT_DIV, MPU_SMPLRT_DIV);

  // Tam do gia toc +/- 4g.
  mpuWrite(MPU_REG_ACCEL_CONFIG, MPU_ACCEL_RANGE_REG);

  return true;
}

static bool mpuReadAccel(float *ax, float *ay, float *az) {
  Wire.beginTransmission(ADDR_MPU6050);
  Wire.write(MPU_REG_ACCEL_XOUT_H);
  // Tham so "false": chua nha bus ra, doc tiep ngay sau day.
  if (Wire.endTransmission(false) != 0) return false;

  if (Wire.requestFrom((uint8_t)ADDR_MPU6050, (uint8_t)6) != 6) return false;

  // Moi truc chiem 2 byte: byte cao truoc, byte thap sau.
  // Phai doc ra bien rieng roi moi ghep. Neu viet gon (Wire.read()<<8)|Wire.read()
  // thi C++ KHONG bao dam ben nao chay truoc -> co the ghep nguoc byte.
  uint8_t xh = Wire.read();
  uint8_t xl = Wire.read();
  uint8_t yh = Wire.read();
  uint8_t yl = Wire.read();
  uint8_t zh = Wire.read();
  uint8_t zl = Wire.read();

  int16_t rawX = (int16_t)(((uint16_t)xh << 8) | xl);
  int16_t rawY = (int16_t)(((uint16_t)yh << 8) | yl);
  int16_t rawZ = (int16_t)(((uint16_t)zh << 8) | zl);

  *ax = (float)rawX / MPU_ACCEL_LSB_PER_G;
  *ay = (float)rawY / MPU_ACCEL_LSB_PER_G;
  *az = (float)rawZ / MPU_ACCEL_LSB_PER_G;
  return true;
}

// ============================================================================
// Quet I2C luc khoi dong - bao tung thiet bi co tra loi hay khong
// ============================================================================

static bool i2cPresent(uint8_t addr) {
  Wire.beginTransmission(addr);
  return Wire.endTransmission() == 0;
}

static void reportBus() {
  Serial.println(F("# --- Kiem tra bus I2C ---"));

  Serial.print(F("#   0x57 MAX30102 : "));
  Serial.println(i2cPresent(ADDR_MAX30102) ? F("OK") : F("KHONG THAY (module ban den hay loi tro keo len 1.8V)"));

  Serial.print(F("#   0x68 MPU6050  : "));
  Serial.println(i2cPresent(ADDR_MPU6050) ? F("OK") : F("KHONG THAY (chan AD0 da noi GND chua?)"));

  Serial.print(F("#   0x3C OLED     : "));
  Serial.println(i2cPresent(ADDR_OLED) ? F("OK") : F("KHONG THAY (kiem tra day VCC/GND man hinh)"));
}

// ============================================================================
// CAC HAM CONG KHAI
// ============================================================================

bool sensors_begin() {
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  Wire.setClock(I2C_CLOCK_HZ);

  reportBus();

  bool ok = true;

  // --- MAX30102 ---
  if (!particleSensor.begin(Wire, I2C_SPEED_FAST)) {
    Serial.println(F("# LOI: khong khoi tao duoc MAX30102"));
    ok = false;
  } else {
    // Thu tu tham so cua thu vien SparkFun:
    //   powerLevel, sampleAverage, ledMode, sampleRate, pulseWidth, adcRange
    // Luu y: sampleRate o day la toc do NOI BO (200 Hz), khong phai toc do hieu
    // dung (50 Hz). Xem giai thich trong config.h muc 4.
    particleSensor.setup(AGC_BRIGHTNESS_INIT,
                         MAX_SAMPLE_AVERAGE,
                         MAX_LED_MODE,
                         MAX_SAMPLE_RATE_HZ,
                         MAX_PULSE_WIDTH,
                         MAX_ADC_RANGE);
    particleSensor.setPulseAmplitudeIR(ledBrightness);
    particleSensor.setPulseAmplitudeRed(ledBrightness);
    particleSensor.setPulseAmplitudeGreen(0);  // MAX30102 khong co den xanh
  }

  // --- MPU6050 ---
  if (!mpuBegin()) {
    Serial.println(F("# LOI: khong khoi tao duoc MPU6050"));
    ok = false;
  }

  // --- Xoa sach trang thai noi bo ---
  dcReady            = false;
  fingerPresent      = false;
  irDc               = 0.0f;
  redDc              = 0.0f;
  ledBrightness      = AGC_BRIGHTNESS_INIT;
  lastAgcMs          = millis();
  agcJumpCount       = 0;
  samplesSinceFinger = 0;
  sampleIndex        = 0;

  return ok;
}

float sensors_measureFs() {
  Serial.println(F("# Dang do tan so lay mau thuc (3 giay, chua can dat ngon tay)..."));

  // ---------------------------------------------------------------------------
  // SUA 13/09/2026 - LOI DA GAP: DEM CA MAU CU CON NAM TRONG BO DEM
  //
  // Ban cu bat dau dem ngay, nen dem luon cac mau DA DON SAN trong FIFO cua cam
  // bien tu luc sensors_begin() (OLED khoi dong chiem bus I2C mat mot luc).
  // SO DO DUOC 12/09: thiet bi in "fs THUC = 50.667 Hz", trong khi dong ho may
  // tinh dem duoc 49,87 mau/giay -> du 2-3 mau trong 3 giay -> moi moc thoi gian
  // nhip ngan di 1,6% -> nhip tim hien ra CAO HON THAT ~1,3 bpm o 80 bpm.
  // Phep doi chieu tu tuong quan KHONG thay duoc loi nay vi dung chung thang
  // thoi gian - phai so voi dong ho ben ngoai moi lo ra.
  //
  // Ba thay doi:
  //   1. Xoa FIFO truoc khi do.
  //   2. Tinh theo KHOANG THOI GIAN tu mau dau den mau cuoi, khong theo cua so
  //      co dinh (cua so co dinh luon lech +/-1 mau o hai dau = +/-0,7%).
  //   3. Dem bang gia tri tra ve cua check() - so mau keo tu FIFO cua cam bien.
  //      KHONG dem bang available(): bo dem cua thu vien SparkFun chi co 4 o
  //      (STORAGE_SIZE = 4), keo ve tu 4 mau tro len mot luc thi available()
  //      chi con thay phan du khi chia 4 -> dem thieu hoac thua.
  // ---------------------------------------------------------------------------
  particleSensor.clearFIFO();
  while (particleSensor.available()) particleSensor.nextSample();

  // Cho mau MOI dau tien - lay moc thoi gian cua no lam diem 0.
  uint32_t waitStartMs = millis();
  while (particleSensor.check() == 0) {
    if (millis() - waitStartMs > FS_FIRST_SAMPLE_TIMEOUT_MS) {
      Serial.println(F("# Cam bien khong tra mau nao -> dung tam fs danh dinh"));
      return (float)SAMPLE_RATE_HZ;
    }
  }
  uint32_t firstUs = micros();
  uint32_t lastUs  = firstUs;
  uint32_t count   = 0;  // so mau den SAU mau dau tien = so chu ky lay mau

  while ((uint32_t)(micros() - firstUs) < FS_MEASURE_MS * 1000UL) {
    uint16_t n = particleSensor.check();
    if (n > 0) {
      count += n;
      lastUs = micros();
    }
  }

  // Bo cac mau vua dung de do ra khoi bo dem cua thu vien.
  while (particleSensor.available()) particleSensor.nextSample();

  float fs = 0.0f;  // 0 -> roi vao nhanh "bat thuong" ben duoi, dung fs danh dinh
  if (count > 0 && lastUs != firstUs) {
    fs = (float)count * 1000000.0f / (float)(uint32_t)(lastUs - firstUs);
  }

  if (fs < FS_MIN_VALID || fs > FS_MAX_VALID) {
    Serial.print(F("# fs do duoc bat thuong ("));
    Serial.print(fs, 1);
    Serial.print(F(" Hz) -> dung tam con so danh dinh "));
    Serial.print(SAMPLE_RATE_HZ);
    Serial.println(F(" Hz"));
    return (float)SAMPLE_RATE_HZ;
  }

  Serial.print(F("# fs THUC = "));
  Serial.print(fs, 3);
  Serial.println(F(" Hz -> moi he so bo loc va moi moc thoi gian tinh theo con so nay"));
  Serial.println(F("#   (Sai fs 1% = sai BPM khoang 0,7 bpm - day la nguon sai so"));
  Serial.println(F("#    HE THONG lon nhat cua ca may, lon hon moi loai nhieu cong lai.)"));
  return fs;
}

bool sensors_read(SensorSample *out) {
  // Keo du lieu moi tu FIFO cua cam bien ve bo nho vi dieu khien.
  particleSensor.check();
  if (!particleSensor.available()) {
    return false;  // chua co mau moi - khong phai loi, cu goi lai vong sau
  }

  uint32_t ir  = particleSensor.getFIFOIR();
  uint32_t red = particleSensor.getFIFORed();
  particleSensor.nextSample();

  // --- Phat hien ngon tay: co TRE (hysteresis) + CHONG RUNG (debounce) ---
  //
  // Hai lop bao ve khac nhau:
  //   Hysteresis : nguong vao (3000) cao hon nguong ra (1800), de gia tri dao
  //                dong quanh mot nguong duy nhat khong gay chop tat.
  //   Debounce   : phai nam duoi nguong ra LIEN TUC 0,3 giay moi coi la mat that.
  //                Chong truong hop ngon tay chi xe dich trong tich tac.
  //
  // Viec bat "co ngon tay" thi lam NGAY (khong cho), chi viec bao "mat ngon tay"
  // moi phai cho - vi bat cham thi nguoi dung phai doi, con bao mat nham thi xoa
  // sach du lieu dang tich luy.
  bool aboveEnter = ((float)ir > (float)FINGER_THRESHOLD);
  bool belowExit  = ((float)ir < (float)FINGER_THRESHOLD_LOW);

  bool justAcquired = false;
  if (!fingerPresent) {
    if (aboveEnter) {
      fingerPresent   = true;
      justAcquired    = true;
      belowExitCount  = 0;
    }
  } else {
    if (belowExit) {
      if (belowExitCount < 255) belowExitCount++;
      if (belowExitCount >= FINGER_LOST_DEBOUNCE_SAMPLES) {
        fingerPresent  = false;
        belowExitCount = 0;
      }
    } else {
      belowExitCount = 0;  // quay len tren nguong -> huy bo dem
    }
  }

  if (justAcquired) {
    // Vua dat ngon tay: chuan bi cho buoc nhay AGC va dem lai tu dau.
    agcJumpCount       = 0;
    samplesSinceFinger = 0;
    sampleIndex        = 0;  // dem lai so thu tu mau tu dau moi lan dat ngon tay
  }
  if (fingerPresent && samplesSinceFinger < 65000) {
    samplesSinceFinger++;
  }

  // --- Tach DC bang EMA ---
  // Lan dau, HOAC vua dat ngon tay: gan THANG gia tri tho ("snap"). Neu khong,
  // muc DC phai mat khoang 2 giay moi bo tu muc "khong co ngon tay" (~1200) len
  // muc "co ngon tay" (~50000). Trong suot 2 giay do, gia tri (ir - dc) khong lo
  // lam bo loc rung du doi va PI vot len gia tri ao - da tung do duoc PI = 24%
  // va 64%, hoan toan vo ly. Snap dua sai so DC ve 0 ngay lap tuc.
  if (!dcReady || justAcquired) {
    irDc    = (float)ir;
    redDc   = (float)red;
    dcReady = true;
  } else {
    // --- EMA HAI TOC DO ---
    // Chi snap mot lan la CHUA DU: luc vua cham, ngon tay con dang ep xuong nen
    // gia tri tho con tang manh trong 1-2 giay tiep theo. Neu dung ngay alpha
    // cham 0,99 thi DC mat 2 giay moi duoi kip, va trong suot thoi gian do
    // (tho - dc)/dc ra gia tri khong lo. Da do duoc PI = 1342% vi loi nay.
    //
    // Giai phap: 1 giay dau chay alpha NHANH de bam kip, roi TANG DAN len alpha
    // cham trong 1 giay nua. Sau do giu nguyen alpha cham.
    float alpha;
    if (samplesSinceFinger < DC_FAST_SAMPLES) {
      alpha = DC_ALPHA_FAST;
    } else if (samplesSinceFinger < (DC_FAST_SAMPLES + DC_RAMP_SAMPLES)) {
      // Noi suy tuyen tinh tu alpha nhanh sang alpha cham.
      float t = (float)(samplesSinceFinger - DC_FAST_SAMPLES) / (float)DC_RAMP_SAMPLES;
      alpha = DC_ALPHA_FAST + (DC_ALPHA - DC_ALPHA_FAST) * t;
    } else {
      alpha = DC_ALPHA;
    }
    irDc  = alpha * irDc  + (1.0f - alpha) * (float)ir;
    redDc = alpha * redDc + (1.0f - alpha) * (float)red;
  }

  // --- CHUAN HOA TI LE: (tho - dc) / dc ---
  // Xem config.h muc 6. Phep chia nay triet moi nhieu NHAN TINH (troi nhiet
  // LED, buoc nhay AGC, do day da) ma khong can bat ky bo loc nao.
  // Nhan PPG_SIGNAL_SIGN de lat song dung chieu: cam bien phan xa cho song mach
  // CHUC XUONG (do duoc do lech = -2,443). Nhan cung mot so cho CA HAI kenh nen
  // ty le R cua SpO2 khong doi. Xem giai thich day du trong config.h.
  float irNorm  = 0.0f;
  float redNorm = 0.0f;
  if (irDc > DC_MIN_VALID) {
    irNorm = PPG_SIGNAL_SIGN * ((float)ir - irDc) / irDc;
  }
  if (redDc > DC_MIN_VALID) {
    redNorm = PPG_SIGNAL_SIGN * ((float)red - redDc) / redDc;
  }

  // --- Gia toc --- (that bai thi giu 0, khong lam dung chuong trinh)
  float ax = 0.0f, ay = 0.0f, az = 0.0f;
  mpuReadAccel(&ax, &ay, &az);

  out->index        = sampleIndex++;
  out->ir_raw       = ir;
  out->red_raw      = red;
  out->ir_dc        = irDc;
  out->red_dc       = redDc;
  out->ir_norm      = irNorm;
  out->red_norm     = redNorm;
  out->ax           = ax;
  out->ay           = ay;
  out->az           = az;
  // Bao hoa bo chuyen doi: dinh song bi cat cut -> bien do do duoc nho hon thuc
  // te -> ty le R cua SpO2 sai. Ghi nhan de tang tren chan lai.
  bool sat = (ir >= ADC_SATURATION_LEVEL) || (red >= ADC_SATURATION_LEVEL);
  if (sat) saturatedRecently = true;

  out->finger       = fingerPresent;
  out->justAcquired = justAcquired;
  out->saturated    = sat;
  return true;
}

void sensors_updateAGC() {
  if (!dcReady) return;

  // ---------------------------------------------------------------------
  // BUOC 0: KHONG CO NGON TAY -> GIU NGUYEN DO SANG, KHONG CHINH GI CA
  //
  // LOI DA GAP THUC TE (nap thu 08/09/2026): truoc day AGC chay ca khi khong co
  // ngon tay. Luc do muc DC chi khoang 720 - thap hon han nguong AGC_SAT_LOW -
  // nen AGC cu tang do sang +5 moi 300 ms va LEO LEN KICH 255. Den khi dat ngon
  // tay vao thi cam bien bao hoa ngay lap tuc (ir = 262143 = gia tri lon nhat
  // cua ADC 18 bit), roi phai bo tu tu xuong 255->240->220->205->190...
  // Chinh la kieu ramp cham ma ca thiet ke nay sinh ra de loai bo.
  //
  // Khong co ngon tay thi KHONG CO GI DE DO, nen khong co ly do gi phai chinh
  // den. Giu nguyen do sang khoi tao va cho.
  // ---------------------------------------------------------------------
  // LOI THU HAI DA GAP (cung ngay): ban sua dau tien DAP do sang ve 30 NGAY LAP
  // TUC khi mat ngon tay. Hau qua con te hon loi ban dau - chi can ngon tay xe
  // dich mot chut la diem lam viec bi pha, muc DC dang giu tro thanh sai hoan
  // toan, va toan bo chuoi do phai xay lai tu dau. Man hinh nhap nhay lien tuc
  // va so khong bao gio kip on dinh.
  //
  // Cach dung: DONG BANG do sang, va chi tra ve muc khoi tao sau khi da vang
  // ngon tay han AGC_IDLE_RESET_MS. Nhu vay dat lai ngon tay trong vai giay se
  // do duoc ngay, con de lau khong dung thi moi ve muc an toan ban dau.
  if (!fingerPresent) {
    uint32_t now = millis();
    if (fingerLostMs == 0) {
      fingerLostMs = now;  // vua moi mat - ghi lai moc
    }
    if ((now - fingerLostMs) >= AGC_IDLE_RESET_MS && ledBrightness != AGC_BRIGHTNESS_INIT) {
      // Vang lau roi: tra ve muc khoi tao. Co gian luon muc DC dang giu theo
      // dung ty le do sang, giong nhu o buoc nhay - de khong tao ra gian doan.
      if (ledBrightness > 0) {
        float scale = (float)AGC_BRIGHTNESS_INIT / (float)ledBrightness;
        irDc  *= scale;
        redDc *= scale;
      }
      ledBrightness = AGC_BRIGHTNESS_INIT;
      particleSensor.setPulseAmplitudeIR(ledBrightness);
      particleSensor.setPulseAmplitudeRed(ledBrightness);
    }
    return;
  }
  fingerLostMs = 0;  // dang co ngon tay - xoa moc

  // ---------------------------------------------------------------------
  // BAO HOA: xu ly NGAY, khong cho het chu ky tinh chinh 300 ms.
  //
  // Khi tin hieu cham tran bo chuyen doi thi dinh song bi cat cut, va moi phep
  // do bien do deu sai - dac biet la ty le R cua SpO2. Phai keo do sang xuong
  // ngay lap tuc. Co giai muc DC dang giu theo dung ty le do, giong nhu o buoc
  // nhay, de khong tao ra gian doan trong tin hieu.
  // ---------------------------------------------------------------------
  if (saturatedRecently) {
    saturatedRecently = false;
    if (ledBrightness > AGC_BRIGHTNESS_MIN) {
      float target = (float)ledBrightness * AGC_SATURATION_BACKOFF;
      if (target < (float)AGC_BRIGHTNESS_MIN) target = (float)AGC_BRIGHTNESS_MIN;
      uint8_t nb = (uint8_t)(target + 0.5f);
      if (nb != ledBrightness && ledBrightness > 0) {
        float scale = (float)nb / (float)ledBrightness;
        irDc  *= scale;
        redDc *= scale;
        ledBrightness = nb;
        particleSensor.setPulseAmplitudeIR(ledBrightness);
        particleSensor.setPulseAmplitudeRed(ledBrightness);
        Serial.print(F("# CANH BAO: cham tran bo chuyen doi -> giam do sang den ve "));
        Serial.println(ledBrightness);
      }
      lastAgcMs = millis();
      return;
    }
  }

  // ---------------------------------------------------------------------
  // BUOC 1: NHAY MOT BUOC (toi da AGC_MAX_JUMPS lan moi lan dat ngon tay)
  //
  // Do sang den va muc DC gan nhu ti le thuan voi nhau. Vay thay vi do dam
  // tung buoc +/-5, ta tinh thang ty le can nhan:
  //     do_sang_moi = do_sang_cu * (DC_muc_tieu / DC_do_duoc)
  // Ban cu leo dan tu 30 len muc dung co the mat 10-15 buoc x 300 ms
  // = 3 den 4,5 giay. Buoc nhay nay mat 0,1 giay.
  // ---------------------------------------------------------------------
  // Moi lan nhay cach nhau AGC_JUMP_AFTER_SAMPLES mau: lan 1 o mau 25, lan 2 o
  // mau 50, lan 3 o mau 75. Ly do can nhieu lan: lan dau muc DC co the chua on
  // dinh (ngon tay con dang ep xuong) nen ty le tinh ra chua chuan.
  uint16_t jumpDue = (uint16_t)(AGC_JUMP_AFTER_SAMPLES * (agcJumpCount + 1));
  if (agcJumpCount < AGC_MAX_JUMPS && samplesSinceFinger >= jumpDue) {
    agcJumpCount++;

    if (irDc > DC_MIN_VALID) {
      float ratio  = (float)AGC_DC_TARGET / irDc;
      float target = (float)ledBrightness * ratio;

      if (target < (float)AGC_BRIGHTNESS_MIN) target = (float)AGC_BRIGHTNESS_MIN;
      if (target > (float)AGC_BRIGHTNESS_MAX) target = (float)AGC_BRIGHTNESS_MAX;

      uint8_t newBrightness = (uint8_t)(target + 0.5f);
      if (newBrightness != ledBrightness && ledBrightness > 0) {
        // Muc DC ti le thuan voi do sang den. Khi doi do sang, ta CO GIAN LUON
        // gia tri DC dang giu theo dung ty le do, thay vi xoa no di va do lai.
        //
        // Tai sao khong xoa di do lai: neu xoa, mau ke tiep se co dc = mau tho
        // nen tin hieu chuan hoa (tho - dc)/dc bang dung 0 - mot diem gian doan
        // giua chuoi tin hieu, va bo loc se coi do la mot cu giat.
        // Co gian thi chuoi tin hieu lien mach hoan toan.
        float scale = (float)newBrightness / (float)ledBrightness;
        irDc  *= scale;
        redDc *= scale;

        ledBrightness = newBrightness;
        particleSensor.setPulseAmplitudeIR(ledBrightness);
        particleSensor.setPulseAmplitudeRed(ledBrightness);
      }
      lastAgcMs = millis();
      return;
    }
  }

  // ---------------------------------------------------------------------
  // BUOC 2: TINH CHINH DAN (chay dinh ky, giong ban cu)
  // Chi de sua troi nhe do den nong len hay ngon tay xe dich.
  // ---------------------------------------------------------------------
  uint32_t now = millis();
  if (now - lastAgcMs < AGC_INTERVAL_MS) return;
  lastAgcMs = now;

  // Dung int co dau de cong tru, neu khong thi 255 + 5 se quay vong ve 4.
  int target = (int)ledBrightness;

  if (irDc < (float)AGC_SAT_LOW) {
    target += AGC_STEP;  // toi qua -> tang sang
  } else if (irDc > (float)AGC_SAT_HIGH) {
    target -= AGC_STEP;  // sap bao hoa -> giam sang
  } else {
    return;  // dang nam trong khoang dep, khong dong vao
  }

  if (target < (int)AGC_BRIGHTNESS_MIN) target = AGC_BRIGHTNESS_MIN;
  if (target > (int)AGC_BRIGHTNESS_MAX) target = AGC_BRIGHTNESS_MAX;

  if ((uint8_t)target != ledBrightness) {
    ledBrightness = (uint8_t)target;
    particleSensor.setPulseAmplitudeIR(ledBrightness);
    particleSensor.setPulseAmplitudeRed(ledBrightness);
  }
}

uint8_t sensors_getBrightness() {
  return ledBrightness;
}
