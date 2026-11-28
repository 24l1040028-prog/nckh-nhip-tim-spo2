#ifndef LOGGER_H
#define LOGGER_H

#include <stdint.h>

#include "readings.h"

// ============================================================================
// logger.h - XUAT CSV RA SERIAL + GIAO THUC DOI CHIEU VOI MAY KEP NGON TAY
//
// Serial 115200 (thuc te la USB CDC nen toc do khong bi gioi han boi con so
// nay). Go mot lenh roi nhan Enter:
//
//   c            : bat / tat luong CSV
//   r <bpm> <sp> : nhap gia tri may kep ngon tay dang doc, vi du "r 75 98"
//                  -> ghi vao hai cot ref_bpm, ref_spo2 cua DONG CSV KE TIEP
//                     va cong don vao thong ke sai so
//   s            : in thong ke phien
//   z            : xoa toan bo bo loc, do lai tu dau
//   ?            : in lai danh sach lenh
//
// Dong bat dau bang dau '#' la ghi chu - bo qua khi doc bang Excel hay Python.
//
// -------------------------------------------------------------------------
// VIEC DAU TIEN NHOM NEN LAM VOI FILE NAY (truoc khi tinh chinh bat ky tham so
// nao): ghi CSV tho cua ca 3 nguoi, moi nguoi khoang 5 phut ngoi yen. Bon gia
// dinh lon nhat cua toan bo thiet ke duoc tra loi trong mot buoi 3 gio:
//   1. fs thuc la bao nhieu?          -> xem dong "# fs THUC =" luc khoi dong
//   2. PI thuc te la bao nhieu?       -> cot pi, ve bieu do phan bo
//   3. Do lech (skewness) thuc te?    -> cot skew_score
//   4. Song PPG co bi dem doi nhip khong? -> so sanh cot bpm_raw voi so tren
//      may kep ngon tay; neu bpm_raw gap doi thi bo do dinh dang dem ca song
//      dicrotic
// Ba hang so SQI_PI_REF_PERCENT, SQI_SKEW_REF va SQI_RR_CV_REF trong config.h
// hien la PHONG DOAN CO CAN CU, chua phai so do duoc. Phai dat lai chung theo
// so lieu thuc roi moi tinh chinh nhung thu khac.
// -------------------------------------------------------------------------
// ============================================================================

void logger_begin();

// Goi moi vong lap: doc va xu ly lenh tu Serial neu co.
void logger_poll(const Readings *r);

// Goi dung 1 lan moi mau. Chi thuc su in neu luong CSV dang bat.
void logger_writeSample(uint32_t index, uint32_t irRaw, uint32_t redRaw,
                        float irDc, float redDc, float ssf, float threshold,
                        bool newBeat, float rrMs, const Readings *r);

// Luong CSV co dang bat khong.
bool logger_isStreaming();

#endif  // LOGGER_H
