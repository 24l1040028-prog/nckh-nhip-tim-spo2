#ifndef KALMAN_H
#define KALMAN_H

#include <stdint.h>

// ============================================================================
// kalman.h - BO LOC KALMAN MOT CHIEU TREN BPM
//
// GIAI THICH CHO NGUOI MOI:
// Ta co hai nguon thong tin ve nhip tim, ca hai deu khong hoan hao:
//   1. Gia tri DU DOAN: "nhip tim vua roi la 72, chac gio van quanh 72"
//   2. Gia tri VUA DO DUOC: "phep do moi nhat noi la 78"
// Kalman tra loi cau hoi: nen tin ben nao bao nhieu phan tram?
//
// Cau tra loi phu thuoc vao viec ben nao dang KEM CHAC CHAN HON:
//   Q = nhip tim THAT thay doi nhieu bao nhieu giua hai lan do
//   R = phep do cua ta SAI nhieu bao nhieu
// Neu tin hieu sach (SQI cao) thi R nho -> tin phep do moi.
// Neu tin hieu ban (SQI thap) thi R lon -> giu gia tri cu, lam muot manh.
//
// Bon dong tinh toan:
//   P = P + Q                    (du doan: do khong chac chan tang len)
//   K = P / (P + R)              (he so Kalman: tin phep do moi bao nhieu phan)
//   x = x + K * (z - x)          (cap nhat gia tri)
//   P = (1 - K) * P              (do khong chac chan giam xuong)
//
// Y tuong "R duoc dieu chinh boi SQI" lay tu bai bao cua Li, Mark & Clifford,
// Physiological Measurement 29(1):15-32, 2008 - trich dan duoc trong bao cao.
//
// DIEM DEP NHAT DE VIET VAO BAO CAO NCKH:
// Hanh vi "nhanh luc dau, muot ve sau" KHONG PHAI do ta viet mot cau lenh if
// nao ca. No TU SINH RA tu phuong trinh. Khoi tao P rat lon (P0 = 400) nghia la
// bo loc "biet rang no chua biet gi", nen no tin gan nhu tuyet doi vao vai phep
// do dau tien; sau vai nhip P tu tut xuong va bo loc tu dong chuyen sang che do
// lam muot. Ban cu dung he so co dinh 0,25/0,5 - mot con so khong biet luc nao
// nen tin, luc nao nen ngo.
// ============================================================================

void kalman_init();

// Xoa hoan toan, quen ca gia tri BPM cu. Dung khi mat ngon tay qua lau.
void kalman_reset();

// Giu gia tri BPM cu nhung dat lai do khong chac chan o muc vua phai.
// Dung khi nguoi dung nhac ngon tay ra roi dat lai trong vong 10 giay - rat co
// the van la cung mot nguoi, nen gia tri cu con dung mot phan.
void kalman_softReset();

// Nap mot phep do BPM moi.
//   bpmMeasured : BPM tho tu bo do nhip
//   sqi         : chi so chat luong 0-100, quyet dinh do tin vao phep do nay
// Neu SQI qua thap thi ham chi chay buoc du doan, KHONG cap nhat - gia tri hien
// thi dung yen thay vi nhay lung tung. Nhung do khong chac chan van lon dan moi
// lan, nen khi tin hieu tot tro lai bo loc bat kip ngay trong 1-2 nhip.
void kalman_update(float bpmMeasured, float sqi);

// BPM da loc. Tra ve 0 neu chua co phep do hop le nao.
float kalman_getBpm();

// Do khong chac chan hien tai, tinh bang do lech chuan (don vi bpm).
// Con so nay co y nghia truc tiep: "nhip tim that nam trong khoang
// bpm +/- gia_tri_nay voi xac suat khoang 68%".
float kalman_getUncertainty();

// Da co gia tri hop le chua.
bool kalman_isReady();

#endif  // KALMAN_H
