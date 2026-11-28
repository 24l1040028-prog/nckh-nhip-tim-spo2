#ifndef CONFIG_H
#define CONFIG_H

#include <stdint.h>

// ============================================================================
// config.h - TOAN BO HANG SO DIEU CHINH DUOC CUA DU AN
//
// File ".h" (header) la noi KHAI BAO dung chung. File .cpp nao can dung cac con
// so nay chi viec viet o dau file:   #include "config.h"
//
// QUY UOC QUAN TRONG NHAT CUA DU AN: tuyet doi KHONG viet so "tu nhien roi ra"
// (magic number) trong file .cpp. Vi du thay so 0.99 hay 50 nam giua code thi
// sau 2 tuan khong ai con nho no la gi. Moi con so co the phai chinh lai khi
// thu nghiem deu nam o day, kem mot dong giai thich Y NGHIA + DON VI + LY DO.
//
// "static const" nghia la: hang so (const = khong sua duoc khi chay) va rieng
// cho tung file (static). Day la cach viet an toan khi mot header duoc nhieu
// file .cpp cung include - neu khong se bi loi "dinh nghia trung lap".
//
// GHI CHU: luon dung SO GPIO, khong dung so tren nhan "D" in tren board.
// Nham cho nay code van bien dich va nap binh thuong, chi la khong co gi xay ra
// - rat kho nhin ra.
// ============================================================================


// ---------------------------------------------------------------------------
// 1. CHAN KET NOI (so GPIO)
// ---------------------------------------------------------------------------
static const uint8_t PIN_I2C_SDA = 5;  // GPIO5 (nhan D4) - duong du lieu I2C
static const uint8_t PIN_I2C_SCL = 6;  // GPIO6 (nhan D5) - duong xung nhip I2C
// SUA 16/10/2026 - COI CHUYEN TU GPIO3 SANG GPIO2.
//
// So do mach chot lai: coi TMB12A03 duoc lai qua transistor S8050, R1 1k vao
// chan base, R2 4k7 keo xuong, diode 1N4148 mac song song coi. Den LED bao
// trang thai da bi go khoi so do, nen GPIO2 duoc giai phong cho coi.
//
// TRIEU CHUNG DA GAP (12-16/10/2026) truoc khi sua: cam day coi vao D2 thi IM
// hoan toan du firmware xac nhan du moi lenh; cam vao D1 thi keu 1 giay im
// 1 giay khong bao gio dut. Ly do: phan cung da theo so do moi (coi o GPIO2)
// trong khi code van tro coi vao GPIO3, con GPIO2 thi dang bi dung lam nhip
// nhap nhay "mach con song".
//
// BAY: doi PIN_BUZZER ma QUEN go PIN_LED thi nhip nhap nhay moi 1 giay trong
// loop() se danh thang vao chan coi -> keu 1 giay im 1 giay vinh vien. Phai
// sua ca hai cho cung luc. Da go dong do trong main.cpp.
static const uint8_t PIN_BUZZER  = 2;  // GPIO2 (nhan D1) - chan I/O cua module coi 3 chan
static const uint8_t PIN_MOTOR   = 4;  // GPIO4 (nhan D3) - mo-to rung, qua transistor S8050


// ---------------------------------------------------------------------------
// 2. DIA CHI I2C
// ---------------------------------------------------------------------------
static const uint8_t ADDR_MAX30102 = 0x57;  // cam bien nhip tim / SpO2
static const uint8_t ADDR_MPU6050  = 0x68;  // cam bien gia toc (chan AD0 phai noi GND)
static const uint8_t ADDR_OLED     = 0x3C;  // man hinh SSD1306 128x64

// Toc do bus I2C. Chon 400 kHz (che do Fast) thay vi 100 kHz mac dinh, vi trong
// moi 20 ms phai doc 2 cam bien va thinh thoang con ve ca man hinh.
static const uint32_t I2C_CLOCK_HZ = 400000;  // Hz


// ---------------------------------------------------------------------------
// 3. LAY MAU
//
// fs = 50 Hz la tan so DANH DINH ("theo ly thuyet"). Con so THUC thi main.cpp
// DO LUONG luc khoi dong roi truyen vao cac module - xem sensors_measureFs().
//
// LICH SU (bai hoc dat gia, khong duoc quen): nhom da tung doi len 100 Hz, nap
// thu thi thay fs thuc chi ~91 Hz - MAX30102 khong chay noi 400 SPS voi 2 den o
// do rong xung 411us. Ket qua la MOI he so bo loc deu sai theo. Nen bay gio:
// ha ve 50 Hz VA tinh he so bo loc theo fs DO DUOC luc chay.
//
// fs cao hon KHONG lam tin hieu tot hon: nhip tim chi nam trong 0,5-3,5 Hz nen
// 50 Hz da thua xa dieu kien Nyquist.
// ---------------------------------------------------------------------------
static const uint16_t SAMPLE_RATE_HZ   = 50;                          // Hz - fs danh dinh
static const uint32_t SAMPLE_PERIOD_US = 1000000UL / SAMPLE_RATE_HZ;  // 20000 us = 20 ms giua 2 mau

// Neu vong doc bi tre hon nguong nay (tinh theo so mau) thi coi nhu mat dong
// bo, dat lai moc thoi gian thay vi co chay bu don dap. 5 mau o 50 Hz = 100 ms.
// Chuyen nay hay xay ra ngay sau khi ve man hinh, vi ve man hinh chiem bus I2C
// khoang 23 ms.
static const uint8_t SAMPLE_RESYNC_LATE = 5;  // mau

// Do fs THUC trong bao lau luc khoi dong. 3 giay = 150 mau, du de trung binh
// hoa ma khong bat nguoi dung cho lau.
static const uint32_t FS_MEASURE_MS = 3000;  // ms

// Neu fs do duoc roi ra ngoai khoang nay thi coi la do sai (cam bien chua san
// sang) va dung tam con so danh dinh.
static const float FS_MIN_VALID = 20.0f;   // Hz
static const float FS_MAX_VALID = 200.0f;  // Hz

// Cho mau dau tien toi da bao lau khi do fs. O 50 Hz mau moi den moi 20 ms,
// nen qua 500 ms ma chua co mau nao nghia la cam bien khong chay.
static const uint32_t FS_FIRST_SAMPLE_TIMEOUT_MS = 500;  // ms


// ---------------------------------------------------------------------------
// 4. MAX30102 (cam bien quang hoc)
//
// MAX_SAMPLE_RATE_HZ la toc do NOI BO cua cam bien (truoc khi gop trung binh).
// MAX_SAMPLE_AVERAGE la so mau gop lai thanh 1 truoc khi day vao FIFO.
// Toc do HIEU DUNG = 200 / 4 = 50 Hz.
//
// Viec gop trung binh 4 mau o 200 Hz dong vai tro BO LOC CHONG CHONG PHO
// (anti-aliasing) truoc khi ha xuong 50 Hz.
//
// Nhieu dien luoi Viet Nam la 50 Hz: o fs = 50 Hz thi thanh phan 50 Hz roi
// dung diem lay mau nen bi "gap" ve 0 Hz (thanh DC) - ma DC da bi tang 0 tach
// ra roi. Vi vay KHONG can bo loc notch 50 Hz rieng.
// ---------------------------------------------------------------------------
static const uint16_t MAX_SAMPLE_RATE_HZ = 200;  // Hz - toc do noi bo cam bien
static const uint8_t  MAX_SAMPLE_AVERAGE = 4;    // gop 4 mau -> 200/4 = 50 Hz hieu dung

static const uint8_t  MAX_LED_MODE    = 2;      // 2 = bat ca den do (Red) va hong ngoai (IR)
static const uint16_t MAX_PULSE_WIDTH = 411;    // us - do rong xung LED, do phan giai ADC 18 bit
static const uint16_t MAX_ADC_RANGE   = 16384;  // tam do ADC (nA) - rong nhat, cho bien do AC lon nhat


// ---------------------------------------------------------------------------
// 5. AGC - TU DONG CHINH DO SANG DEN LED
//
// Ngon tay day/mong, da sang/toi cho luong anh sang xuyen qua rat khac nhau.
// AGC keo muc DC ve gan AGC_DC_TARGET: khong toi den mat song, khong sang den
// bao hoa (cat ngon song).
//
// TAI SAO DAT MUC TIEU CAO (120000) chu khong phai giua khoang:
// PI cua thiet bi nay chi 0,1-0,4%, nghia la bien do AC chi bang 0,1-0,4% cua
// DC. Nhieu nen cua ADC gan nhu KHONG DOI theo do sang, trong khi AC thi TI LE
// THUAN voi DC. Vay DC cang cao thi ty so tin hieu/nhieu cang tot. Dat muc tieu
// gap doi so voi trung binh hinh hoc cua [20000, 200000] cho ta gan gap doi SNR
// ma van con khoang an toan truoc nguong bao hoa 200000.
//
// AGC NHAY MOT BUOC (khac han ban cu leo dan +/-5 moi 300 ms):
// Do sang va muc DC gan nhu ti le thuan, nen thay vi do dam, ta tinh thang:
//     do_sang_moi = do_sang_cu * (DC_muc_tieu / DC_do_duoc)
// Ban cu leo tu 30 len muc dung co the mat 10-15 buoc x 300 ms = 3-4,5 giay -
// do la mot phan lon cua "hon 10 giay moi ra so". Nhay mot buoc chi mat 0,1 s.
// Sau buoc nhay moi quay ve tinh chinh dan +/-AGC_STEP cho muot.
// ---------------------------------------------------------------------------
static const uint8_t  AGC_BRIGHTNESS_INIT = 30;      // 0..255 - do sang luc khoi tao
static const uint8_t  AGC_STEP            = 5;       // moi lan tinh chinh cong hoac tru 5
static const uint32_t AGC_INTERVAL_MS     = 300;     // ms - tinh chinh 300 ms mot lan
static const uint32_t AGC_SAT_LOW         = 20000;   // muc DC IR: duoi nguong nay -> tang sang
static const uint32_t AGC_SAT_HIGH        = 200000;  // muc DC IR: tren nguong nay -> giam sang
static const uint32_t AGC_DC_TARGET       = 120000;  // muc DC IR mong muon (xem giai thich o tren)
static const uint8_t  AGC_BRIGHTNESS_MIN  = 5;       // khong ha thap hon
static const uint8_t  AGC_BRIGHTNESS_MAX  = 255;     // khong tang cao hon

