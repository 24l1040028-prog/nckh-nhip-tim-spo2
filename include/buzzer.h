#ifndef BUZZER_H
#define BUZZER_H

#include <stdint.h>

// ============================================================================
// buzzer.h - DIEU KHIEN COI BAO DONG
//
// TAI SAO PHAI TACH RIENG THANH MODULE:
// Ngay 10/09/2026 coi keu lien tuc khong tat duoc. Nguyen nhan la code bat/tat
// coi nam RAI RAC O BA CHO (luc bao dong bat, luc bao dong tat, luc thu bang
// lenh 'b'). Sua mot cho thi hai cho kia van sai. Gom vao mot module thi chi
// con MOT cho duy nhat quyet dinh "keu" nghia la gi.
//
// -------------------------------------------------------------------------
// HAI DIEU DA DO DUOC TREN MACH THAT - DUNG DOAN LAI:
//
// 1. COI DAU NGUOC CUC. Chan duong cua coi noi 3V3, chan am noi GPIO3.
//    Nghia la:  chan LOW  -> co chenh ap -> KEU
//               chan HIGH -> khong chenh ap -> IM
//    Nguoc hoan toan voi cach dau thong thuong.
//    Hau qua cua viec khong biet dieu nay: setup() dat chan ve LOW de "tat coi",
//    thanh ra coi KEU NGAY TU LUC CAP DIEN va khong bao gio tat.
//
// 2. COI LOAI CHU DONG. No tu keu khi co dien ap mot chieu, KHONG can cap xung
//    vuong. Ham tone() la thua, va con gay loi:
//        E ledc: ledc_set_duty(725): LEDC is not initialized
//    vi noTone() co gang dieu khien bo tao xung phan cung chua duoc khoi tao.
//
// Neu sau nay doi coi hoac dau lai day thi CHI CAN sua hai hang so trong
// config.h (BUZZER_ACTIVE_LOW, BUZZER_NEEDS_TONE), khong phai sua code.
// -------------------------------------------------------------------------
// ============================================================================

// Dat chan ve trang thai IM. Goi mot lan trong setup(), TRUOC moi thu khac -
// neu khong coi se keu suot tu luc khoi dong.
void buzzer_begin();

void buzzer_on();
void buzzer_off();

#endif  // BUZZER_H
