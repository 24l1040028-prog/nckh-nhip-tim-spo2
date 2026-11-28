#ifndef READINGS_H
#define READINGS_H

#include <stdint.h>

// ============================================================================
// readings.h - "GOI KET QUA" DUNG CHUNG
//
// main.cpp gom ket qua tu tat ca cac module vao mot struct nay, roi dua cho
// display.cpp va logger.cpp doc. Hai module do CHI DOC, khong tinh toan gi.
//
// Lam nhu vay de display va logger khong phai #include tung module mot va
// khong bi phu thuoc vao thu tu goi ham - chung chi can biet doc mot goi hang.
// ============================================================================

struct Readings {
  // --- Ket qua chinh ---
  float   bpm;          // BPM sau bo loc Kalman. 0 = chua co
  float   bpmRaw;       // BPM tho truoc Kalman, de doi chieu khi go loi
  float   spo2;         // %. 0 = chua co
  float   R;            // ty le do/hong ngoai, de hieu chinh SpO2 sau nay
  float   pi;           // chi so tuoi mau, %
  float   sqi;          // chi so chat luong tin hieu, 0-100
  float   piCv;         // do dao dong cua PI trong 5 giay (he so bien thien)
  uint8_t contact;      // CONTACT_CHECKING / WEAK / UNSTABLE / GOOD - xem config.h
  uint8_t confidence;   // CONF_NONE / CONF_LOW / CONF_MEDIUM / CONF_HIGH
  float   uncertainty;  // do lech chuan cua BPM theo Kalman, don vi bpm

  // --- Ba thanh phan cua SQI, can ghi CSV de chinh lai trong so sau nay ---
  float skewScore;
  float piScore;
  float regScore;

  // --- Bien thien nhip tim, danh cho phan Mahalanobis o giai doan sau ---
  float   rmssd;    // ms
  float   sdnn;     // ms
  float   rrCv;     // khong don vi
  uint8_t rrCount;  // so khoang RR dang giu

  // --- Trang thai ---
  bool  finger;       // co ngon tay khong
  float accelRms;     // g - muc do rung lac
  bool  still;        // tay co dung yen du de tinh SpO2 khong
  bool  motionHold;   // true = dang TAM DUNG do vi tay cu dong, so dang giu nguyen
  bool  spo2Stale;    // true = so SpO2 dang hien la GIA TRI CU, chua cap nhat lau
  bool  alarming;     // canh bao an toan sinh ly co dang keu khong
  const char *alarmReason;  // ly do canh bao, chuoi KHONG DAU

  // --- Tin hieu song, de ve len man hinh ---
  float irFiltered;

  // --- Danh dau cho mo hinh Mahalanobis ---
  // true = cua so nay du tin cay de dung lam du lieu huan luyen hoac danh gia
  bool trustworthy;
};

#endif  // READINGS_H