// --- PHAT HIEN BAO HOA ADC (them 09/09/2026) ---
//
// Bo chuyen doi cua MAX30102 la 18 bit, gia tri lon nhat = 2^18 - 1 = 262143.
// Khi tin hieu cham tran, DINH SONG BI CAT CUT: gia tri that cao hon nhung may
// chi doc duoc 262143.
//
// LOI DA GAP THUC TE: nhom bao SpO2 hien 83%. Tinh nguoc ra R = 1,08 - gap 2,4
// lan muc binh thuong 0,44. Mot trong hai duong dan toi con so do la dinh song
// hong ngoai bi cat cut: bien do do duoc nho di gia tao -> mau so cua R be lai
// -> R vot len -> SpO2 tut xuong. Va vi CA HAI kenh deu bi anh huong khac nhau
// nen ty le R sai hoan toan.
//
// AGC cu chi giam den khi DC vuot AGC_SAT_HIGH = 200000, trong khi tran la
// 262143 - nghia la DINH SONG co the cham tran TU LAU truoc khi AGC kip phan ung
// (AGC chi chinh moi 300 ms). Nen phai phat hien rieng va xu ly NGAY.
static const uint32_t ADC_SATURATION_LEVEL = 258000;  // coi la bao hoa tu muc nay
// Khi bao hoa: giam do sang ngay lap tuc theo he so nay, khong cho het 300 ms.
static const float    AGC_SATURATION_BACKOFF = 0.75f;

// So mau cho sau khi phat hien ngon tay roi moi thuc hien buoc nhay AGC.
// 25 mau = 0,5 s. LUC DAU dat 5 mau (0,1 s) nhung nap thu thuc te cho thay 0,1 s
// la QUA SOM: ngon tay con dang ep xuong, muc DC con dang tang manh, nen ty le
// tinh ra bi sai va den van bi day len kich 255 roi bao hoa.
static const uint8_t AGC_JUMP_AFTER_SAMPLES = 25;

// Cho phep nhay lai toi da bao nhieu lan moi lan dat ngon tay. Mot lan thuong
// la du, nhung neu lan dau van con bao hoa (vi luc do DC chua on dinh) thi phai
// co co hoi sua lai. Moi lan cach nhau AGC_JUMP_AFTER_SAMPLES mau.
static const uint8_t AGC_MAX_JUMPS = 3;

// Sau khi mat ngon tay, GIU NGUYEN do sang trong bao lau roi moi tra ve muc
// khoi tao. Trong khoang nay, dat lai ngon tay se do duoc ngay ma khong phai
// cho AGC hoi tu lai tu dau.
//
// LOI DA GAP THUC TE: ban truoc DAP do sang ve 30 ngay lap tuc khi mat ngon tay.
// Chi can ngon tay xe dich mot chut la diem lam viec bi pha, muc DC dang giu tro
// thanh sai hoan toan, va phai xay dung lai tu dau. Man hinh nhap nhay lien tuc.
static const uint32_t AGC_IDLE_RESET_MS = 3000;  // ms


// ---------------------------------------------------------------------------
// 6. TACH DC va CHUAN HOA TI LE  (tang 0)
//
// Buoc 1 - tach DC bang EMA (trung binh truot ham mu):
//     dc = alpha*dc + (1-alpha)*mau_moi
// alpha = 0,99 o 50 Hz -> hang so thoi gian ~100 mau = 2 giay.
//
// Buoc 2 - CHUAN HOA TI LE (day la diem moi quan trong nhat cua ban nay):
//     x = (mau_moi - dc) / dc
//
// TAI SAO PHAI CHIA CHO dc:
// Rat nhieu loai nhieu la nhieu NHAN TINH - chung nhan vao ca tin hieu:
//   - den LED nong len thi sang yeu di  -> ca AC lan DC cung giam theo ty le
//   - AGC doi do sang                   -> ca AC lan DC cung nhay theo ty le
//   - da day hay mong                   -> ca AC lan DC cung doi theo ty le
// Khi ta CHIA cho dc, tat ca nhung thu do TRIET TIEU HET bang mot phep chia -
// khong can bat ky bo loc nao. Bo loc chi tri duoc nhieu CONG TINH.
//
// Loi ich thu hai, rat lon: AC/DC chinh la dai luong ma SpO2 can. Sau khi chuan
// hoa, ty le R cua SpO2 tro thanh ty le bien do cua hai kenh da chuan hoa - sach
// va khong phu thuoc dong dien LED nua.
//
// Gia tri x sau chuan hoa la mot ti so KHONG CO DON VI, do lon khoang
// 0,001-0,004 (tuc 0,1-0,4%). PI = (bien do dinh-day cua x) * 100.
// ---------------------------------------------------------------------------
// ---------------------------------------------------------------------------
// CUC TINH SONG PPG  (do duoc ngay 08/09/2026 tren chinh thiet bi nay)
//
// MAX30102 la cam bien PHAN XA (do anh sang doi nguoc lai), khac voi may kep
// dau ngon tay la loai XUYEN QUA. Luc tim bop (tam thu), mau don vao ngon tay
// nhieu hon -> HAP THU anh sang nhieu hon -> phan xa ve IT di -> gia tri doc
// duoc GIAM. Nghia la song mach o day CHUC XUONG, nguoc voi song PPG trong
// sach giao khoa.
//
// SO DO DUOC: do lech (skewness) cua tin hieu da loc = -2,443 (am rat ro).
// Song PPG binh thuong phai co do lech DUONG (dinh nhon len tren, day bet).
//
// HAU QUA NEU KHONG SUA (da gap that):
//   - Thanh phan "do lech" cua SQI bi kep ve 0 VINH VIEN (vi cong thuc kep
//     khoang [0,1]) -> mat trang 40% diem SQI -> SQI tran o ~50, khong bao gio
//     cham 60 -> SpO2 bi chan hoan toan, muc tin cay khong bao gio len 3 vach.
//   - SSF (chi cong suon LEN) bam vao suon hoi phuc cham thay vi suon tam thu
//     doc -> mat tac dung loai song dicrotic.
//   - Ham tim dinh/day de tinh SpO2 lay nham dinh thanh day va nguoc lai.
//
// CACH SUA: nhan -1 vao CA HAI kenh ngay tu tang 0. Vi nhan cung mot so cho ca
// hai kenh nen ty le R cua SpO2 KHONG DOI - phep sua nay an toan tuyet doi voi
// SpO2, chi lam song "lat len" dung chieu.
//
// Neu sau nay doi sang cam bien xuyen qua thi dat lai thanh +1.0f.
static const float PPG_SIGNAL_SIGN = -1.0f;

static const float DC_ALPHA = 0.99f;

// --- EMA HAI TOC DO (them ngay 08/09/2026 sau khi nap thu lan dau) ---
//
// LOI DA GAP THUC TE: chi snap DC mot lan tai thoi diem ir vua vuot nguong 3000
// la CHUA DU. Luc do ngon tay moi cham vao, con dang ep xuong, va gia tri tho
// con dang tang manh (do duoc: snap o 4477 roi vot len 262143 chi trong 1 giay).
// DC bi chot o gia tri qua thap -> (tho - dc)/dc = 57 -> PI hien ra 1342%.
//
// CACH SUA: sau khi snap, chay EMA NHANH (alpha 0.90, hang so thoi gian ~0,2 s)
// trong 1 giay dau de bam kip, roi tang dan len 0.99 (hang so thoi gian 2 giay)
// trong 1 giay tiep theo. Vua nhanh luc dau vua on dinh ve sau - khong phai
// chon mot trong hai.
//
// LUU Y: alpha = 0.90 tuong duong mot bo loc thong cao tai 0,796 Hz, tuc no CAT
// BOT bien do that. Vi vay giai doan nay CHI de bat kip muc DC, KHONG duoc tin
// so do trong luc do - va that vay, BPM can khoang 2 giay moi co so dau tien,
// con SpO2 phai cho het SPO2_SETTLE_MS = 3 giay.
static const float    DC_ALPHA_FAST   = 0.90f;
static const uint16_t DC_FAST_SAMPLES = 50;  // 1 giay chay alpha nhanh
static const uint16_t DC_RAMP_SAMPLES = 50;  // 1 giay tang dan tu nhanh sang cham

// Phat hien ngon tay theo muc DC IR, CO TRE (hysteresis) de khong "chop tat"
// lien tuc khi DC dao dong quanh nguong: phai len tren HIGH moi coi la "co",
// phai tut duoi LOW moi coi la "mat".
static const uint32_t FINGER_THRESHOLD      = 3000;  // co ngon tay khi DC IR > muc nay
static const uint32_t FINGER_THRESHOLD_LOW  = 1800;  // mat ngon tay khi DC IR < muc nay

// CHONG RUNG khi mat ngon tay (them ngay 08/09/2026 sau khi nap thu).
// Gia tri tho phai nam DUOI nguong LIEN TUC bay nhieu mau moi coi la mat that.
// 15 mau = 0,3 giay o 50 Hz.
//
// LOI DA GAP THUC TE: chi can ngon tay xe dich mot chut lam ir tut duoi nguong
// TRONG MOT MAU la ca he thong coi nhu mat ngon tay -> main.cpp goi
// resetPipeline() xoa sach bo do nhip, SQI, SpO2 va dem lai chi so mau tu 0.
// Ket qua: man hinh nhap nhay va so khong bao gio kip on dinh, vi bo do nhip
// can vai giay lien tuc moi tich luy du khoang RR.
static const uint8_t FINGER_LOST_DEBOUNCE_SAMPLES = 15;

// Chan chia cho 0 khi tinh (mau - dc)/dc luc chua co tin hieu.
static const float DC_MIN_VALID = 1.0f;


// ---------------------------------------------------------------------------
// 7. MPU6050 - CAM BIEN GIA TOC
//
// NHAC LAI RANG BUOC CUA DE TAI: gia toc CHI duoc dung lam dau vao cho chi so
// chat luong SQI va lam CONG CHAN (khong do khi tay dang cu dong). TUYET DOI
// KHONG duoc dung gia toc lam tin hieu tham chieu de tru nhieu khoi PPG.
// ---------------------------------------------------------------------------
// Ghi vao thanh ghi ACCEL_CONFIG. 0x08 = tam do +/- 4g (AFS_SEL = 1).
static const uint8_t MPU_ACCEL_RANGE_REG = 0x08;
static const float   MPU_ACCEL_LSB_PER_G = 8192.0f;  // so dem tren 1 g, ung voi tam +/- 4g

// Bo loc thong thap so trong MPU6050. 0x04 ~ 21 Hz bang thong (theo bang
// DLPF_CFG trong datasheet MPU-6000/6050, thanh ghi 26). 21 Hz nam duoi Nyquist
// cua fs = 50 Hz (25 Hz) nen khong lo gap pho.
static const uint8_t MPU_DLPF_CFG = 0x04;

