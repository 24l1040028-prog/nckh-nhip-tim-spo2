#ifndef SPO2_H
#define SPO2_H

#include <stdint.h>

// ============================================================================
// spo2.h - DO BAO HOA OXY TRONG MAU (SpO2)
//
// NGUYEN LY (viet duoc thang vao bao cao NCKH):
// Mau giau oxy (HbO2) va mau thieu oxy (Hb) hap thu anh sang do 660 nm va hong
// ngoai 940 nm khac nhau. Trong tin hieu do duoc:
//   - phan AC (dao dong) la do MAU DONG MACH DAP gay ra
//   - phan DC (nen) la do mo, xuong, mau tinh mach gay ra (khong dap)
// Lay ty so AC/DC cho tung buoc song se LOAI BO anh huong cua do day ngon tay,
// mau da va do sang den. Ty so cua hai ty so do:
//     R = (AC_do / DC_do) / (AC_hongngoai / DC_hongngoai)
// chi con phu thuoc vao ty le HbO2/Hb, tuc la vao do bao hoa oxy.
//
// DIEM GON CUA BAN NAY: vi tin hieu da duoc CHUAN HOA TI LE ngay o tang 0
// (moi mau da la (I - DC)/DC), nen bien do cua no CHINH LA AC/DC. Cong thuc
// tren rut gon thanh:
//     R = bien do cua red_da_chuan_hoa / bien do cua ir_da_chuan_hoa
// Khong con phep chia nao nua, va ket qua KHONG phu thuoc dong dien LED - nghia
// la AGC co nhay manh bao nhieu cung khong lam hong SpO2.
//
// TINH THEO TUNG NHIP, khong dung cua so thoi gian co dinh. Uu diem so voi cach
// lay RMS tren cua so 6 giay cua ban cu:
//   (a) mot nhip hong bi loai RIENG LE, thay vi mot cai gai lam hong ca cua so
//   (b) RMS gop ca nhieu vao "bien do AC" nen khi tin hieu ban thi R bi lech mot
//       cach CO HE THONG, khong phai chi nhieu them
//   (c) ra so sau 5 nhip (~4-5 giay) thay vi phai doi du 6 giay
//
// BAT BUOC: bien do cua hai kenh phai lay tai CUNG HAI CHI SO MAU (cung diem
// day, cung diem dinh). Neu tim dinh/day rieng cho tung kenh thi do lech pha
// nho giua chung se lam R sai co he thong - loi rat de mac va rat kho tim.
// ============================================================================

void spo2_init();
void spo2_reset();

// Nap mot mau da loc. Goi dung 1 lan moi mau, TRUOC khi goi spo2_onBeat().
//   irFiltered, redFiltered : dau ra tang 1 cua hai kenh (da chuan hoa ti le)
//   index                   : so thu tu mau
void spo2_pushSample(float irFiltered, float redFiltered, uint32_t index);

// Bao cho module biet vua co mot nhip duoc xac nhan tai vi tri peakSample.
// Module se doi them mot chut cho du du lieu roi moi tinh - vi dinh tam thu that
// nam SAU dinh cua ham SSF vai mau.
void spo2_onBeat(uint32_t peakSample);

// Goi moi mau, sau spo2_pushSample(). Xu ly cac nhip dang cho.
//   sqi        : chi so chat luong 0-100
//   pi         : chi so tuoi mau, phan tram
//   still      : tay co dang dung yen khong (motion_isStill())
//   msSinceFinger : bao nhieu mili giay ke tu luc dat ngon tay
//   adcOk         : false neu gan day co mau cham tran bo chuyen doi. Khi tran
//                   thi dinh song bi cat cut, bien do do duoc nho hon thuc te,
//                   va ty le R sai hoan toan -> phai bo qua nhip do.
void spo2_update(float sqi, float pi, bool still, uint32_t msSinceFinger, bool adcOk);

// Bien do dinh-day cua tung kenh o nhip gan nhat. Dung de CHAN DOAN:
// binh thuong acIr phai lon hon acRed dang ke (ty le R ~ 0,44). Neu hai so nay
// xap xi nhau thi R tien ve 1,0 va SpO2 tut xuong ~85% - luc do phai xem lai
// tiep xuc ngon tay hoac kiem tra bao hoa.
float spo2_getAcIr();
float spo2_getAcRed();

// Bao nhieu mili giay ke tu lan CAP NHAT THAT SU gan nhat.
// Tra ve mot so rat lon neu chua tung co gia tri nao.
//
// BEN GOI PHAI DUNG HAM NAY. Neu chi doc spo2_get() thi se hien mot con so da
// het han ma khong biet - xem canh bao trong config.h muc SPO2_STALE_MS.
uint32_t spo2_getAgeMs(uint32_t nowMs);

// Gia tri SpO2 hop le gan nhat (%). Tra ve 0 neu CHUA TUNG co gia tri dat dieu
// kien - ben goi PHAI tu kiem tra 0 va hien "--" thay vi hien so 0% (sai).
float spo2_get();

// Ty le R gan nhat. GHI RA CSV de hieu chinh lai he so A, B sau nay.
float spo2_getR();

// Da co gia tri hop le chua.
bool spo2_isReady();

#endif  // SPO2_H
