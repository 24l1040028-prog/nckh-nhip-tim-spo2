#ifndef FILTERS_H
#define FILTERS_H

#include <stdint.h>

// ============================================================================
// filters.h - KHAU LOC IIR BAC 2 (BIQUAD) VA BO LOC THONG DAI
//
// "IIR" (Infinite Impulse Response - dap ung xung vo han) la loai bo loc dung
// CA DAU RA CU de tinh dau ra moi (co duong phan hoi). Doi lai duoc do doc lon
// (chan nhieu tot) voi it phep tinh hon nhieu so voi loai FIR cung do doc -
// quan trong vi vi dieu khien tinh toan cham hon may tinh.
//
// Dang cai dat: Direct Form II Transposed. Chon dang nay (thay vi Direct Form I
// don gian hon) vi it nhay cam voi sai so lam tron so thap phan khi he so gan
// +/-1. Bo loc thong cao fc = 0,5 Hz co he so a1 rat gan -2 (sat bien on dinh)
// nen do chinh xac tinh toan o day la quan trong.
//
// He so KHONG tinh san - duoc tinh LUC CHAY theo fs THUC do duoc luc khoi dong.
// Ly do va cong thuc: xem config.h muc 8.
// ============================================================================

// Mot khau loc bac 2. z1, z2 la "bo nho" cua bo loc - chung GIU LAI gia tri
// giua cac lan goi biquad_process(), tao ra hieu ung loc theo thoi gian.
struct Biquad {
  float b0, b1, b2;  // he so tu   (feedforward) - da chuan hoa theo a0 = 1
  float a1, a2;      // he so mau  (feedback)    - da chuan hoa theo a0 = 1
  float z1, z2;      // trang thai noi bo ("bo nho" cua bo loc)
};

// Tinh he so mot khau biquad theo cong thuc RBJ cookbook roi nap vao *f.
//   kind : 0 = thong thap (low-pass), 1 = thong cao (high-pass)
//   fc   : tan so cat (Hz)  |  q : he so Q  |  fs : tan so lay mau THUC (Hz)
void biquad_design(Biquad *f, uint8_t kind, float fc, float q, float fs);

// Xoa "bo nho" ve 0. Dung khi bat dau lai tu dau.
void biquad_reset(Biquad *f);

// Dua vao 1 mau, tra ve 1 mau da loc.
float biquad_process(Biquad *f, float x);

// ----------------------------------------------------------------------------
// NAP TRANG THAI XAC LAP - "WARM START"
//
// DAY LA MOT TRONG NHUNG KY THUAT QUAN TRONG NHAT CUA BAN NAY.
//
// VAN DE: khi bat dau loc, z1 va z2 bang 0. Neu tin hieu dau vao bat dau tu mot
// gia tri x0 khac 0, bo loc se coi do la mot "bac nhay" dot ngot va sinh ra mot
// xung qua do (transient) keo dai. Voi bo loc thong cao fc = 0,5 Hz, xung nay
// mat khoang 2,5-3 giay moi tan het. Ban cu giai quyet bang cach VUT BO 150 mau
// dau (PPG_SETTLE_SAMPLES = 3 giay) - tuc la nem di 3 giay cua nguoi dung.
//
// LOI GIAI CHINH XAC (khong phai meo vat): ta muon dat z1, z2 sao cho khi dau
// vao la hang so x0 thi dau ra la hang so y0 = do_loi_DC * x0.
// Voi bo loc THONG CAO, do loi tai tan so 0 (DC) dung bang 0, tuc y0 = 0.
// Thay y = 0 vao phuong trinh Direct Form II Transposed o trang thai xac lap:
//     y  = b0*x0 + z1          = 0   ->  z1 = -b0*x0
//     z1 = b1*x0 - a1*y + z2         ->  z2 = z1 - b1*x0 = -(b0+b1)*x0
// Voi bo loc thong cao Butterworth thi b0 + b1 + b2 = 0, nen -(b0+b1) = b2:
//     z1 = -b0*x0        (tuong duong (b1+b2)*x0)
//     z2 = b2*x0
// Chi 2 phep nhan, chay MOT LAN, va xung qua do bien mat HOAN TOAN - khong con
// phai vut bo 3 giay nao ca.
//
// Ham nay hoat dong dung cho ca thong cao lan thong thap (cong thuc tong quat
// duoc suy tu do loi DC that su cua tung loai).
// ----------------------------------------------------------------------------
void biquad_prime(Biquad *f, float x0);

// ----------------------------------------------------------------------------
// BO LOC THONG DAI 0,5 - 8 Hz
//
// Gom 2 khau noi tiep: mot khau thong cao (chan troi duong nen va nhip tho) roi
// mot khau thong thap (chan nhieu tan cao). Tong cong 4 cuc = "bac 4" theo cach
// goi cua bo loc thong dai.
//
// Dung MOT doi tuong BandpassFilter RIENG cho moi kenh (IR va Red) de trang thai
// khong lan sang nhau, nhung CUNG mot bo he so. Dieu nay BAT BUOC: neu hai kenh
// loc khac nhau thi chung se lech pha va lech bien do khac nhau, lam ty le R
// cua SpO2 sai mot cach co he thong - loi rat kho tim.
// ----------------------------------------------------------------------------
struct BandpassFilter {
  Biquad hpf;  // khau 1: thong cao 0,5 Hz
  Biquad lpf;  // khau 2: thong thap 8 Hz
};

// Tinh he so 2 khau theo fs THUC.
void bandpass_init(BandpassFilter *f, float fs);

// Xoa bo nho cua ca 2 khau.
void bandpass_reset(BandpassFilter *f);

// Nap trang thai xac lap cho ca 2 khau theo gia tri dau vao dau tien x0.
// Goi NGAY sau khi phat hien ngon tay, TRUOC mau dau tien.
void bandpass_prime(BandpassFilter *f, float x0);

// Chay 1 mau qua ca 2 khau. Thu tu BAT BUOC: thong cao truoc, thong thap sau.
float bandpass_process(BandpassFilter *f, float x);

#endif  // FILTERS_H