// Chia tan so lay mau noi bo. Khi DLPF_CFG khac 0, tan so goc la 1000 Hz.
// 1000 / (1 + 19) = 50 Hz, khop voi MAX30102.
static const uint8_t MPU_SMPLRT_DIV = 19;


// ---------------------------------------------------------------------------
// 8. BO LOC THONG DAI BUTTERWORTH  (tang 1)
//
// Bo loc thong dai bac 4 = 2 khau bac 2 (biquad) noi tiep:
//     khau 1: thong CAO (high-pass) fc = 0,5 Hz - chan troi duong nen va nhip tho
//     khau 2: thong THAP (low-pass) fc = 8,0 Hz - chan nhieu tan cao
// Butterworth bac 2 co he so Q = 1/sqrt(2) = 0,7071 (dap ung phang toi da
// trong dai thong, khong gon song).
//
// TAI SAO CHI 2 KHAU chu khong phai 4 khau nhu ban cu:
// Ban cu dung HPF bac 4 (2 khau) noi tiep LPF bac 4 (2 khau) = 4 khau. Do doc
// chan nhieu tot hon, NHUNG do tre nhom cong don len rat lon va - quan trong
// hon - do tre do THAY DOI theo tan so. Nhip cham va nhip nhanh bi tre khac
// nhau, lam meo hinh dang song va do do lam lech vi tri dinh. Voi thiet bi chi
// do luc NGHI (tin hieu von da sach), 2 khau la du va cho song trung thuc hon.
//
// He so b0,b1,b2,a1,a2 KHONG viet cung o day. Chung duoc TINH LUC CHAY trong
// filters.cpp theo fs THUC do duoc, bang cong thuc RBJ Audio EQ Cookbook:
//     w0 = 2*pi*fc/fs ; alpha = sin(w0)/(2Q) ; cosw0 = cos(w0)
//     HPF: b0=(1+cosw0)/2, b1=-(1+cosw0), b2=(1+cosw0)/2
//     LPF: b0=(1-cosw0)/2, b1=1-cosw0,    b2=(1-cosw0)/2
//     a0=1+alpha (chia chuan hoa), a1=-2cosw0, a2=1-alpha
// ---------------------------------------------------------------------------
static const float BUTTER2_Q = 0.70710678f;  // 1/sqrt(2) - he so Q cua Butterworth bac 2

static const float BANDPASS_HPF_FC_HZ = 0.5f;  // Hz - tan so cat thong cao
static const float BANDPASS_LPF_FC_HZ = 8.0f;  // Hz - tan so cat thong thap

// Do loi cua HPF Butterworth bac 2 (fc = 0,5 Hz) tai 0,667 Hz (= 40 bpm, nhip
// cham nhat can do) chi la -0,4 dB, tuc gan nhu khong suy giam. Da kiem tra
// bang tinh toan, khong lo bo sot nhip cham.


// ---------------------------------------------------------------------------
// 9. SSF - SLOPE SUM FUNCTION  (tang 2)
//
// Thuat toan cua Zong, Heldt, Moody & Mark (Computers in Cardiology, 2003).
//
// VAN DE NO GIAI QUYET: song PPG co mot dinh chinh (tam thu) va ngay sau do la
// mot "not lan" nho hon goi la song dicrotic, cach dinh chinh 200-350 ms. Song
// dicrotic nam TRUNG dai tan so cua nhip tim, nen KHONG mot bo loc tan so nao
// tach no ra duoc. Neu dem nham no thanh nhip thi BPM se gap doi.
//
// CACH SSF GIAI QUYET: chi cong phan DOC LEN, bo qua phan doc xuong:
//     z[i] = tong tu k = i-w+1 den i cua max(0, x[k] - x[k-1])
// Suon len cua dinh tam thu doc gap 3-4 lan suon len cua song dicrotic, nen
// sau phep bien doi nay dinh dicrotic chi con 25-40% dinh tam thu - du xa de
// mot nguong don gian chan sach.
//
// Cai dat bang TONG CHAY (running sum): moi mau chi cong phan tang moi vao va
// tru phan tang cu nhat ra khoi cua so. Khong can vong lap.
//
// Cua so goc cua Zong la 128 ms. O 50 Hz, 128 ms = 6,4 mau -> lam tron len 7
// (so le, de can giua). Cua so nay xap xi do dai cua suon len tam thu.
// ---------------------------------------------------------------------------
static const uint8_t SSF_WINDOW_SAMPLES = 7;  // 7 mau = 140 ms o 50 Hz


// ---------------------------------------------------------------------------
// 10. DO DINH BANG NGUONG THICH NGHI  (tang 3)
//
// Dua tren khung TERMA cua Elgendi (PLoS ONE 8(10):e76585, 2013), rut gon cho
// vi dieu khien.
//
// Y TUONG: khong ai chon nguong bang tay ca. Nguong TU SINH RA tu chinh tin
// hieu, bang cach so sanh hai trung binh truot co do dai khac nhau:
//     MA_peak = trung binh truot tren W1 mau  (bang do dai MOT SUON LEN)
//     MA_beat = trung binh truot tren W2 mau  (bang do dai MOT CHU KY NHIP)
// Khi MA_peak vuot len tren MA_beat + mot khoang du tru nho, ta dang o trong
// vung mot nhip. Nho vay nguong tu dong thich nghi voi ngon tay day/mong, da
// sang/toi, PI 0,1% hay 0,4% - khong can chinh tay gi ca.
//
// Cac con so goc cua Elgendi: W1 = 111 ms, W2 = 667 ms, beta = 2%.
// Quy ve so mau o 50 Hz: W1 = 5,55 -> 6 mau ; W2 = 33,35 -> 33 mau.
// ---------------------------------------------------------------------------
static const uint8_t  BEAT_MA_PEAK_SAMPLES = 6;   // W1 - 120 ms o 50 Hz
static const uint8_t  BEAT_MA_BEAT_SAMPLES = 33;  // W2 - 660 ms o 50 Hz
static const float    BEAT_THRESHOLD_BETA  = 0.02f;  // khoang du tru = 2% cua muc trung binh chung

// Mot "khoi quan tam" phai rong it nhat bang nay moi duoc coi la nhip that.
// Khoi hep hon chi la mot gai nhieu ngan.
static const uint8_t BEAT_MIN_BLOCK_SAMPLES = 4;  // 80 ms

// THOI GIAN TRO (refractory): sau khi nhan mot nhip, cam nhan nhip moi trong
// khoang nay. 300 ms tuong ung chan nhip nhanh hon 200 bpm - cao hon nhieu so
// voi gioi han an toan 150 bpm nen KHONG bao gio chan mat mot nhip that ma ta
// can canh bao. Day la tuyen phong thu THU BA chong dem doi nhip (thu nhat la
// SSF, thu hai la nguong thich nghi).
static const uint16_t BEAT_REFRACTORY_MS = 300;  // ms

// --- CHO ON DINH TRUOC KHI BAT DAU DO NHIP (them 08/09/2026) ---
//
// LOI DA GAP THUC TE: ngay lan do dau tien may xuat ra 195 bpm. Con so do tuong
// ung khoang RR = 308 ms - sat ngay tren nguong chan 300 ms. Do KHONG phai nhip
// tim, ma la bo do nhip ban lien tiep o dung gioi han thoi gian tro.
//
// Nguyen nhan: trong ~2 giay dau sau khi dat ngon tay, muc DC con dang bam theo
// ngon tay dang ep xuong. Bo loc thay mot cu giat lon -> SSF sinh ra suon len
// gia -> cac khoi vuot nguong noi duoi nhau. Va vi day la PHEP DO DAU TIEN nen
// Kalman lay thang khong loc (dung y do thiet ke, de ra so nhanh) -> 195 di
// thang ra man hinh.
//
// CACH SUA: van chay bo loc trong giai doan nay (de bo loc "am" san va khong bi
// qua do khi bat dau do that), nhung CHUA nap mau vao bo do nhip va chua tinh
// SQI. Dung luc het thoi gian cho thi xoa sach trang thai hai module do de chung
// bat dau tu du lieu sach.
//
// 100 mau = 2 giay = dung bang DC_FAST_SAMPLES + DC_RAMP_SAMPLES, tuc dung luc
// muc DC vua on dinh han.
static const uint16_t BEAT_SETTLE_SAMPLES = 100;


// ---------------------------------------------------------------------------
// 11. KHOANG RR va BPM  (tang 4 va 5)
//
// !!! DIEM CUC KY QUAN TRONG - DUNG SUA HAI CON SO NAY THANH 40/150 !!!
//
// Dai RR chap nhan duoc phai RONG HON dai an toan sinh ly. Ly do:
// neu ta chi nhan RR trong khoang 400-1500 ms (= 40-150 bpm) thi BPM di ra
// khoi duong ong se LUON nam trong [40, 150], va ham kiem tra an toan
// safety_isOutOfRange() se KHONG BAO GIO kich hoat duoc - no thanh code chet.
// Nguoi bi nhip nhanh 165 bpm se khong duoc canh bao gi ca.
//
// Vi vay: dai RR = 300-2000 ms (= 30-200 bpm), rong hon han dai an toan
// 40-150 bpm o muc 12. Nhip that su bat thuong VAN di qua duoc duong ong va
// VAN den duoc ham kiem tra an toan.
// ---------------------------------------------------------------------------
static const uint16_t RR_MIN_MS = 300;   // ms - tuong ung 200 bpm (gioi han sinh ly tren)
static const uint16_t RR_MAX_MS = 2000;  // ms - tuong ung  30 bpm (gioi han sinh ly duoi)

// So khoang RR gan nhat giu lai de lay TRUNG VI. Chon so LE de trung vi la mot
// phan tu that, khong phai trung binh cua hai phan tu.
//
// Tang tu 7 len 9 ngay 09/09/2026: trung vi 7 khoang RR chi trum khoang 5,6
// giay, trong khi may kep ngon tay doi chieu thuong trung binh khoang 8 giay.
// Hai cua so do dai khac nhau thi cho hai con so khac nhau NGAY CA KHI ca hai
// deu dung. Chin khoang RR ~ 7,2 giay, gan voi may doi chieu hon.
static const uint8_t RR_HISTORY_MAX = 9;

// Mot khoang RR moi lech qua ty le nay so voi trung vi hien tai thi bi LOAI
// (coi la nhip gia hoac bo sot nhip). 0,30 = 30%, nguong quen thuoc trong xu ly
// nhieu cua tin hieu bien thien nhip tim.
static const float RR_REJECT_FRACTION = 0.30f;

