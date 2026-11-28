#ifndef SQI_H
#define SQI_H

#include <stdint.h>

// ============================================================================
// sqi.h - CHI SO CHAT LUONG TIN HIEU (Signal Quality Index), thang 0-100
//
// Mot con so duy nhat tra loi cau hoi: "so hien tren man hinh dang tin duoc bao
// nhieu phan tram?". No duoc dung o BON cho:
//   1. Dieu khien muc do lam muot cua bo loc Kalman (R nghich dao SQI)
//   2. Cho phep hoac chan viec cap nhat SpO2
//   3. Quyet dinh hien so hay hien "--" tren man hinh
//   4. Danh dau vector dac trung co du tin cay de dua vao mo hinh Mahalanobis
//      o giai doan sau
//
// CONG THUC:
//   SQI = (0,40*diem_lech + 0,30*diem_tuoi_mau + 0,30*diem_deu_nhip) * cong_chan_chuyen_dong
//
// Ba thanh phan dau CONG lai voi trong so (tong = 1,0). Rieng chuyen dong thi
// NHAN vao. Ly do dung phep nhan chu khong phai cong: chuyen dong khong phai
// "mot khia canh chat luong" ma la mot dieu kien PHU DINH - neu tay dang cu
// dong thi moi chi so kia deu vo nghia, du chung dep den dau.
//
// --- Thanh phan 1: DO LECH (skewness), trong so 0,40 ---
// Song PPG sach co dinh nhon vot LEN TREN con phan day thi bet va keo dai, nen
// phan bo gia tri bi "lech ve phia duong". Nhieu ngau nhien thi doi xung -> do
// lech gan 0. Elgendi (Bioengineering 3(4):21, 2016) so sanh 8 chi so chat luong
// PPG va ket luan do lech la chi so MANH NHAT (F1 = 86,0%). Trong so cao nhat.
//
// --- Thanh phan 2: TUOI MAU (perfusion index), trong so 0,30 ---
// PI = bien do dinh-day cua tin hieu da chuan hoa, tinh ra phan tram.
// No cho biet "co nhieu mau chay qua khong", nhung chua noi duoc "song co sach
// khong" - vi vay trong so thap hon do lech.
//
// --- Thanh phan 3: DO DEU CUA NHIP, trong so 0,30 ---
// Neu bo do dinh sai (bo sot nhip hoac dem doi) thi chuoi khoang RR nhay lung
// tung. Day la cach TU KIEM TRA re tien nhat: bo do dinh tu to cao chinh no.
// ============================================================================

void sqi_init();
void sqi_reset();

// Nap mot mau da loc. Goi dung 1 lan moi mau.
//   xFiltered : dau ra tang 1 cua kenh IR (da loc, da chuan hoa ti le)
//   rrCv      : he so bien thien cua khoang RR, lay tu BeatResult.rrCv
//   rrCount   : so khoang RR dang co, lay tu BeatResult.rrCount
// Ham tu biet gom du 2 giay moi tinh lai mot lan.
void sqi_update(float xFiltered, float rrCv, uint8_t rrCount);

// Chi so chat luong hien tai, 0-100.
float sqi_get();

// Chi so tuoi mau hien tai, don vi phan tram.
float sqi_getPI();

// Do dao dong cua PI trong 5 giay gan nhat: he so bien thien
// CV = do_lech_chuan / trung_binh. 0 = chua du du lieu.
float sqi_getPiCv();

// Trang thai tiep xuc de bao cho nguoi do - mot trong bon hang so
// CONTACT_CHECKING / CONTACT_WEAK / CONTACT_UNSTABLE / CONTACT_GOOD (config.h).
// Danh gia theo DO ON DINH cua PI chu KHONG theo do lon - xem ly do va so lieu
// do duoc o config.h, muc CONTACT_PI_HISTORY.
uint8_t sqi_getContact();

// Ba thanh phan rieng le - CAN GHI RA FILE CSV.
// Ly do: bo trong so 0,40 / 0,30 / 0,30 hien tai la LUA CHON KY THUAT BAN DAU
// dua tren thu tu manh yeu ma Elgendi cong bo, KHONG phai ket qua toi uu hoa
// tren du lieu cua de tai. Nhom phai ghi ca ba cot nay tren 3 nguoi, dan nhan
// tay "tot / tam duoc / hong" cho tung cua so 2 giay, roi chinh lai trong so.
// Do la mot muc ket qua doc lap co the viet vao bao cao NCKH.
float sqi_getSkewScore();
float sqi_getPiScore();
float sqi_getRegScore();

#endif  // SQI_H
