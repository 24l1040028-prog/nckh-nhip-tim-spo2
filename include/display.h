#ifndef DISPLAY_H
#define DISPLAY_H

#include <stdint.h>

#include "readings.h"

// ============================================================================
// display.h - MAN HINH OLED SSD1306 128x64
//
// BO CUC:
//   Dong 1 (y=0)  : "HR"  + so lon  + so vach tin cay + "bpm"
//   Dong 2 (y=16) : "O2"  + so lon  + "%"
//   Dong 3 (y=33) : "PI x.xx%"  +  thanh bar SQI
//   Day (y=44-63) : do thi song PPG cuon ngang, tu co gian bien do
//
// Chua dat ngon tay        -> hien "Dat ngon tay"
// SQI thap                 -> HR va O2 hien "--" thay vi so bia
// Canh bao an toan sinh ly -> ca man hinh doi thanh khung canh bao nhap nhay
//
// SO VACH TIN CAY (goc tren ben phai cua dong HR) la diem khac biet quan trong
// so voi ban cu. Ban cu KHONG hien so gi cho toi khi chac chan (mat hon 10
// giay). Ban nay hien so NGAY va noi ro no chac chan den dau:
//   1 vach - moi co 1 khoang nhip, so con tho
//   2 vach - 2-3 khoang nhip
//   3 vach - tu 4 khoang nhip tro len va tin hieu sach
//
// MOI CHUOI DEU KHONG DAU: font co san cua SSD1306 khong co ky tu tieng Viet,
// viet co dau se ra o vuong.
// ============================================================================

bool display_begin();

// --- TAT / BAT MAN HINH DE TIET KIEM DIEN (them 16/10/2026) ---
//
// Toan bo hieu biet ve "man hinh dang ngu hay dang thuc" nam trong display.cpp,
// giong cach buzzer.cpp giu rieng hieu biet ve "muc nao la coi keu". main.cpp
// KHONG phai goi hai ham nay: display_update() tu quyet dinh dua vao truong
// r->finger ma no da nhan san.
//
// Hai ham nay de cong khai phong truong hop sau nay can tat man hinh tu cho
// khac (vi du che do dò ngon tay cong suat thap).
void display_sleep();   // gui SSD1306_DISPLAYOFF - tat tam hien thi va mach bom
void display_wake();    // gui SSD1306_DISPLAYON  - bat lai, noi dung cu van con
bool display_isAsleep();

// Goi moi vong lap - ham tu gioi han nhip ve (5 lan mot giay).
void display_update(const Readings *r);

// Hien mot dong chu giua man hinh. Dung luc khoi dong.
void display_showMessage(const char *line1, const char *line2);

#endif  // DISPLAY_H