// Bat dau ap dung phep loai ngoai lai o tren tu khoang RR thu MAY.
//
// Dat bang 1 nghia la: khoang RR thu HAI da phai so voi khoang thu nhat, lech
// qua 30% thi bi loai.
//
// LY DO (sua 09/09/2026): truoc day dat bang 3, nghia la hai khoang RR dau tien
// duoc nhan MA KHONG QUA KIEM TRA NAO. Ma con so hien ra dau tien lai tinh tu
// dung hai cai do - nen mot nhip gia le te la lam lech ngay so dau tien. Kiem
// tra tu khoang thu hai thi chi ton them thoi gian DUNG LUC co bat thuong, tuc
// dung luc dang can than trong.
static const uint8_t RR_REJECT_MIN_COUNT = 1;

// --- CHONG "KHOA CUNG" TRUNG VI RR (them 09/09/2026) ---
//
// LOI DA GAP THUC TE: khi tiep xuc kem, bo do nhip bo sot nhip -> sinh ra cac
// khoang RR GAP DOI. Vai cai lot vao lich su 9 khoang la trung vi bi keo ve gia
// tri gap doi. Tu do phep loai ngoai lai 30% quay ra LOAI CHINH CAC KHOANG RR
// DUNG, vi bay gio chung moi la ngoai lai so voi trung vi da sai.
// Do duoc: trung vi RR = 730 ms (82 bpm) nhung thiet bi xuat ra 49 bpm.
//
// Day la bay "sai mot lan roi tu bao ve cai sai do" - he thong cang chac chan
// thi cang sai. Cach thoat duy nhat la: neu LIEN TIEP nhieu khoang RR bi loai,
// thi chinh TRUNG VI moi la thu dang sai, khong phai cac phep do. Luc do phai
// xoa lich su va do lai tu dau.
static const uint8_t RR_REJECT_STREAK_MAX = 4;


// ---------------------------------------------------------------------------
// 12. MUC DO TIN CAY
//
// Triet ly khac han ban cu: ban cu CHAN khong hien so cho toi khi chac chan
// (mat hon 10 giay). Ban nay HIEN SO NGAY va noi ro no chac chan den dau bang
// 1-3 vach tren man hinh. Nguoi dung thay so tu giay thu ~2,5 va tu biet no
// chua chac chan; den giay thu ~6 thi 3 vach sang len.
// ---------------------------------------------------------------------------
static const uint8_t CONF_NONE   = 0;  // chua co so - hien "--"
static const uint8_t CONF_LOW    = 1;  // 1 vach - moi co 1 khoang RR
static const uint8_t CONF_MEDIUM = 2;  // 2 vach - 2-3 khoang RR
static const uint8_t CONF_HIGH   = 3;  // 3 vach - >= 4 khoang RR va SQI du cao

// So RR toi thieu de HIEN SO. Dat bang 2, khong phai 1.
//
// Ly do (do duoc 08/09/2026): mot khoang RR duy nhat KHONG DU de tin. Chi can
// hai lan bat nhip gia lien tiep la ra mot con so vo ly - da thay 195 bpm ngay
// lan do dau. Ngoai ra ngay ca khi bat dung, bien thien nhip tu nhien giua hai
// nhip lien tiep luc nghi da la +/-3-5 bpm, nen mot RR don le cho sai so +/-8 bpm.
// Doi them mot nhip (~0,8 giay) doi lai con so dang tin hon nhieu.
static const uint8_t CONF_LOW_MIN_RR    = 2;   // so RR toi thieu de hien so (1 vach)
static const uint8_t CONF_MEDIUM_MIN_RR = 3;   // so RR toi thieu de len 2 vach
static const uint8_t CONF_HIGH_MIN_RR   = 4;   // so RR toi thieu de len 3 vach
static const float   CONF_HIGH_MIN_SQI  = 60.0f;  // SQI toi thieu de len 3 vach


// ---------------------------------------------------------------------------
// 13. BO LOC KALMAN 1 CHIEU TREN BPM  (tang 6)
//
// Y tuong "R duoc dieu chinh boi SQI" lay tu Li, Mark & Clifford,
// Physiological Measurement 29(1):15-32, 2008.
//
// Trang thai chi co MOT bien: x = BPM. Mo hinh buoc ngau nhien (random walk).
//   Du doan:  P = P + Q
//   Cap nhat: K = P / (P + R) ; x = x + K*(z - x) ; P = (1 - K)*P
//
// Q = phuong sai cua NHIP TIM THAT (no thay doi that su bao nhieu giua 2 lan do)
// R = phuong sai cua PHEP DO (ta do sai bao nhieu)
// Ty le Q/R quyet dinh bo loc tin vao du lieu moi bao nhieu phan tram.
// ---------------------------------------------------------------------------
// Q: luc nghi, nhip tim dao dong theo nhip tho (goi la loan nhip xoang ho hap)
// khoang +/-3 bpm voi chu ky ~4 giay. Voi khoang 4 lan cap nhat trong mot chu
// ky tho, do lech chuan cua buoc nhay giua 2 lan cap nhat lien tiep vao khoang
// 1 bpm -> Q = 1^2 = 1,0.
// Neu thay so bam CHAM so voi nhip that thay doi: TANG Q len 2-4.
// Neu thay so nhay lung tung: GIAM Q ve 0,3.
static const float KALMAN_Q = 1.0f;  // bpm^2

// R tinh theo SQI:  R = R_MIN + R_SPAN * (1 - SQI/100)^2
// Bang gia tri:  SQI=100 -> R=1,0 (sd 1,0 bpm)   SQI=60 -> R=10,6 (sd 3,3 bpm)
//                SQI= 80 -> R=3,4 (sd 1,8 bpm)   SQI=20 -> R=39,4 (sd 6,3 bpm)
// Dung BINH PHUONG cua (1 - SQI/100) chu khong phai bac nhat, vi 3 ly do:
//   (a) vung SQI cao rat "nhay" - tin hieu that sach thi bo loc bam gan nhu
//       tuc thoi, dung muc tieu toc do
//   (b) vung SQI thap thi R bao hoa muot, khong vot vo han nhu cong thuc 1/SQI
//   (c) phuong sai co don vi binh phuong nen quan he binh phuong la tu nhien
static const float KALMAN_R_MIN  = 1.0f;   // bpm^2 - R khi SQI = 100
static const float KALMAN_R_SPAN = 60.0f;  // bpm^2 - do rong khoang bien thien cua R
static const float KALMAN_SQI_FLOOR = 10.0f;  // khong cho SQI tut duoi muc nay khi tinh R

// P0 = phuong sai ban dau. DE RAT LON CO CHU DICH - day la mot thu thuat TOC DO:
// bo loc "biet rang no chua biet gi" nen no tin gan nhu tuyet doi vao vai phep
// do dau tien, roi tu dong chuyen sang che do lam muot khi P tut xuong.
// Voi P0 = 400 va R = 16 (SQI ~ 50): K = 400/416 = 0,96 - phep do thu hai duoc
// nhan gan nhu tron ven. Hanh vi "nhanh luc dau, muot ve sau" TU SINH RA tu
// phuong trinh, khong can viet mot cai if nao ca.
static const float KALMAN_P0 = 400.0f;  // bpm^2 (tuong ung do lech chuan 20 bpm)

// Khi dat lai ngon tay trong vong 10 giay: giu BPM cu nhung dat lai P vua phai
// (tin vua phai vao gia tri cu, vi rat co the van la nguoi do).
static const float    KALMAN_P_REACQUIRE  = 100.0f;  // bpm^2 (sd 10 bpm)
static const uint32_t REACQUIRE_WINDOW_MS = 10000;   // ms

// Khi SQI duoi muc nay: CHI chay buoc du doan (P = P + Q), KHONG cap nhat.
// -> so tren man hinh dung yen thay vi nhay lung tung. Nhung P van lon dan moi
// giay, nen khi tin hieu tot tro lai thi bo loc bat kip ngay trong 1-2 nhip.
static const float KALMAN_FREEZE_SQI = 25.0f;

// SQI toi thieu de nhan PHEP DO DAU TIEN lam gia tri khoi dau.
//
// LOI DA GAP THUC TE (do duoc 09/09/2026): phep do dau tien duoc nhan VO DIEU
// KIEN, bo qua hoan toan kiem tra chat luong - vi doan "if (!s_ready)" nam
// TRUOC doan kiem tra KALMAN_FREEZE_SQI. Ket qua do duoc: mot lan do co SQI chi
// 9-13 (tin hieu rac) van duoc lay lam gia tri khoi dau, ra 42,2 bpm. Ngay sau
// do SQI tut duoi 25 nen Kalman DONG BANG va giu nguyen con so rac ay suot
// 20 GIAY truoc khi bo dan len gia tri that (~85 bpm).
//
// Dat 50 chu khong phai 25: gia tri khoi dau anh huong RAT LAU (bo loc phai mat
// nhieu nhip moi keo ve duoc), nen no phai dat chuan cao hon mot phep do thuong.
static const float KALMAN_MIN_SQI_INIT = 50.0f;


// ---------------------------------------------------------------------------
// 14. CHI SO CHAT LUONG TIN HIEU - SQI (0-100)
//
// Ba thanh phan CONG lai voi trong so (tong = 1,0), roi NHAN voi cong chan
// chuyen dong. Dung phep NHAN cho chuyen dong chu khong phai cong, vi chuyen
// dong khong phai "mot khia canh chat luong" ma la mot dieu kien PHU DINH:
// neu tay dang cu dong thi moi chi so kia deu vo nghia, du chung dep den dau.
// ---------------------------------------------------------------------------
// CUA SO TRUOT (sua ngay 08/09/2026 sau khi do thoi gian ra so thuc te).
//
// VAN DE DA DO DUOC: ban dau dung cua so 2 giay KHONG CHONG LAN - tinh xong mot
// cua so thi xoa sach roi gom lai tu dau. Hau qua:
//   - gia tri SQI dau tien som nhat cung phai cho toi t = 2 giay
//   - trong ~2 giay dau, muc DC con dang bam theo ngon tay dang ep xuong nen PI
//     vot qua nguong vo ly -> CA CUA SO BI VUT BO -> cho them 2 giay nua
//   - hai cua so dau hong la mat 6 giay moi co SQI dau tien
// Do chinh la ly do do duoc: 7 giay moi hien nhip tim, 17 giay moi hien SpO2.
// Man hinh chi hien so khi SQI >= 35, con SpO2 doi SQI >= 60.
//
// CACH SUA: cua so TRUOT - giu 75 mau gan nhat trong mot vong dem, va tinh lai
// SQI moi 25 mau. Mot cua so hong chi ton 0,5 giay thay vi 2 giay.
//
// Vi sao 75 mau (1,5 giay) chu khong phai 100: o nhip 75/phut, 1,5 giay chua
// khoang 1,9 nhip - du de do lech (skewness) on dinh. Ngan hon nua (1 giay =
// 1,25 nhip) thi ket qua phu thuoc vao viec cua so bat dau o dau trong chu ky.
static const uint16_t SQI_WINDOW_SAMPLES = 75;  // 1,5 giay o 50 Hz
static const uint16_t SQI_UPDATE_EVERY   = 25;  // tinh lai moi 0,5 giay
// Toi thieu bay nhieu mau moi cho ra so dau tien (khong doi day 75 mau moi tinh).
static const uint16_t SQI_MIN_SAMPLES    = 50;  // 1 giay

