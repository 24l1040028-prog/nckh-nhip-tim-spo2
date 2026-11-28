#ifndef SAFETY_H
#define SAFETY_H

#include <stdint.h>

// ============================================================================
// safety.h - LOP CANH BAO AN TOAN SINH LY (LOP CUOI CUNG)
//
// Day la lop bao ve don gian nhat va cung dang tin nhat cua thiet bi. No hoan
// toan DOC LAP voi moi logic khac: khong phu thuoc SQI, khong phu thuoc Kalman,
// khong phu thuoc muc do tin cay, khong phu thuoc phan phat hien bat thuong
// ca nhan hoa se them sau nay.
//
// -------------------------------------------------------------------------
// HAI CAI BAY DA DUOC TRANH O DAY - GHI LAI DE KHONG AI VO TINH LAM HONG:
//
// BAY 1: NEU DAI LOC RR TRUNG VOI DAI AN TOAN THI HAM NAY THANH CODE CHET.
//   Neu bo loc khoang RR o beat.cpp chi chap nhan RR trong 400-1500 ms
//   (= 40-150 bpm) thi BPM di ra khoi duong ong se LUON nam trong [40, 150] va
//   safety_isOutOfRange() KHONG BAO GIO tra ve true vi ly do BPM.
//   Nguoi bi nhip nhanh 165 bpm se khong duoc canh bao gi ca - man hinh chi giu
//   nguyen so cu.
//   => Vi vay config.h dat RR_MIN_MS = 300 (200 bpm) va RR_MAX_MS = 2000
//      (30 bpm), RONG HON HAN dai an toan 40-150 bpm. Nhip bat thuong that su
//      VAN di qua duoc duong ong va VAN den duoc ham nay.
//
// BAY 2: KHONG DUOC KHOA CANH BAO SAU DIEU KIEN "CHAT LUONG TIN HIEU CAO".
//   Neu bat canh bao chi khi muc tin cay dat HIGH (tuc SQI >= 60) thi he thong
//   se tu tat canh bao dung luc benh nhan bat thuong nhat - vi luc do tin hieu
//   thuong cung xau di. Do la kieu hong nguy hiem nhat co the co.
//   => O day chi yeu cau: co mot gia tri do duoc, va dieu kien phai dung LIEN
//      TUC trong SAFE_HOLD_MS (5 giay). The la du de chong bao dong gia ma
//      khong tu bit mat.
// -------------------------------------------------------------------------
// ============================================================================

// ----------------------------------------------------------------------------
// HAM THUAN TUY (pure function).
//
// "Thuan tuy" nghia la: no chi nhin vao hai tham so truyen vao, khong doc bat
// ky bien nao ben ngoai, khong luu nho gi, khong goi ham nao khac. Cung mot dau
// vao thi luon cho cung mot dau ra, mai mai.
//
// Nho vay no kiem tra duoc bang unit test doc lap (lenh: pio test) va khong the
// bi mot thay doi o cho khac trong chuong trinh lam hong.
//
// Tham so bang 0 nghia la "chua do duoc" - khong phai bat thuong.
// ----------------------------------------------------------------------------
bool safety_isOutOfRange(float bpm, float spo2);

// Ba ham nho tach rieng tung ly do, de man hinh hien duoc CU THE dang canh bao
// vi cai gi. Cung la ham thuan tuy.
bool safety_isBradycardia(float bpm);   // nhip qua CHAM
bool safety_isTachycardia(float bpm);   // nhip qua NHANH
bool safety_isHypoxemia(float spo2);    // thieu oxy trong mau

// ----------------------------------------------------------------------------
// PHAN CO TRANG THAI: giu dieu kien lien tuc 5 giay moi thuc su bao dong.
// Tach hoan toan khoi cac ham thuan tuy o tren.
// ----------------------------------------------------------------------------
void safety_init();
void safety_reset();

// Goi dinh ky trong vong lap chinh.
//   nowMs : millis()
//   bpm   : BPM da loc (0 = chua co)
//   spo2  : SpO2 (0 = chua co)
void safety_update(uint32_t nowMs, float bpm, float spo2);

// True khi dieu kien bat thuong da dung LIEN TUC du SAFE_HOLD_MS.
bool safety_isAlarming();

// Chuoi mo ta ly do dang bao dong, KHONG DAU, de in ra man hinh OLED.
// Tra ve chuoi rong neu khong bao dong.
const char* safety_getReason();

// ----------------------------------------------------------------------------
// THU TOAN TUYEN CANH BAO (lenh 'a' tren Serial).
//
// TAI SAO CAN: lenh 'b' chi bat coi truc tiep - no KHONG kiem tra duong canh bao
// that. Muon biet ca chuoi
//     safety_update -> s_alarming -> updateAlarmOutputs -> buzzer_on
// co thong khong thi phai lam cho BPM hoac SpO2 THAT SU ra ngoai gioi han va giu
// lien tuc 5 giay - rat kho lam co y va nguy hiem neu co ep co the.
//
// Ham nay gia lap dieu kien bat thuong trong durationMs mili giay. Toan bo phan
// con lai cua chuoi chay NHU THAT: van phai giu du SAFE_HOLD_MS moi keu, van di
// qua dung cac ham do, van hien dung man hinh canh bao.
//
// Dat durationMs > SAFE_HOLD_MS (5000) thi moi thay duoc coi keu.
void safety_forceTest(uint32_t nowMs, uint32_t durationMs);

// Dang o che do thu hay khong - de man hinh va Serial ghi ro day la THU,
// khong phai bao dong that.
bool safety_isTesting();

#endif  // SAFETY_H
