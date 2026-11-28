#ifndef MOTION_H
#define MOTION_H

#include <stdint.h>

// ============================================================================
// motion.h - DO MUC DO CU DONG TU GIA TOC KE MPU6050
//
// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
// !!  MODULE NAY KHONG BAO GIO XUAT RA MOT TIN HIEU NAO DE TRU VAO PPG.    !!
// !!                                                                       !!
// !!  No chi tra ve HAI CON SO VO HUONG:                                   !!
// !!     - a_rms      : muc do rung lac, don vi g                          !!
// !!     - gate       : he so 0..1 de NHAN vao SQI                         !!
// !!                                                                       !!
// !!  Day la rang buoc do chinh nhom dat ra: thiet bi CHI DO LUC NGHI, nen !!
// !!  khong dung gia toc de khu nhieu chuyen dong. Ban truoc cua du an co  !!
// !!  bo loc thich nghi NLMS lay gia toc lam tham chieu de TRU nhieu khoi  !!
// !!  PPG - da bo hoan toan. Ly do khong chi vi rang buoc: chinh chu thich !!
// !!  trong ma nguon cu da ghi nhan rang nhip dap lam ngon tay rung rat    !!
// !!  nhe o dung tan so nhip tim, nen bo loc thich nghi co the "hoc" va    !!
// !!  TRU MAT chinh song mach can do.                                      !!
// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
//
// CACH TINH a_rms: lay DO LECH CHUAN cua do lon vector gia toc tren cua so
// 2 giay. Tru di gia tri trung binh chinh la cach bo thanh phan TRONG LUC (1g)
// ma KHONG phu thuoc vao sai lech hieu chinh cua cam bien. Cach nay tot hon
// viec lay |a| - 1,0g: neu cam bien lech hieu chinh thi |a| luc nam yen co the
// bang 1,02g chu khong phai 1,00g, va phep tru cung sinh ra mot hang so gia.
// ============================================================================

void motion_init();
void motion_reset();

// Nap mot mau gia toc (don vi g). Goi dung 1 lan moi mau.
void motion_update(float ax, float ay, float az);

// Do lech chuan cua do lon gia toc tren cua so 2 giay, don vi g.
// 0,01-0,03 g = rung tay tu nhien khi giu ngon tay ap len cam bien (binh thuong)
// > 0,15 g    = dang that su cu dong
float motion_getRms();

// He so cong chan, gia tri tu 0,0 den 1,0. Dung de NHAN vao SQI.
//   1,0 = tay dung yen hoan toan, tin hieu dang tin
//   0,0 = dang cu dong manh, moi chi so chat luong khac deu vo nghia
// Vung giua hai nguong la doan chuyen tiep tuyen tinh (khong phai bac thang)
// de SQI khong nhay giat gay nhap nhay tren man hinh.
float motion_getGate();

// True khi tay dung yen du de cho phep tinh SpO2.
bool motion_isStill();

#endif  // MOTION_H