// --- Thanh phan 1: DO LECH (skewness), trong so 0,40 ---
// Cong thuc: SSQI = trung binh cua ((x - mu)/sigma)^3
// Y nghia de giai thich: song PPG sach co dinh nhon vot LEN TREN con phan day
// thi bet va keo dai -> phan bo gia tri "lech ve phia duong". Nhieu ngau nhien
// thi doi xung -> do lech ~ 0. Nhieu do cham tay thi lech am.
// Elgendi (Bioengineering 3(4):21, 2016) so sanh 8 chi so chat luong PPG va ket
// luan do lech la chi so MANH NHAT (F1 = 86,0%).
// Muc do lech coi la "tot" -> 100 diem.
// DO DUOC 08/09/2026 tren tin hieu sach (sau khi da sua cuc tinh): |do lech|
// khoang 2,4. Dat nguong 1,5 de tin hieu tot dat diem cao ma van con khoang
// phan biet voi tin hieu kem - neu dat bang 2,4 thi hau nhu khong bao gio dat
// 100 diem, neu dat 1,0 thi ca tin hieu tam duoc cung dat 100.
// VAN CAN kiem tra lai tren ca 3 nguoi truoc khi chot.
static const float SQI_SKEW_REF   = 1.5f;
static constexpr float SQI_WEIGHT_SKEW = 0.40f;

// CHAN GIA TRI PI VO LY (them ngay 08/09/2026 sau khi nap thu lan dau).
// Neu PI tinh ra lon hon muc nay thi cua so 1,5 giay do dang bi hong - do bao hoa
// den, do vua dat/nhac ngon tay, hoac muc DC chua duoi kip. Khi do KHONG duoc
// cap nhat SQI: neu van cap nhat thi thanh phan tuoi mau se dat diem toi da va
// SQI bao "tin hieu tot" trong khi that ra la rac.
// (Do duoc thuc te luc bao hoa: PI = 1342%. PI that cua thiet bi nay 0,1-0,4%.)
// Noi tu 3,0 len 5,0 ngay 09/09/2026: do thuc te voi tiep xuc TOT cho PI len
// toi 2,094%, sat qua nguong cu. Neu de 3,0 thi mot nguoi tuoi mau tot se bi
// vut het cua so SQI va khong do duoc - dung kieu loi "dieu kien khong bao gio
// dung" ma du an da gap ba lan.
// Muc 5,0 van bat duoc kieu hong that su: khi den bao hoa da tung do duoc
// PI = 1342%.
// Ha lai ve 3,5 ngay 09/09/2026 (truoc do noi len 5,0 - noi qua tay).
// SO DO DUOC:
//   tiep xuc TOT  : PI toi da 2,094  -> 3,5 con du cho, khong chan nham
//   tiep xuc XAU  : PI vot toi 4,128 -> voi nguong 5,0 thi cua so rac nay LOT
//                   QUA, gop phan lam bo do nhip sai 34% so nhip
// 3,5 nam giua hai vung do: khong chan nham nguoi tuoi mau tot, nhung bat duoc
// cua so bi transient. Van bat duoc kieu hong nang (den bao hoa cho PI = 1342%).
static const float PI_SANITY_MAX_PERCENT = 3.5f;

// --- Thanh phan 2: TUOI MAU (perfusion index), trong so 0,30 ---
// PI = (bien do dinh-day cua tin hieu da chuan hoa) * 100, don vi phan tram.
// 0,30% la muc DO DUOC TREN CHINH THIET BI NAY. TUYET DOI khong lay chuan lam
// sang 1-2% cua may kep dau ngon tay: cam bien phan xa dat o dot gan ngon tro
// cho PI thap hon nhieu (0,1-0,4%). Neu lay 1-2% thi diem PI se luon ~15 va
// thanh phan nay mat tac dung.
// CON SO NAY PHAI KIEM TRA LAI bang so lieu thuc cua 3 nguoi trong nhom.
static const float SQI_PI_REF_PERCENT = 0.30f;
static constexpr float SQI_WEIGHT_PI   = 0.30f;

// --- Thanh phan 3: DO DEU CUA NHIP (regularity), trong so 0,30 ---
// CV = do lech chuan cac RR / trung binh cac RR.
// Y nghia: neu bo do dinh sai (bo sot hoac dem doi) thi chuoi RR nhay lung
// tung, CV vot len. Day la cach TU KIEM TRA re tien nhat.
static const float SQI_RR_CV_REF  = 0.15f;  // CV 15% da la rat khong deu luc nghi
static constexpr float SQI_WEIGHT_REG = 0.30f;
// Khi chua du 3 khoang RR: cho diem trung tinh 50 (khong thuong khong phat).
// KHONG duoc cho 0, vi nhu vay se dim SQI trong 3 giay dau va lam cham dung cai
// ma ta dang co gang tang toc.
static const float SQI_REG_NEUTRAL_SCORE = 50.0f;

// --- Cong chan chuyen dong (nhan, gia tri 0 den 1) ---
// a_rms = do lech chuan cua do lon vector gia toc tren cua so 2 giay, don vi g.
// Tru trung binh de bo trong luc MA KHONG phu thuoc sai lech hieu chinh cua cam
// bien (tot hon cach lay |a| - 1,0g).
// Vung giua hai nguong la doan chuyen tiep TUYEN TINH chu khong phai bac thang,
// de SQI khong nhay giat gay nhap nhay tren man hinh.
// Rung tay tu nhien khi giu ngon tay ap len cam bien nam khoang 0,01-0,03 g nen
// KHONG bi phat oan.
// SUA 09/09/2026 - siet chat lai sau khi nhom bao "chi cu dong nhe la do sai ngay".
//
// SO DO DUOC khi ngoi yen that su: a_rms = 0,003 - 0,011 g.
// Nguong cu (0,03 / 0,15) qua LONG: cu dong tinh tien nhe chi tao ra khoang
// 0,04 g, nen cong chan van mo gan het -> SQI van cao -> Kalman van cap nhat
// bang so rac. Ma nhip gia do chuyen dong thuong lech duoi 30% so voi nhip that
// nen lot luon qua phep loai khoang RR ngoai lai.
//
// Nguong moi cach muc nghi that (0,011) khoang gan hai lan - du cho rung tay tu
// nhien, nhung bat duoc cu dong nhe.
static const float MOTION_STILL_G = 0.020f;  // g - duoi muc nay moi coi la dung yen
static const float MOTION_BLOCK_G = 0.060f;  // g - tren muc nay coi la dang cu dong han

// Cua so tinh do lech chuan cua gia toc. Giu 2 giay (khong bam theo cua so SQI
// nua) vi rung tay la hien tuong cham hon, cua so dai hon thi on dinh hon.
static const uint16_t MOTION_WINDOW_SAMPLES = 100;  // 2 giay o 50 Hz

// --- Cac nguong su dung SQI ---
// --- CHONG NHAP NHAY CHI SO SQI (them 08/09/2026 sau khi do thuc te) ---
//
// LOI DA GAP: khi doi sang cua so truot (tinh lai moi 0,5 giay), chi can MOT
// cua so dinh nhieu nhe la SQI roi thang tu ~80 xuong 0, roi 0,5 giay sau lai
// vot len 80. Hai hau qua day chuyen:
//   1. Man hinh hien so khi SQI >= 35 -> so AN HIEN lien tuc, khong doc duoc
//   2. Kalman dong bang khi SQI < 25 -> moi lan SQI ve 0 no ngung cap nhat va
//      do bat dinh P phinh to -> khi SQI vot lai thi he so Kalman rat lon va
//      BPM NHAY THANG toi phep do tho gan nhat, ke ca phep do xau. Do la ly do
//      so hien ra "khong dung".
//
// CACH SUA: SQI LEN NHANH, XUONG TU TU.
//   - Len: lay ngay gia tri moi (giu duoc toc do ra so vua cai thien duoc)
//   - Xuong: loc mu voi he so duoi day, moi lan cap nhat chi tut mot phan
// Nho vay mot cua so xau le te chi lam SQI hoi giam, con tin hieu xau THAT SU
// (nhieu cua so xau lien tiep) van keo SQI xuong duoc trong khoang 1,5 giay.
static const float SQI_FALL_ALPHA = 0.60f;  // moi lan cap nhat (0,5 s) giu 60% gia tri cu

// Nguong hien so co DO TRE (hysteresis): hien khi vuot len tren SQI_MIN_TO_SHOW,
// va chi tat khi tut xuong duoi SQI_HIDE_BELOW. Hai nguong khac nhau thi gia tri
// dao dong quanh mot nguong duy nhat se khong gay chop tat.
static const float SQI_MIN_TO_SHOW    = 35.0f;  // vuot len tren muc nay -> bat dau hien so
static const float SQI_HIDE_BELOW     = 25.0f;  // tut xuong duoi muc nay -> quay ve "--"

// --- BAO CHAT LUONG TIEP XUC NGAY TREN MAN HINH (them 09/09/2026) ---
//
// LY DO: hai lan do cach nhau 6 phut, cung mot nguoi, cung thiet bi:
//    15:50  PI = 1,54  SQI = 88  -> du lieu hoan hao, sai so nhip tim 0,0 bpm
//    15:56  PI = 0,17  SQI = 34  -> 95% du lieu bo di, SpO2 khong tinh duoc lan nao
// Khac biet duy nhat la CACH DAT NGON TAY. Nhung nguoi do KHONG CO CACH NAO
// BIET tiep xuc da tot chua cho toi khi do xong moi thay du lieu hong.
//
// Nen man hinh phai noi thang cho nguoi do biet.
//
// MUC 1 - PI QUA YEU: tin hieu qua nho -> bao "EP CHAT HON".
static const float PI_CONTACT_POOR = 0.40f;

