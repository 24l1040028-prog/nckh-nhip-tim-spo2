#ifndef SENSORS_H
#define SENSORS_H

#include <Arduino.h>

// ============================================================================
// sensors.h - TANG 0: DOC HAI CAM BIEN, AGC, TACH DC, CHUAN HOA TI LE
//
// Module nay chi lo phan "noi chuyen voi phan cung" va cac phep bien doi so hoc
// don gian nhat tren mau tho. No KHONG tinh nhip tim, KHONG tinh SpO2 - nhung
// viec do thuoc ve cac module khac.
//
// Tu khoa "static" o dau moi bien trong file .cpp nghia la: chi file do nhin
// thay bien, file khac khong dung nham vao duoc. Do la cach giu cac module doc
// lap voi nhau.
// ============================================================================

// Mot mau du lieu tai mot thoi diem. Day la "goi hang" duoc chuyen qua lai giua
// cac module: sensors tao ra no, cac tang sau doc no.
struct SensorSample {
  // --- MOC THOI GIAN ---
  // index = so thu tu cua mau, dem tu 0 va TANG DEU MOI MAU.
  //
  // !!! DIEM QUAN TRONG BAC NHAT VE DO CHINH XAC !!!
  // Moc thoi gian cua mot nhip PHAI tinh bang  index / fs_thuc,  TUYET DOI
  // KHONG duoc dung millis().
  //
  // Ly do: khi ve man hinh OLED, thu vien chiem bus I2C khoang 23 ms lien tuc.
  // Trong luc do khong doc duoc cam bien, nen ngay sau do cac mau bi doc DON
  // MOT CUM. Neu lay millis() tai thoi diem doc thi cac mau trong cum se co moc
  // thoi gian gan nhu bang nhau, trong khi thuc te chung cach deu nhau 20 ms
  // trong FIFO cua cam bien. Sai so moc thoi gian +/-25 ms tuong ung sai
  // khoang 2,9 bpm cho MOI khoang RR.
  //
  // Cam bien lay mau bang dao dong noi cua chinh no, deu tuyet doi. FIFO cua
  // MAX30102 sau 32 mau (= 640 ms o 50 Hz) nen viec doc don cum khong lam MAT
  // mau nao - chi lam lech thoi diem DOC. Dem so thu tu mau thi hoan toan mien
  // nhiem voi van de nay.
  uint32_t index;

  // --- GIA TRI THO tu MAX30102 ---
  uint32_t ir_raw;
  uint32_t red_raw;

  // --- Muc mot chieu (nen) tach bang EMA ---
  float ir_dc;
  float red_dc;

  // --- TIN HIEU DA CHUAN HOA TI LE: (tho - dc) / dc ---
  // Khong co don vi. Do lon khoang 0,001-0,004 (tuc 0,1-0,4%).
  // Xem config.h muc 6 de biet tai sao phai chia cho dc.
  float ir_norm;
  float red_norm;

  // --- Gia toc, don vi g ---
  // CHI dung cho chi so chat luong SQI va cong chan. KHONG dung tru nhieu.
  float ax;
  float ay;
  float az;

  bool finger;        // co ngon tay dat len cam bien hay khong
  bool justAcquired;  // true DUNG MOT MAU ngay khi vua phat hien ngon tay

  // true khi gia tri tho cham tran bo chuyen doi (2^18 - 1 = 262143).
  // Khi do DINH SONG BI CAT CUT, bien do do duoc nho hon thuc te -> ty le R cua
  // SpO2 sai hoan toan. PHAI chan khong cho tinh SpO2 trong cac mau nay.
  bool saturated;
};

// Khoi tao bus I2C va ca hai cam bien.
// Tra ve true neu ca hai deu tra loi. In chi tiet ra Serial neu co van de.
bool sensors_begin();

// Do TAN SO LAY MAU THUC trong FS_MEASURE_MS mili giay.
// Phai goi MOT LAN luc khoi dong, TRUOC khi tinh he so bo loc. Tra ve so Hz.
// Neu ket qua vo ly thi tu dong tra ve con so danh dinh SAMPLE_RATE_HZ.
float sensors_measureFs();

// Doc mot mau moi. Tra ve false neu FIFO cua MAX30102 chua co du lieu - khi do
// cu goi lai o vong lap sau, KHONG coi la loi.
bool sensors_read(SensorSample *out);

// Chay AGC. Goi lien tuc trong loop(), ham tu biet khi nao can chinh.
void sensors_updateAGC();

// Do sang den LED hien tai, de theo doi AGC dang lam gi.
uint8_t sensors_getBrightness();

#endif  // SENSORS_H
