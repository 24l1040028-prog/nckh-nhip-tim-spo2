#ifndef BEAT_H
#define BEAT_H

#include <stdint.h>

// ============================================================================
// beat.h - TANG 2, 3, 4, 5: TIM NHIP VA TINH BPM
//
// Day la "trai tim" cua thiet bi. Nhan tin hieu IR da loc (dau ra cua tang 1)
// va tra loi hai cau hoi: "cho nao la mot nhip?" va "nhip tim la bao nhieu?".
//
// Bon buoc noi tiep nhau:
//
//   TANG 2 - SSF (Slope Sum Function, Zong 2003)
//            Bien song PPG thanh mot chuoi "u" don cuc chi ung voi SUON LEN
//            cua dinh tam thu. Muc dich: loai song dicrotic - cai "not lan"
//            nho di ngay sau dinh chinh, cach 200-350 ms. Song dicrotic nam
//            TRUNG dai tan nhip tim nen khong bo loc tan so nao tach duoc no;
//            phai tach bang HINH DANG. Suon len cua no thoai hon nhieu nen sau
//            SSF no bi bep xuong con 25-40%.
//
//   TANG 3 - NGUONG THICH NGHI (khung TERMA cua Elgendi 2013, rut gon)
//            So sanh hai trung binh truot dai ngan khac nhau de tu sinh ra
//            nguong. Khong co nguong cung nao do nguoi lap trinh chon tay, nen
//            no tu thich nghi voi ngon tay day/mong, da sang/toi.
//
//   TANG 4 - NOI SUY PARABOL
//            Khac phuc gioi han vat ly cua fs = 50 Hz: hai mau cach nhau 20 ms
//            nen vi tri dinh chi biet duoc voi sai so +/-20 ms, tuong ung
//            +/-1,5 bpm o 75 bpm. Nội suy parabol qua 3 diem quanh dinh dua sai
//            so xuong con khoang +/-4 ms, tuc +/-0,3 bpm.
//
//   TANG 5 - LOC KHOANG RR VA TINH BPM
//            Loai nhip gia, lay trung vi, dem muc do tin cay.
// ============================================================================

// Ket qua sau khi nap MOT mau vao bo do nhip.
struct BeatResult {
  bool     newBeat;    // true DUNG MOT MAU, ngay khi vua xac nhan mot nhip moi
  float    beatIndex;  // vi tri nhip theo chi so mau, CO PHAN THAP PHAN
  uint32_t peakSample; // phan nguyen cua beatIndex, de tra cuu bo dem song

  float    rrMs;       // khoang RR vua tinh (ms). 0 neu day la nhip dau tien
  bool     rrAccepted; // khoang RR nay co duoc chap nhan hay bi loai

  float    bpmRaw;     // BPM tu trung vi cac RR. 0 = chua co
  uint8_t  rrCount;    // so khoang RR hop le dang giu

  float    rrCv;       // he so bien thien cua RR = do lech chuan / trung binh
  float    rmssd;      // ms - can bac hai trung binh binh phuong hieu 2 RR lien tiep
  float    sdnn;       // ms - do lech chuan cac RR

  float    ssf;        // gia tri SSF hien tai (de ghi CSV va go loi)
  float    threshold;  // nguong thich nghi hien tai (de ghi CSV va go loi)
};

// Khoi tao. fs = tan so lay mau THUC (Hz) do duoc luc khoi dong.
void beat_init(float fs);

// Xoa toan bo trang thai do nhip. Goi khi mat ngon tay hoac bat dau lai.
void beat_reset();

// Nap MOT mau da loc (dau ra tang 1, kenh IR). Goi dung 1 lan moi mau.
//   x     : gia tri da loc
//   index : so thu tu mau, lay tu SensorSample.index
// Tra ve con tro toi ket qua (chi doc).
const BeatResult* beat_update(float x, uint32_t index);

// Doc lai ket qua gan nhat ma khong nap mau moi.
const BeatResult* beat_getResult();

// ----------------------------------------------------------------------------
// BAT / TAT viec ghi khoang RR vao lich su.
//
// Dung de CHAN DO trong luc tay dang cu dong. Khi tat:
//   - van tiep tuc do dinh binh thuong (de bo do nhip giu duoc trang thai va
//     cac trung binh truot khong bi rong lai)
//   - nhung KHONG ghi khoang RR nao vao lich su, nen trung vi va BPM giu nguyen
//     gia tri tot cuoi cung
//
// LY DO PHAI CO (do duoc 09/09/2026): cu dong tinh tien nhe - van giu tiep xuc -
// lam thay doi cach anh sang ghep vao da, sinh ra bac nhay trong tin hieu va tu
// do sinh NHIP GIA. Nhip gia nay thuong lech duoi 30% so voi nhip that nen lot
// qua duoc phep loai khoang RR ngoai lai. Neu de no chui vao lich su RR thi
// trung vi bi hong trong nhieu giay SAU KHI da ngung cu dong.
//
// LUU Y VE RANG BUOC DE TAI: day la CONG CHAN (khong do khi dang dong), KHONG
// phai bu nhieu. Khong co bat ky tin hieu nao tu gia toc bi tru vao PPG.
void beat_setRRAccept(bool enabled);

// Tinh muc do tin cay hien tai. Tach rieng ra khoi beat_update() vi no can
// SQI - ma SQI lai can so lieu RR tu chinh module nay. Tach ra thi khong bi
// phu thuoc vong tron.
// Tra ve mot trong: CONF_NONE / CONF_LOW / CONF_MEDIUM / CONF_HIGH.
uint8_t beat_confidence(float sqi);

#endif  // BEAT_H