// MUC 2 - PI CO ON DINH KHONG (SUA 12/09/2026).
//
// LOI CUA BAN CU: bao "TOT" khi PI >= 1,00. Nhom do thay man hinh bao TOT ma
// SpO2 van thap hon may kep 2-3%. Kiem tra lai 18 file do thi DO LON cua PI
// KHONG lien quan gi den tiep xuc tot hay xau:
//     file tiep xuc tot (R <= 0,43) : PI trung binh 0,48 - 2,30
//     file tiep xuc xau (R >= 0,48) : PI trung binh 0,35 - 1,43
// Tuc la ban cu bao TOT ca luc tiep xuc dang xau - kieu hong TRAN AN, nguy hiem
// nhat vi nguoi do tin vao con so sai.
//
// CAI THAT SU PHAN BIET: PI co DAO DONG hay khong. Tiep xuc xau (ep qua manh,
// tay thap hon tim, day siet) lam bien do mach phap phong. Do bang HE SO BIEN
// THIEN: CV = do_lech_chuan(PI) / trung_binh(PI), tren 10 lan cap nhat PI gan
// nhat (5 giay). Dung CV chu khong dung do lech chuan de khong phu thuoc muc PI
// rieng cua tung nguoi.
//
// SO DO DUOC (449 cua so 5 giay, bo cac file nin tho vi nin tho lam doi R that):
//     CV < 0,10      -> 95% cua so co R tot (<= 0,43)
//     CV 0,10-0,15   -> 73%
//     CV 0,15-0,20   -> 50%
//     CV > 0,20      -> chi 27-34%
//
// LUU Y: nhat ky 10/09 ghi "do lech chuan PI tren CA FILE <= 0,46 la tot,
// >= 0,69 la xau". Khi them cac file do sau thi hai nhom CHONG LEN NHAU (file
// tot 0,25-0,86, file xau 0,31-1,27) - tieu chi do khong dung duoc.
static const uint8_t CONTACT_PI_HISTORY = 10;  // so lan cap nhat PI (moi 0,5 s) -> 5 giay

// Nguong CO DO TRE, chon bang MO PHONG dung logic nay tren 17 file do:
//   vao TOT : CV <= 0,10  VA  SQI >= 50
//   ra TOT  : CV >  0,15  HOAC SQI <  40
// Ket qua mo phong:
//   file tiep xuc XAU: bao TOT trung binh 0% thoi gian, nhieu nhat 2%
//   file tiep xuc TOT: bao TOT trung binh 48% thoi gian
//   chu doi trung binh 2,5 lan/phut (khong nhap nhay)
// Da thu nguong long hon (0,15 / 0,20): file tot len 57%, NHUNG co file XAU bi
// bao TOT toi 43% thoi gian. Chon nguong chat: thiet bi da NOI "TOT" thi phai
// tin duoc. Doi lai, tiep xuc tot van co luc bao "CHUA ON DINH" (luc moi dat
// tay, luc nin tho) - hong theo huong AN TOAN.
// CHI MOI DO TREN 1 NGUOI - phai kiem tra lai tren ca 3 nguoi.
static constexpr float CONTACT_CV_ENTER_GOOD  = 0.10f;
static constexpr float CONTACT_CV_LEAVE_GOOD  = 0.15f;
static constexpr float CONTACT_SQI_ENTER_GOOD = 50.0f;
static constexpr float CONTACT_SQI_LEAVE_GOOD = 40.0f;

// Bon trang thai tiep xuc - dung cho man hinh, dong Serial va cot CSV "contact".
static const uint8_t CONTACT_CHECKING = 0;  // chua du 5 giay du lieu -> "DANG KIEM TRA"
static const uint8_t CONTACT_WEAK     = 1;  // PI < PI_CONTACT_POOR    -> "EP CHAT HON"
static const uint8_t CONTACT_UNSTABLE = 2;  // PI dao dong / SQI thap  -> "CHUA ON DINH"
static const uint8_t CONTACT_GOOD     = 3;  // PI on dinh VA SQI du    -> "TOT"

// Nang tu 60 len 70 ngay 10/09/2026 - CO CAN CU TU 12 LAN DO.
//
// PHAT HIEN: xep 12 lan do theo do on dinh cua PI thi R tach thanh HAI CUM ro
// rang, khong co gi o giua:
//     tiep xuc TOT (PI do lech <= 0,46) -> R = 0,395-0,415 -> SpO2 97,7-98,3
//     tiep xuc XAU (PI do lech >= 0,69) -> R = 0,537-0,544 -> SpO2 94,1-96,6
//     (12/09/2026: tieu chi "do lech chuan PI tren ca file" nay KHONG con dung
//      khi them du lieu - xem CONTACT_PI_HISTORY o tren.)
// May kep ngon tay doi chieu doc 98%.
//
// Nghia la tiep xuc kem KHONG chi gay nhieu ngau nhien - no day R len MOT CACH
// CO HE THONG, va R len thi SpO2 xuong. Do la ly do thiet bi luon doc THAP hon
// may kep chu khong bao gio cao hon.
//
// Voi nguong 60 thi mot phan cua so tiep xuc xau van lot qua va cho ra so THAP
// GIA. Nang len 70: cac lan do tot deu co SQI 76-88 nen khong bi chan nham, con
// lan do xau (SQI trung binh 48) thi bi chan gan het.
//
// TRIET LY: tha KHONG HIEN con hon hien mot con so sai. Nguoi dung khong co
// cach nao biet con so nao dang tin neu may cu hien bua.
// TRA VE 60 ngay 12/09/2026 sau khi DO DOI CHUNG.
//
// LICH SU: da nang 60 -> 70 ngay 10/09 voi ly do "chan so thap gia", dua tren
// mot buoi do co SQI dat 76-88. NHUNG khong do lai de kiem chung.
//
// SO DO DUOC khi doi chung (cung nguoi, cung tu the dat tay):
//     Moc chuan 09/09 (nguong 60): SQI trung binh 76, SpO2 ra so 100% so mau
//     Hom nay      (nguong 70): SQI trung binh 59, SpO2 ra so chi 72% so mau
//     Thoi gian SQI >= 70 chi con 6%   <-- nguong 70 chan gan het
//     Nhung R van on dinh y het: do lech chuan 0,005 so voi 0,006
//
// Tuc la chuoi do SpO2 KHONG hong - chi rieng cai nguong qua chat. Bai hoc:
// khong duoc siet nguong dua tren MOT buoi do roi ap dung ma khong do lai.
static const float SQI_MIN_FOR_SPO2   = 60.0f;
static const float SQI_MIN_FOR_FEATURE = 60.0f;  // duoi muc nay khong danh dau vector dac trung


// ---------------------------------------------------------------------------
// 15. SpO2 - DO BAO HOA OXY
//
// NGUYEN LY: mau giau oxy (HbO2) va mau thieu oxy (Hb) hap thu anh sang do
// 660 nm va hong ngoai 940 nm khac nhau. Phan AC cua tin hieu la do MAU DONG
// MACH DAP gay ra; phan DC la do mo, xuong, mau tinh mach (khong dap). Lay ty
// so AC/DC cho tung buoc song se loai bo anh huong cua do day ngon tay, mau da
// va do sang den. Ty so cua hai ty so do:
//     R = (AC_do / DC_do) / (AC_hongngoai / DC_hongngoai)
// chi con phu thuoc vao ty le HbO2/Hb, tuc la vao do bao hoa oxy.
//
// NHO CHUAN HOA TI LE O TANG 0, viec nay tro nen rat don gian: tin hieu da
// chuan hoa CHINH LA (I - DC)/DC, nen bien do cua no CHINH LA AC/DC. Vay:
//     R = bien do cua red_da_chuan_hoa / bien do cua ir_da_chuan_hoa
// Khong con phep chia nao nua, va khong phu thuoc dong dien LED.
//
// TINH THEO TUNG NHIP (khong dung cua so co dinh): voi moi nhip ma bo do dinh
// tim duoc, lay bien do dinh-day. Uu diem so voi RMS tren cua so 6 giay cua ban
// cu: (a) mot nhip hong bi loai rieng le thay vi lam hong ca cua so, (b) ra so
// sau 5 nhip (~4-5 giay) thay vi phai doi du 6 giay.
// ---------------------------------------------------------------------------
// Trung vi bao nhieu nhip. Tang tu 5 len 9 ngay 09/09/2026 sau khi doi chieu
// voi may kep ngon tay: SpO2 lech 3-4% va lech NGAU NHIEN (luc cao luc thap),
// tuc la phuong sai con lon chu khong phai sai so he thong. Trung vi 9 chiu
// duoc toi 4 gia tri hong thay vi 2.
// Khong lam cham so dau tien: ham medianSpo2() tinh tren SO PHAN TU THAT SU CO,
// nen van hien ngay tu nhip hop le dau tien roi on dinh dan khi day.
static const uint8_t SPO2_MEDIAN_COUNT = 9;

// Chi chap nhan R trong khoang nay; ngoai khoang coi la do nhieu.
//
// SUA 09/09/2026 - noi ro de sau nay khong ai sua nham lai:
// Truoc day dat chan duoi 0,40 vi thay R = 0,40 vao cong thuc SpO2 = 110 - 25R
// thi duoc dung 100%. NHUNG hai he so 110 va 25 la SO MUON TAM, chua he hieu
// chinh cho thiet bi nay. Tuc la dang dung mot cong thuc CHUA DUNG de quyet dinh
// so lieu nao hop le - lap luan vong tron.
//
// So R DO DUOC THUC TE tren thiet bi nay (08/09/2026): 0,30 - 0,56, trung binh
// 0,45. Voi chan duoi 0,40 thi mot phan dang ke so nhip bi vut bo, moi nhip bi
// bo la mat them ~0,8 giay - do la ly do SpO2 lau moi hien ra.
//
// Ha chan duoi ve 0,30 de khong phi nhip. Cac gia tri R thap se cho SpO2 > 100%
// va bi kep ve 100 - nhin thay duoc va trung thuc. Bo loc trung vi 9 nhip van
// chiu duoc 4 gia tri hong.
//
// CACH SUA DUNG DAN VE LAU DAI KHONG PHAI LA NOI RONG NGUONG NAY, ma la HIEU
// CHINH lai SPO2_COEFF_A va SPO2_COEFF_B bang so lieu doi chieu voi may kep
// ngon tay. Sau khi hieu chinh xong thi dat lai khoang R cho dung.
static const float SPO2_R_MIN = 0.30f;  // do duoc tren thiet bi nay, TAM THOI
static const float SPO2_R_MAX = 1.30f;  // ~ SpO2 77% theo cong thuc muon tam

// SpO2 = A - B*R.
// !!! DAY LA GIA TRI TAM DE NHIN THAY SO TREN MAN HINH TRONG LUC PHAT TRIEN.
// !!! BAT BUOC hieu chinh lai bang so lieu doi chieu voi may do SpO2 kep ngon
// !!! tay thuong mai truoc khi dua vao bao cao. Xem cot R trong file CSV.
// Cac dang duong hieu chinh da cong bo de nhom so sanh:
//     SpO2 = 110 - 25R                          (dang giao khoa pho bien)
//     SpO2 = 112,9 - 39,4R                      (mot duong thuc nghiem da cong bo)
//     SpO2 = -45,06R^2 + 30,354R + 94,845       (dang bac hai cua Maxim, dung
//                                                trong vi du MAXREFDES117 cho
//                                                chinh dong cam bien MAX3010x)
// ---------------------------------------------------------------------------
// HIEU CHINH MOT DIEM - 09/09/2026
//
// SO LIEU DUNG DE TINH:
//   Nguoi do : nguoi1, ngoi yen, tiep xuc tot (PI = 1,1-2,1%, SQI = 88)
//   Thiet bi : R = 0,395 (trung binh tren 3031 mau, do lech chuan chi 0,019)
//   May kep ngon tay thuong mai doc: 98%
//   => A = 98 + 25 x 0,395 = 107,9
//
// TRUOC KHI SUA: voi A = 110 thi 73% so mau bi KEP o tran 100% - bang chung ro
// rang rang cong thuc muon tu sach khong dung cho thiet bi nay.
//
// !!! DAY CHI LA CHINH DO LECH, KHONG PHAI DUONG CHUAN THAT !!!
//
// Mot diem do chi xac dinh duoc HE SO A (do lech). HE SO B (do doc) van la so
// muon nguyen tu sach. Muon tim B that thi bat buoc phai co so lieu o NHIEU MUC
// SpO2 khac nhau - ma 3 nguoi deu khoe manh thi SpO2 luon 96-100%, khong du
// bien thien de hoi quy.
//
// CACH MO RONG DAI (ghi vao bao cao nhu mot buoc phuong phap):
//   Nin tho 20-30 giay cho SpO2 tut xuong 93-95%. AN TOAN, TU NGUYEN, ngoi ghe
//   co tua, co nguoi ngoi canh, DUNG NGAY khi thay chong mat. Moi nguoi 3-4 lan.
//   Co du lieu o 93-100% roi moi hoi quy duoc ca A lan B.
//
// TRONG BAO CAO NCKH: PHAI ghi ro day la hieu chinh mot diem tren mot nguoi,
// va SpO2 duoc trinh bay nhu CHI SO XU HUONG chu khong phai phep do lam sang.
// Trung thuc ve gioi han la diem cong ve phuong phap, khong phai diem tru.
//
// ---------------------------------------------------------------------------
// HIEU CHINH LAI A - 27/11/2026 (5 nguoi, file "D:\de tai\Khảo sát.xlsx")
//
// So lieu: 5 nguoi ngoi yen truoc van dong, moi nguoi ~2 phut, doc man hinh
// thiet bi va may kep ngon tay moi 5 giay (124 dong). Giu B = 25, chi tinh A:
//   A_moi = A_cu + trung binh (SpO2 may kep - SpO2 thiet bi)
// Chi dung dong trang thai "tot"; bo 1 dong may kep bao 89% (nguoi 1, giay 25).
// Tinh TRUNG BINH THEO TUNG NGUOI truoc (cac dong cach 5 giay gan nhu lap lai).
//   Lech tung nguoi: -0,13 / +1,15 / +1,21 / -0,39 / +0,28  -> TB +0,43
//   => A = 107,9 + 0,43 = 108,3
// Kiem tra cheo bo-tung-nguoi: sai so tren nguoi bi bo ra deu trong +-1%.
// LUU Y: lech 0,43 NHO HON do lech chuan giua nguoi (0,73) va sai so +-2% cua
// may kep -> chua khac 0 ve thong ke. B van CHUA hieu chinh (SpO2 chi 94-99%).
static const float SPO2_COEFF_A = 108.3f;  // 5 nguoi 27/11/2026 (truoc: 107,9 mot diem 09/09)
static const float SPO2_COEFF_B = 25.0f;   // CHUA hieu chinh - van la so muon tu sach

static const float SPO2_CLAMP_MIN = 70.0f;   // % - gioi han duoi hop ly ve sinh ly
static const float SPO2_CLAMP_MAX = 100.0f;  // % - khong the vuot 100%

// Cong chan: chi cap nhat SpO2 khi tin hieu that su tot va tay that su yen.
static const float SPO2_MIN_PI_PERCENT = 0.05f;  // PI qua thap -> tin hieu qua yeu
static const float SPO2_MAX_PI_PERCENT = 3.5f;   // noi tu 3,0 - xem PI_SANITY_MAX_PERCENT

// Khong tinh SpO2 trong khoang nay ke tu luc dat ngon tay. Ly do: mau con dang
// don vao ngon tay nen bien do AC that su dang TANG DAN trong 1-3 giay dau.
// BPM tinh tu doan nay van dung (thoi diem dinh khong bi anh huong) nhung ty le
// bien do giua hai kenh thi chua on dinh. Hai chi so ra o hai thoi diem khac
// nhau - dieu do la DUNG, khong phai loi.
// Do lai 08/09/2026: EMA hai toc do lam muc DC on dinh sau DC_FAST_SAMPLES +
// DC_RAMP_SAMPLES = 100 mau = 2 giay. Cho 3 giay la thua 1 giay.
static const uint32_t SPO2_SETTLE_MS = 2000;  // ms

// --- BAO GIA TRI SpO2 DA CU (them 09/09/2026) ---
//
// LOI DA GAP THUC TE, VA LA LOI NGUY HIEM NHAT PHAT HIEN DUOC:
// Trong bai thu nin tho, may kep ngon tay doi chieu tut xuong 96% trong khi
// thiet bi van hien 98%. Kiem tra lai du lieu thi thay tu giay 61 den 91, gia
// tri R DUNG YEN o 0,4515 - SpO2 KHONG HE duoc cap nhat, vi SQI tut xuong 31-50
// (duoi nguong 60). Man hinh giu nguyen con so cu. Den giay 96 khi tin hieu tot
// tro lai, thiet bi do duoc 96,9% - khop voi may kep.
//
// Nghia la THIET BI DO DUNG, nhung no da IM LANG HIEN MOT CON SO HET HAN suot
// 30 giay - dung luc dang thieu oxy.
//
// Day la kieu hong nguy hiem nhat: HONG THEO HUONG TRAN AN. Dung luc nguoi dung
// bat thuong nhat thi tiep xuc kem di -> cong chan dong -> man hinh hien so cu
// dep de. Cung ho voi loi "nguong an toan thanh code chet" da gap truoc do.
//
// Cach sua: dem thoi gian ke tu lan cap nhat cuoi. Qua nguong thi PHAI bao cho
// nguoi dung biet con so dang xem la cu, va qua lau nua thi khong hien nua.
static const uint32_t SPO2_STALE_MS  = 8000;   // ms - qua muc nay: hien kem dau *
static const uint32_t SPO2_EXPIRE_MS = 20000;  // ms - qua muc nay: khong hien nua


// ---------------------------------------------------------------------------
// 16. GIOI HAN AN TOAN SINH LY
//
// Day la LOP CANH BAO CUOI CUNG, hoan toan doc lap voi moi logic o tren.
// Ham kiem tra la mot HAM THUAN TUY (pure function): khong co bien trang thai,
// khong doc bien toan cuc, khong goi ham nao khac. Nho vay no kiem tra duoc
// bang unit test doc lap va khong the bi mot thay doi o tang SQI hay Kalman
// lam hong.
//
// Sau nay khi them phat hien bat thuong ca nhan hoa (khoang cach Mahalanobis),
// lop do se la mot lop canh bao THU HAI chay song song, KHONG thay the lop nay.
//
// NHAC LAI: dai RR chap nhan o muc 11 (30-200 bpm) RONG HON dai nay, nen nhip
// bat thuong that su VAN di den duoc ham kiem tra. Neu ai do sua RR_MIN_MS
// thanh 400 va RR_MAX_MS thanh 1500 thi ham nay se thanh code chet.
// ---------------------------------------------------------------------------
// Khai bao "constexpr" (thay vi "const") de dung duoc trong static_assert o cuoi file.
static constexpr float SAFE_BPM_MIN  = 40.0f;   // bpm - duoi muc nay la nhip cham bat thuong
static constexpr float SAFE_BPM_MAX  = 150.0f;  // bpm - tren muc nay la nhip nhanh bat thuong
static constexpr float SAFE_SPO2_MIN = 90.0f;   // %   - duoi muc nay la thieu oxy

// Dieu kien phai dung LIEN TUC trong bao lau moi thuc su bao dong. Chong bao
// dong gia do mot phep do sai le te.
static const uint32_t SAFE_HOLD_MS = 5000;  // ms

// --- COI BAO DONG --- (doi phan cung 27/11/2026)
//
// PHAN CUNG HIEN TAI: MODULE COI 3 CHAN (VCC, GND, I/O). Transistor va dien tro
// da co san tren module, nen bo han mach S8050 + R1 + R2 + 1N4148 cu.
//   VCC -> 3V3 cua XIAO   (KHONG cap 5V: xem ghi chu BUZZER_ACTIVE_LOW)
//   GND -> GND
//   I/O -> GPIO2 (nhan D1)
//
// Phan cung cu (16/10 - 27/11/2026): coi TMB12A03 lai qua S8050, R1 1k vao base,
// R2 4k7 keo xuong, diode 1N4148 song song coi.
//
// MUC KEU CUA MODULE PHAI XAC NHAN BANG THU THAT (xem BUZZER_ACTIVE_LOW):
//   module dung transistor PNP (thuong la 9012) -> keu o LOW
//   module dung transistor NPN (thuong la 8050) -> keu o HIGH
//
// HAI HANG SO DUOI DAY MO TA CACH COI DUOC DAU. Doi coi hoac dau lai day thi
// CHI CAN sua hai dong nay, khong phai sua code o cho nao khac.
//
// BUZZER_ACTIVE_LOW = true (doi 27/11/2026 khi lap module coi 3 chan):
//   Thu that: nap code voi gia tri false thi coi KEU LIEN TUC tu luc cap dien
//   -> module keu o LOW (transistor PNP tren module). Nen LOW la muc KEU.
//   VCC module PHAI lay tu 3V3: cap 5V thi muc HIGH 3,3V cua GPIO khong du khoa
//   transistor PNP, coi keu hoai du code ra lenh im.
//   Tu luc cap dien den khi buzzer_begin() chay (vai chuc ms) chan con tha noi,
//   co the nghe mot tieng "tach" ngan - binh thuong.
//   (Gia tri cu false dung cho mach S8050 truoc 27/11/2026.)
//
// BUZZER_NEEDS_TONE = false:
//   Coi CHU DONG - ben trong da co mach dao dong, chi can dien ap mot chieu.
//   Goi tone() o day la thua va con sinh loi:
//       E ledc: ledc_set_duty(725): LEDC is not initialized
//
// --- LICH SU CHAN DOAN, GIU LAI DE KHONG LAP LAI ---
//
// 10/09/2026: ket luan "coi dau nguoc cuc" va "coi thu dong, can tone()".
//   CA HAI DEU SAI. Luc thu, day GND cua coi CHUA CAM: mach khong kin nen coi
//   chi keu li ti qua dien dung ky sinh, moi phep thu deu gay hieu lam.
//
// 12/10 - 16/10/2026: coi cam o D2 thi IM du firmware xac nhan du moi lenh,
//   cam o D1 thi keu 1 giay im 1 giay khong dut. Khong phai GPIO3 hong:
//   phan cung da theo so do moi (coi o GPIO2) trong khi code van tro coi vao
//   GPIO3, con GPIO2 dang bi dung lam nhip nhap nhay den LED.
//
// BAI HOC: truoc khi chan doan phan mem, kiem tra (1) MACH DA KIN CHUA va
// (2) SO DO MACH va CODE co dang noi ve CUNG MOT CHAN khong.
static const bool BUZZER_ACTIVE_LOW = true;   // LOW = keu, HIGH = im (module coi 3 chan)
static const bool BUZZER_NEEDS_TONE = false;  // coi chu dong, khong can xung vuong

// Chi dung khi BUZZER_NEEDS_TONE = true (coi thu dong).
static const uint16_t BUZZER_FREQ_HZ = 2700;

// Nhip keu ngat quang khi bao dong: keu 0,25 giay roi im 0,35 giay.
// Keu ngat quang de nhan biet hon keu lien tuc, va do ton dien hon.
static const uint16_t BUZZER_ON_MS  = 250;
static const uint16_t BUZZER_OFF_MS = 350;

// Thoi gian keu khi thu bang lenh 'b' tren Serial.
static const uint16_t BUZZER_TEST_MS = 600;


// ---------------------------------------------------------------------------
// 17. VECTOR DAC TRUNG (chuan bi cho phan Mahalanobis o giai doan sau)
// ---------------------------------------------------------------------------
static const uint32_t FEATURE_INTERVAL_MS = 1000;  // ms - xuat 1 vector moi giay

// So khoang RR toi thieu de coi cua so la du tin cay.
//
// LOI DA GAP THUC TE (do duoc 08/09/2026): truoc day dat bang 8, TRONG KHI
// RR_HISTORY_MAX chi bang 7. So khoang RR giu duoc KHONG BAO GIO vuot qua 7,
// nen dieu kien nay khong bao gio dung -> co trustworthy luon bang false ->
// giai doan Mahalanobis sau nay se KHONG CO MOT DONG DU LIEU HUAN LUYEN NAO.
// Do dung mot lop loi voi cai bay o muc 16 (dai loc RR trung dai an toan):
// mot dieu kien khong bao gio thoa man duoc, va no im lang chu khong bao loi.
// Xem static_assert o cuoi file - da them de trinh bien dich tu bat loai loi nay.
static const uint8_t FEATURE_MIN_RR = 6;  // phai <= RR_HISTORY_MAX


// ---------------------------------------------------------------------------
// 18. MAN HINH OLED SSD1306
// ---------------------------------------------------------------------------
static const uint8_t  OLED_WIDTH  = 128;  // pixel
static const uint8_t  OLED_HEIGHT = 64;   // pixel
// Ve lai 5 lan mot giay. Khong nhanh hon vi moi lan ve toan man phai day 1024
// byte qua bus I2C, mat ~23 ms - do la thao tac ton thoi gian nhat trong ca
// chuong trinh, gap nhieu lan toan bo phan tinh toan cong lai.
static const uint32_t DISPLAY_INTERVAL_MS = 200;  // ms

// --- TAT MAN HINH KHI RANH (them 16/10/2026) - TIET KIEM DIEN ---
//
// Khong co ngon tay lien tuc bay lau thi TAT HAN man hinh bang lenh
// SSD1306_DISPLAYOFF. Lenh do tat ca tam hien thi lan mach bom dien ap ben
// trong, dua man hinh ve muc vai chuc microampe.
//
// Dat 10 giay chu khong phai 1-2 giay: do xong thuong nhac tay ra roi dat lai
// ngay de do lan nua. Tat qua som thi man hinh chop tat lien tuc, vua kho chiu
// vua khong tiet kiem them bao nhieu.
//
// LUU Y VE DO LON TIET KIEM: viec nay cat dong cua RIENG tam man hinh. CPU van
// quay vong lap nhu cu nen dong cua chip KHONG giam - muon giam phai ha xung
// nhip hoac cho ngu, la viec khac. Dung ky vong pin trau len gap doi.
//
// Loi phu khong lien quan den dien: man hinh OLED bi luu anh neu hien mot dong
// chu tinh suot nhieu gio. Tat di la bao ve phan cung.
static const uint32_t DISPLAY_SLEEP_AFTER_MS = 10000;  // ms


// ---------------------------------------------------------------------------
// 19. SERIAL / LOGGER
// ---------------------------------------------------------------------------
// Phai KHOP voi monitor_speed trong platformio.ini, neu khong Serial Monitor
// se hien ra chu rac.
static const uint32_t SERIAL_BAUD = 115200;  // bit/giay

// Bo dem cho tin hieu da loc, dung de tim dinh/day khi tinh SpO2 va de ve song
// len man hinh. 128 mau = 2,56 giay o 50 Hz - du trum mot chu ky nhip ke ca o
// nhip cham nhat (30 bpm = 2 giay).
static const uint16_t WAVE_BUFFER_SAMPLES = 128;


// ===========================================================================
// 20. KIEM TRA LUC BIEN DICH (static_assert)
//
// "static_assert" la mot cau lenh yeu cau trinh bien dich kiem tra mot dieu
// kien NGAY LUC BIEN DICH. Neu dieu kien sai thi bao loi va dung lai, khong tao
// ra file nap. Khong ton mot byte nao trong chuong trinh chay.
//
// TAI SAO PHAI CO PHAN NAY: trong qua trinh lam de tai da gap HAI LAN cung mot
// loai loi - mot dieu kien duoc viet ra nhung KHONG BAO GIO co the dung, va no
// im lang chu khong bao gi ca:
//   Lan 1: dai loc RR trung voi dai an toan -> ham canh bao thanh code chet
//   Lan 2: FEATURE_MIN_RR = 8 nhung RR_HISTORY_MAX = 7 -> co "du tin cay" luon
//          bang false -> phan Mahalanobis se khong co du lieu huan luyen
// Loai loi nay rat kho phat hien vi chuong trinh van chay binh thuong, chi la
// mot tinh nang lang le khong hoat dong. Cac dong duoi day bat chung ngay tu
// luc bien dich.
// ===========================================================================

// --- Dai loc RR phai RONG HON dai an toan sinh ly ---
// Neu khong, nhip bat thuong bi loai ngay o tang loc RR va khong bao gio den
// duoc ham kiem tra an toan.
static_assert(60000.0f / (float)RR_MIN_MS > SAFE_BPM_MAX,
  "RR_MIN_MS qua lon: nhip nhanh bat thuong se bi loc RR loai bo truoc khi den "
  "ham canh bao an toan. Phai giam RR_MIN_MS xuong.");

static_assert(60000.0f / (float)RR_MAX_MS < SAFE_BPM_MIN,
  "RR_MAX_MS qua nho: nhip cham bat thuong se bi loc RR loai bo truoc khi den "
  "ham canh bao an toan. Phai tang RR_MAX_MS len.");

// --- So RR yeu cau khong duoc vuot qua so RR luu tru duoc ---
static_assert(FEATURE_MIN_RR <= RR_HISTORY_MAX,
  "FEATURE_MIN_RR lon hon RR_HISTORY_MAX: co trustworthy se khong bao gio bang "
  "true, va giai doan Mahalanobis se khong co du lieu huan luyen nao.");

static_assert(CONF_HIGH_MIN_RR <= RR_HISTORY_MAX,
  "CONF_HIGH_MIN_RR lon hon RR_HISTORY_MAX: muc tin cay khong bao gio len 3 vach.");

// --- Trong so cua SQI phai cong lai bang 1,0 ---
static_assert(SQI_WEIGHT_SKEW + SQI_WEIGHT_PI + SQI_WEIGHT_REG > 0.999f &&
              SQI_WEIGHT_SKEW + SQI_WEIGHT_PI + SQI_WEIGHT_REG < 1.001f,
  "Ba trong so cua SQI phai cong lai bang 1,0, neu khong thang do 0-100 se sai.");

// --- Bo dem song phai la luy thua cua 2 (vi code dung phep va bit thay chia du) ---
static_assert((WAVE_BUFFER_SAMPLES & (WAVE_BUFFER_SAMPLES - 1)) == 0,
  "WAVE_BUFFER_SAMPLES phai la luy thua cua 2 (128, 256...).");

// --- Nguong vao phai cao hon nguong ra (co tre / hysteresis) ---
static_assert(FINGER_THRESHOLD > FINGER_THRESHOLD_LOW,
  "Nguong phat hien ngon tay phai cao hon nguong mat ngon tay.");

// --- Muc DC muc tieu phai nam trong khoang khong bao hoa ---
static_assert(AGC_DC_TARGET > AGC_SAT_LOW && AGC_DC_TARGET < AGC_SAT_HIGH,
  "AGC_DC_TARGET phai nam giua AGC_SAT_LOW va AGC_SAT_HIGH.");

// --- Nguong danh gia tiep xuc: do tre phai dung chieu ---
// Viet nguoc (vao TOT de hon ra TOT) thi chu tren man hinh nhay qua lai moi 0,5
// giay. Dat nguong vao TOT ngoai tam dat duoc thi man hinh KHONG BAO GIO bao
// TOT - dung ho loi "dieu kien khong bao gio dung" ghi o dau muc nay.
static_assert(CONTACT_CV_ENTER_GOOD < CONTACT_CV_LEAVE_GOOD,
  "CONTACT_CV_ENTER_GOOD phai nho hon CONTACT_CV_LEAVE_GOOD (do tre).");
static_assert(CONTACT_SQI_ENTER_GOOD > CONTACT_SQI_LEAVE_GOOD,
  "CONTACT_SQI_ENTER_GOOD phai lon hon CONTACT_SQI_LEAVE_GOOD (do tre).");
static_assert(CONTACT_CV_ENTER_GOOD > 0.0f && CONTACT_SQI_ENTER_GOOD <= 100.0f,
  "Nguong vao TOT khong the dat duoc: man hinh se khong bao gio bao TOT.");
static_assert(CONTACT_PI_HISTORY >= 3,
  "CONTACT_PI_HISTORY qua nho: do lech chuan tren 1-2 gia tri khong co nghia.");

#endif  // CONFIG_H
