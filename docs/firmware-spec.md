# Đặc tả firmware — bản gốc duy nhất

> **File này là nguồn mô tả duy nhất của firmware.** Báo cáo, slide, `CLAUDE.md` và mọi tài liệu khác viết **theo file này**, không tự mô tả lại thuật toán hay chép hằng số từ trí nhớ.
>
> - Nội dung lấy thẳng từ code (`include/config.h`, `src/*.cpp`), không lấy từ báo cáo hay tài liệu tham khảo.
> - **Code đổi → sửa file này trong cùng lần sửa.** Sau đó mới sửa báo cáo.
> - Mỗi lần `pio run`, script [`cong_cu/kiem_tra_spec.py`](../cong_cu/kiem_tra_spec.py) tự so mọi hằng số trong các bảng dưới đây với code và in **CẢNH BÁO** nếu lệch hoặc thiếu. Chạy tay: `python cong_cu/kiem_tra_spec.py`.
> - Quy ước bảng hằng số: cột 1 là tên hằng số trong code (trong dấu `` ` ``), cột 2 là giá trị **viết y như code** (dấu chấm thập phân). Script chỉ đọc hai cột này; các cột sau là giải thích.
>
> Đồng bộ lần cuối: 27/11/2026, firmware sau khi đổi module còi và hiệu chỉnh A = 108,3.

---

## 1. Phần cứng và chân kết nối

| Hằng số | Giá trị | Đơn vị | Ý nghĩa |
|---|---|---|---|
| `PIN_I2C_SDA` | 5 | GPIO | SDA, nhãn D4 |
| `PIN_I2C_SCL` | 6 | GPIO | SCL, nhãn D5 |
| `PIN_BUZZER` | 2 | GPIO | Chân I/O của module còi 3 chân, nhãn D1 |
| `PIN_MOTOR` | 4 | GPIO | Mô-tơ rung. **Phần cứng đã bỏ**, code vẫn điều khiển chân này (vô hại khi không nối gì) |
| `ADDR_MAX30102` | 0x57 | I2C | Cảm biến PPG |
| `ADDR_MPU6050` | 0x68 | I2C | Gia tốc kế (AD0 → GND) |
| `ADDR_OLED` | 0x3C | I2C | SSD1306 128×64 |
| `I2C_CLOCK_HZ` | 400000 | Hz | Bus I2C dùng chung, Fast mode |

Module còi: VCC → **3V3** (cấp 5V thì không tắt được), GND → GND, I/O → GPIO2. Kêu ở mức **LOW**.

| Hằng số | Giá trị | Đơn vị | Ý nghĩa |
|---|---|---|---|
| `BUZZER_ACTIVE_LOW` | true | — | LOW = kêu, HIGH = im |
| `BUZZER_NEEDS_TONE` | false | — | Còi chủ động, chỉ cần mức điện áp |
| `BUZZER_FREQ_HZ` | 2700 | Hz | Chỉ dùng nếu đổi sang còi thụ động |

## 2. Lấy mẫu

- Cảm biến chạy nội bộ 200 Hz, gộp trung bình 4 mẫu trên chip → **50 Hz danh định**. Phép gộp này đồng thời là bộ lọc chống chồng phổ. Nhiễu điện lưới 50 Hz rơi đúng tần số lấy mẫu nên gập về DC và bị tầng 0/1 loại, không cần notch.
- Lúc khởi động đo **f_s thực** trong 3 s (xóa FIFO trước, tính theo khoảng mẫu đầu → mẫu cuối). Mọi hệ số lọc và mọi phép đổi mẫu ↔ thời gian dùng **f_s đo được**, không dùng 50. Đo được 49,84 Hz (13/09/2026). Sai 1 % ở f_s ≈ sai 0,7 bpm.
- Vòng lặp dùng `micros()`, chu kỳ 20 ms; mỗi lần đọc **lấy hết FIFO** (màn hình chiếm bus ~23 ms nên mẫu dồn thành cụm). Thời điểm nhịp = chỉ số mẫu ÷ f_s, **không dùng `millis()`**.

| Hằng số | Giá trị | Đơn vị | Ý nghĩa |
|---|---|---|---|
| `SAMPLE_RATE_HZ` | 50 | Hz | f_s danh định |
| `SAMPLE_PERIOD_US` | 20000 | µs | Chu kỳ vòng lấy mẫu |
| `SAMPLE_RESYNC_LATE` | 5 | mẫu | Trễ quá mức này thì đặt lại mốc |
| `FS_MEASURE_MS` | 3000 | ms | Thời gian đo f_s lúc khởi động |
| `FS_MIN_VALID` | 20.0 | Hz | f_s đo ngoài [min, max] → dùng danh định |
| `FS_MAX_VALID` | 200.0 | Hz | |
| `FS_FIRST_SAMPLE_TIMEOUT_MS` | 500 | ms | Chờ mẫu đầu tiên khi đo f_s |
| `MAX_SAMPLE_RATE_HZ` | 200 | Hz | Tốc độ nội bộ MAX30102 |
| `MAX_SAMPLE_AVERAGE` | 4 | mẫu | Gộp trung bình trên chip |
| `MAX_LED_MODE` | 2 | — | Bật cả LED đỏ và hồng ngoại |
| `MAX_PULSE_WIDTH` | 411 | µs | Độ rộng xung LED, ADC 18 bit |
| `MAX_ADC_RANGE` | 16384 | nA | Tầm ADC rộng nhất |

## 3. Máy trạng thái (`main.cpp`)

| Trạng thái | Việc làm | Chuyển khi |
|---|---|---|
| **S0 Khởi động** | Serial 115200, `buzzer_begin()` (đặt còi về mức im), quét I2C, cấu hình cảm biến, đo f_s, khởi tạo module theo f_s. Cảm biến lỗi thì in cảnh báo và chạy tiếp | → S1 |
| **S1 Chờ ngón tay** | Không lọc. Xóa mọi giá trị hiển thị, tắt cảnh báo (`alarming = false`). Chỉ `motion_update()` chạy. AGC đóng băng độ sáng, sau 3 s vắng tay mới về mức khởi tạo | IR thô > `FINGER_THRESHOLD` → S2 |
| **S2 Chờ ổn định** | Khi vào: chốt DC, `resetPipeline()` (gồm `safety_reset()`), nạp trạng thái xác lập bộ lọc. Kalman giữ giá trị cũ (P = `KALMAN_P_REACQUIRE`) chỉ khi đặt lại tay trong `REACQUIRE_WINDOW_MS` **và** lần trước đạt 3 vạch, ngược lại reset. Lọc và nạp đệm SpO₂ nhưng **chưa dò nhịp, chưa tính SQI** | Hết `BEAT_SETTLE_SAMPLES` → `beat_reset()` + `sqi_reset()` → S3 |
| **S3 Đang đo** | Chạy chuỗi mục 4 mỗi mẫu | — |
| S2/S3 → S1 | | IR thô < `FINGER_THRESHOLD_LOW` liên tục `FINGER_LOST_DEBOUNCE_SAMPLES` mẫu |

Ngoài nhịp 50 Hz, mỗi vòng `loop()`: `sensors_updateAGC()`, `logger_poll()` (lệnh Serial), `display_update()` (5 lần/s), `updateAlarmOutputs()`; mỗi 1 s in một dòng trạng thái (trừ khi đang phát CSV).

## 4. Thứ tự xử lý mỗi mẫu trong S3

1. Tầng 0 (trong `sensors_read()`): DC, chuẩn hóa, đổi dấu
2. Tầng 1: lọc thông dải cả hai kênh
3. Cổng chuyển động: `beat_setRRAccept(motion_isStill())`
4. Tầng 2–5: `beat_update()` → SSF² → ngưỡng → nội suy → RR → BPM thô
5. `spo2_pushSample()`; nếu có nhịp mới thì `spo2_onBeat()`
6. `sqi_update()`
7. Tầng 6: `kalman_update()` **chỉ khi** vừa có nhịp **và** RR được nhận **và** BPM thô > 0
8. `spo2_update()` (cổng điều kiện mục 11)
9. Gom kết quả, đếm tuổi SpO₂ (quá `SPO2_EXPIRE_MS` → gán 0)
10. `safety_update()` với BPM Kalman và SpO₂ đã đếm tuổi
11. `logger_writeSample()`

## 5. Tầng 0 — tự chỉnh độ sáng, DC, chuẩn hóa (`sensors.cpp`)

**Phát hiện ngón tay** có trễ: vào khi IR thô > 3000, ra khi < 1800 liên tục 0,3 s. Vào thì nhận ngay, ra mới chờ.

**DC:** lúc đặt tay gán thẳng DC = giá trị thô (snap), sau đó EMA hai tốc độ: α = 0,90 trong 50 mẫu đầu, nội suy tuyến tính lên 0,99 trong 50 mẫu tiếp, rồi giữ 0,99.

**Chuẩn hóa:** `x = PPG_SIGNAL_SIGN · (I − DC) / DC` cho cả hai kênh. Biên độ của x chính là AC/DC. Đổi dấu vì cảm biến phản xạ cho sóng chúc xuống (skewness đo được −2,443 trước, +2,163 sau khi đổi dấu); nhân cùng một số cho hai kênh nên R của SpO₂ không đổi.

**AGC** (chỉ chạy khi có ngón tay):
1. Bão hòa (IR hoặc đỏ ≥ 258000): giảm độ sáng ngay ×0,75, co giãn DC theo cùng tỉ lệ.
2. Nhảy một bước: tại mẫu 25, 50, 75 sau khi đặt tay (tối đa 3 lần), `độ_sáng_mới = độ_sáng × 120000 / DC_IR`, co giãn DC theo tỉ lệ để tín hiệu liền mạch.
3. Tinh chỉnh: mỗi 300 ms, DC < 20000 thì +5, DC > 200000 thì −5.
4. Mất tay: giữ nguyên độ sáng; vắng tay 3 s mới về 30.

| Hằng số | Giá trị | Đơn vị | Ý nghĩa |
|---|---|---|---|
| `FINGER_THRESHOLD` | 3000 | đếm ADC | Có ngón tay khi IR thô vượt |
| `FINGER_THRESHOLD_LOW` | 1800 | đếm ADC | Mất ngón tay khi IR thô dưới |
| `FINGER_LOST_DEBOUNCE_SAMPLES` | 15 | mẫu | 0,3 s liên tục mới coi là mất |
| `PPG_SIGNAL_SIGN` | -1.0 | — | Lật cực tính sóng |
| `DC_ALPHA` | 0.99 | — | EMA chậm (~2 s) |
| `DC_ALPHA_FAST` | 0.90 | — | EMA nhanh lúc mới đặt tay |
| `DC_FAST_SAMPLES` | 50 | mẫu | Thời gian chạy α nhanh |
| `DC_RAMP_SAMPLES` | 50 | mẫu | Thời gian chuyển α nhanh → chậm |
| `DC_MIN_VALID` | 1.0 | đếm ADC | Chặn chia cho 0 |
| `AGC_BRIGHTNESS_INIT` | 30 | 0–255 | Độ sáng khởi tạo |
| `AGC_STEP` | 5 | 0–255 | Bước tinh chỉnh |
| `AGC_INTERVAL_MS` | 300 | ms | Chu kỳ tinh chỉnh |
| `AGC_SAT_LOW` | 20000 | đếm ADC | Dưới mức này thì tăng sáng |
| `AGC_SAT_HIGH` | 200000 | đếm ADC | Trên mức này thì giảm sáng |
| `AGC_DC_TARGET` | 120000 | đếm ADC | Mức DC IR đích của bước nhảy |
| `AGC_BRIGHTNESS_MIN` | 5 | 0–255 | |
| `AGC_BRIGHTNESS_MAX` | 255 | 0–255 | |
| `ADC_SATURATION_LEVEL` | 258000 | đếm ADC | Coi là bão hòa (trần 2¹⁸−1 = 262143) |
| `AGC_SATURATION_BACKOFF` | 0.75 | — | Hệ số giảm sáng khi bão hòa |
| `AGC_JUMP_AFTER_SAMPLES` | 25 | mẫu | Khoảng cách giữa các bước nhảy |
| `AGC_MAX_JUMPS` | 3 | lần | Số bước nhảy tối đa mỗi lần đặt tay |
| `AGC_IDLE_RESET_MS` | 3000 | ms | Vắng tay bao lâu thì trả độ sáng về khởi tạo |

## 6. Tầng 1 — lọc thông dải (`filters.cpp`)

Một khâu **thông cao** Butterworth bậc 2 (f_c = 0,5 Hz) nối tiếp một khâu **thông thấp** Butterworth bậc 2 (f_c = 8 Hz), mỗi khâu là một biquad Direct Form II Transposed, `float` 32 bit. Hệ số tính **lúc chạy** theo f_s thực bằng công thức RBJ Audio EQ Cookbook. Thứ tự bắt buộc: thông cao trước. Khi đặt tay, trạng thái nội được nạp theo giá trị xác lập của mẫu đầu (thông cao nạp x₀, thông thấp nạp 0). Nguồn: Liang và cộng sự 2018 (chọn dải); Gustafsson 1996 (nạp trạng thái đầu).

| Hằng số | Giá trị | Đơn vị | Ý nghĩa |
|---|---|---|---|
| `BUTTER2_Q` | 0.70710678 | — | Q của Butterworth bậc 2 |
| `BANDPASS_HPF_FC_HZ` | 0.5 | Hz | Cắt dưới (≈ 30 bpm; tại 40 bpm chỉ suy giảm −0,4 dB) |
| `BANDPASS_LPF_FC_HZ` | 8.0 | Hz | Cắt trên |

## 7. Tầng 2 — Slope Sum Function (`beat.cpp`)

`z[i] = Σ max(0, x[k] − x[k−1])` trên cửa sổ 7 mẫu gần nhất (tổng chạy), rồi **bình phương**: `y = z²`. Chỉ cộng sườn lên nên khấc dicrotic bị nén. Thiếu phép bình phương thì sót ~40 % nhịp (đo 08/09/2026). Nguồn: Zong và cộng sự 2003 (SSF); phép bình phương theo Elgendi 2013.

| Hằng số | Giá trị | Đơn vị | Ý nghĩa |
|---|---|---|---|
| `SSF_WINDOW_SAMPLES` | 7 | mẫu | 140 ms (Zong gốc 128 ms) |

## 8. Tầng 3 — ngưỡng thích nghi hai trung bình trượt (`beat.cpp`)

- `MA_peak` = trung bình trượt 6 mẫu của y; `MA_beat` = trung bình trượt 33 mẫu của y; cả hai chia cho **số phần tử thật có**.
- `mean` = EMA của y với hệ số 0,99 (hằng số cục bộ, xem mục 17).
- **Ngưỡng** = `MA_beat + β · mean`, β = 0,02.
- Khối quan tâm: đoạn liên tục `MA_peak > ngưỡng`. Khi khối kết thúc, nhận là nhịp nếu đủ cả: rộng ≥ 4 mẫu; cách nhịp trước ≥ thời gian trơ (300 ms đổi ra mẫu theo f_s); `MA_beat` đã đủ 33 mẫu; đỉnh y > 0. Đỉnh thô = mẫu có y lớn nhất trong khối.

Nguồn: khung TERMA của Elgendi và cộng sự 2013 (W1 = 111 ms, W2 = 667 ms, β = 2 %), rút gọn.

| Hằng số | Giá trị | Đơn vị | Ý nghĩa |
|---|---|---|---|
| `BEAT_MA_PEAK_SAMPLES` | 6 | mẫu | W1 ≈ 120 ms |
| `BEAT_MA_BEAT_SAMPLES` | 33 | mẫu | W2 ≈ 660 ms |
| `BEAT_THRESHOLD_BETA` | 0.02 | — | Hệ số dự trữ nhân với `mean` |
| `BEAT_MIN_BLOCK_SAMPLES` | 4 | mẫu | Khối hẹp hơn là gai nhiễu |
| `BEAT_REFRACTORY_MS` | 300 | ms | Thời gian trơ (chặn > 200 bpm) |
| `BEAT_SETTLE_SAMPLES` | 100 | mẫu | Thời gian S2, chưa dò nhịp |

## 9. Tầng 4 — nội suy parabol (`beat.cpp`)

Trên ba giá trị y quanh đỉnh thô: `d = 0,5 (y₀ − y₂) / (y₀ − 2y₁ + y₂)`, kẹp [−0,5; 0,5]; mẫu số ≈ 0 thì d = 0. Thời điểm nhịp = chỉ số mẫu + d. Nội suy trên **SSF²**, không phải trên sóng PPG. Không có hằng số điều chỉnh.

## 10. Tầng 5 — khoảng RR, BPM thô, mức tin cậy (`beat.cpp`)

- RR = (thời điểm nhịp − thời điểm nhịp trước) × 1000 / f_s. Nhịp đầu tiên chỉ ghi mốc.
- **Cổng chuyển động:** nếu tay không yên (`motion_isStill()` sai, tức rms ≥ `MOTION_STILL_G` = 0,020 g) thì vẫn ghi mốc nhịp nhưng **không** ghi RR.
- Lớp sinh lý: loại RR ngoài [300; 2000] ms. Lớp thống kê (từ RR thứ 2): loại nếu |RR − trung vị| > 30 % trung vị. Bị loại 4 lần liên tiếp → xóa lịch sử, BPM thô = 0.
- BPM thô = 60000 / trung vị các RR đang giữ (tối đa 9), chỉ khi có ≥ 2 RR.
- Kèm theo (để ghi CSV): CV của RR, RMSSD, SDNN.

| Hằng số | Giá trị | Đơn vị | Ý nghĩa |
|---|---|---|---|
| `RR_MIN_MS` | 300 | ms | = 200 bpm |
| `RR_MAX_MS` | 2000 | ms | = 30 bpm |
| `RR_HISTORY_MAX` | 9 | khoảng | Số RR giữ để lấy trung vị (~7 s) |
| `RR_REJECT_FRACTION` | 0.30 | — | Lệch tối đa so với trung vị |
| `RR_REJECT_MIN_COUNT` | 1 | khoảng | Áp dụng lớp thống kê từ khi có bấy nhiêu RR |
| `RR_REJECT_STREAK_MAX` | 4 | lần | Loại liên tiếp bấy nhiêu lần thì xóa lịch sử |

**Mức tin cậy** (`beat_confidence()`): 0 vạch nếu < 2 RR hoặc BPM thô = 0; 3 vạch nếu ≥ 4 RR **và** SQI ≥ 60; 2 vạch nếu ≥ 3 RR; còn lại 1 vạch.

| Hằng số | Giá trị | Đơn vị | Ý nghĩa |
|---|---|---|---|
| `CONF_NONE` | 0 | — | Chưa có số |
| `CONF_LOW` | 1 | — | 1 vạch |
| `CONF_MEDIUM` | 2 | — | 2 vạch |
| `CONF_HIGH` | 3 | — | 3 vạch |
| `CONF_LOW_MIN_RR` | 2 | khoảng | RR tối thiểu để có BPM |
| `CONF_MEDIUM_MIN_RR` | 3 | khoảng | |
| `CONF_HIGH_MIN_RR` | 4 | khoảng | |
| `CONF_HIGH_MIN_SQI` | 60.0 | 0–100 | |

## 11. Tầng 6 — Kalman 1 chiều trên BPM (`kalman.cpp`)

Mô hình bước ngẫu nhiên, trạng thái x = BPM.
- Phép đo đầu tiên: chỉ nhận nếu SQI ≥ 50; lấy thẳng x = z, P = P₀.
- Dự đoán: P = min(P + Q, P₀).
- SQI < 25: chỉ dự đoán, không cập nhật.
- `R = R_MIN + R_SPAN · (1 − s/100)²`, với s = SQI kẹp [10; 100].
- Cập nhật: K = P/(P+R); x += K(z − x); P = (1 − K)P.

Nguồn: ý tưởng R điều chỉnh theo SQI của Li, Mark & Clifford 2008.

| Hằng số | Giá trị | Đơn vị | Ý nghĩa |
|---|---|---|---|
| `KALMAN_Q` | 1.0 | bpm² | Nhiễu quá trình |
| `KALMAN_R_MIN` | 1.0 | bpm² | R khi SQI = 100 |
| `KALMAN_R_SPAN` | 60.0 | bpm² | |
| `KALMAN_SQI_FLOOR` | 10.0 | 0–100 | SQI tối thiểu khi tính R |
| `KALMAN_P0` | 400.0 | bpm² | Phương sai ban đầu, cũng là trần của P |
| `KALMAN_P_REACQUIRE` | 100.0 | bpm² | P khi đặt lại tay trong cửa sổ |
| `REACQUIRE_WINDOW_MS` | 10000 | ms | Cửa sổ đặt lại tay |
| `KALMAN_FREEZE_SQI` | 25.0 | 0–100 | Dưới mức này ngừng cập nhật |
| `KALMAN_MIN_SQI_INIT` | 50.0 | 0–100 | SQI tối thiểu cho phép đo đầu tiên |

## 12. Nhánh A — chuyển động (`motion.cpp`)

`rms` = **độ lệch chuẩn** của độ lớn vector gia tốc trên cửa sổ 2 s (trừ trung bình nên bỏ được trọng lực). Hai đầu ra:
- `motion_isStill()` = rms < 0,020 g. Dùng cho **cổng RR** (mục 10), **cổng SpO₂** (mục 14) và dòng "GIU YEN TAY".
- `motion_getGate()` ∈ [0; 1]: 1 khi rms ≤ 0,020 g, 0 khi rms ≥ 0,060 g, tuyến tính ở giữa. **Chỉ** dùng để nhân vào SQI.

Gia tốc **không bao giờ** bị trừ vào tín hiệu PPG.

| Hằng số | Giá trị | Đơn vị | Ý nghĩa |
|---|---|---|---|
| `MOTION_STILL_G` | 0.020 | g | Dưới mức này là yên |
| `MOTION_BLOCK_G` | 0.060 | g | Trên mức này cổng SQI = 0 |
| `MOTION_WINDOW_SAMPLES` | 100 | mẫu | Cửa sổ 2 s |
| `MPU_ACCEL_RANGE_REG` | 0x08 | — | Tầm ±4 g |
| `MPU_ACCEL_LSB_PER_G` | 8192.0 | LSB/g | |
| `MPU_DLPF_CFG` | 0x04 | — | Lọc thông thấp trên chip ~21 Hz |
| `MPU_SMPLRT_DIV` | 19 | — | 1000/(1+19) = 50 Hz |

## 13. Nhánh B — SQI, chỉ báo tiếp xúc, ngưỡng hiển thị (`sqi.cpp`, `display.cpp`)

**SQI** tính trên tín hiệu IR đã lọc, cửa sổ trượt 75 mẫu, tính lại mỗi 25 mẫu, bắt đầu khi có ≥ 50 mẫu.
1. PI = (max − min) × 100 %. Nếu PI > 3,5 % → cửa sổ hỏng, SQI thô = 0.
2. Điểm tưới máu = kẹp(PI / 0,30, 0, 1) × 100.
3. Điểm độ lệch = kẹp(skewness / 1,5, 0, 1) × 100.
4. Điểm đều nhịp = kẹp(1 − CV_RR / 0,15, 0, 1) × 100; nếu < 3 RR thì 50.
5. SQI thô = (0,40·độ lệch + 0,30·tưới máu + 0,30·đều nhịp) × `motion_getGate()`.
6. Lên thì lấy ngay; xuống thì `SQI = 0,60·cũ + 0,40·mới`.

Nguồn: Elgendi 2016 (skewness là chỉ số tốt nhất).

| Hằng số | Giá trị | Đơn vị | Ý nghĩa |
|---|---|---|---|
| `SQI_WINDOW_SAMPLES` | 75 | mẫu | Cửa sổ 1,5 s |
| `SQI_UPDATE_EVERY` | 25 | mẫu | Tính lại mỗi 0,5 s |
| `SQI_MIN_SAMPLES` | 50 | mẫu | Số mẫu tối thiểu cho lần tính đầu |
| `SQI_SKEW_REF` | 1.5 | — | Skewness đạt 100 điểm |
| `SQI_WEIGHT_SKEW` | 0.40 | — | |
| `SQI_PI_REF_PERCENT` | 0.30 | % | PI đạt 100 điểm |
| `SQI_WEIGHT_PI` | 0.30 | — | |
| `SQI_RR_CV_REF` | 0.15 | — | CV RR cho 0 điểm |
| `SQI_WEIGHT_REG` | 0.30 | — | |
| `SQI_REG_NEUTRAL_SCORE` | 50.0 | điểm | Khi chưa đủ 3 RR |
| `PI_SANITY_MAX_PERCENT` | 3.5 | % | PI vượt mức này → cửa sổ hỏng |
| `SQI_FALL_ALPHA` | 0.60 | — | Hệ số giữ giá trị cũ khi SQI giảm |

**Ngưỡng công bố theo SQI:**

| Khoảng SQI | Công bố |
|---|---|
| ≥ 60 | BPM và SpO₂ cập nhật; có thể lên 3 vạch |
| 35 – 60 | Chỉ BPM; SpO₂ giữ giá trị cũ và bị đếm tuổi |
| 25 – 35 | Trễ: đang hiện thì vẫn hiện, đang ẩn thì vẫn ẩn |
| < 25 | Màn hình "--"; Kalman chỉ dự đoán |

| Hằng số | Giá trị | Đơn vị | Ý nghĩa |
|---|---|---|---|
| `SQI_MIN_TO_SHOW` | 35.0 | 0–100 | Vượt lên thì bắt đầu hiện số |
| `SQI_HIDE_BELOW` | 25.0 | 0–100 | Tụt dưới thì về "--" |
| `SQI_MIN_FOR_SPO2` | 60.0 | 0–100 | Điều kiện cập nhật SpO₂ |
| `SQI_MIN_FOR_FEATURE` | 60.0 | 0–100 | Điều kiện cờ `trust` trong CSV |

**Chỉ báo tiếp xúc** (mỗi 0,5 s): PI < 0,40 → `EP CHAT HON`; chưa đủ 10 lần cập nhật → `DANG KIEM TRA`; CV của 10 giá trị PI gần nhất (5 s) và SQI qua hai cổng có trễ (vào TỐT khi CV ≤ 0,10 **và** SQI ≥ 50; ra khi CV > 0,15 **hoặc** SQI < 40) → `TOT`, ngược lại `CHUA ON DINH`. Cửa sổ PI hỏng vẫn đưa PI thật vào lịch sử để CV vọt lên.

| Hằng số | Giá trị | Đơn vị | Ý nghĩa |
|---|---|---|---|
| `PI_CONTACT_POOR` | 0.40 | % | Dưới mức này: "EP CHAT HON" |
| `CONTACT_PI_HISTORY` | 10 | lần | 5 s lịch sử PI |
| `CONTACT_CV_ENTER_GOOD` | 0.10 | — | |
| `CONTACT_CV_LEAVE_GOOD` | 0.15 | — | |
| `CONTACT_SQI_ENTER_GOOD` | 50.0 | 0–100 | |
| `CONTACT_SQI_LEAVE_GOOD` | 40.0 | 0–100 | |
| `CONTACT_CHECKING` | 0 | — | Mã trạng thái (cột CSV `contact`) |
| `CONTACT_WEAK` | 1 | — | |
| `CONTACT_UNSTABLE` | 2 | — | |
| `CONTACT_GOOD` | 3 | — | |

## 14. Nhánh C — SpO₂ theo từng nhịp (`spo2.cpp`)

1. Mỗi nhịp, chờ 20 mẫu cho đủ dữ liệu sau đỉnh.
2. **Cổng** (thiếu một điều kiện là bỏ nhịp, giữ giá trị cũ): đã ≥ 2 s từ lúc đặt tay; không bão hòa ADC gần đây; SQI ≥ 60; tay yên (rms < 0,020 g); 0,05 % ≤ PI ≤ 3,5 %.
3. Trên kênh IR: tìm chân sóng (min) trong [−25; +2] mẫu và đỉnh (max) trong [−2; +15] mẫu quanh đỉnh SSF; đỉnh phải sau chân.
4. Biên độ hai kênh lấy tại **cùng hai chỉ số mẫu** đó, mỗi điểm trung bình 3 mẫu. Vì tín hiệu đã là (I − DC)/DC nên `R = AC_đỏ / AC_IR`.
5. Bỏ nếu R ngoài [0,30; 1,30]. `SpO₂ = A − B·R`, kẹp [70; 100].
6. Kết quả = **trung vị** của tối đa 9 giá trị gần nhất (tính trên số phần tử thật có).
7. Tuổi: quá 8 s không cập nhật → nhãn `cu`; quá 20 s → ẩn (gán 0).

A hiệu chỉnh 27/11/2026 trên 5 người (lệch trung bình theo người +0,43 %, chưa khác 0 về thống kê); B lấy từ tài liệu, **chưa hiệu chỉnh**. SpO₂ là chỉ số xu hướng, không phải phép đo lâm sàng.

| Hằng số | Giá trị | Đơn vị | Ý nghĩa |
|---|---|---|---|
| `SPO2_COEFF_A` | 108.3 | % | Hệ số chặn |
| `SPO2_COEFF_B` | 25.0 | % | Độ dốc (chưa hiệu chỉnh) |
| `SPO2_R_MIN` | 0.30 | — | |
| `SPO2_R_MAX` | 1.30 | — | |
| `SPO2_CLAMP_MIN` | 70.0 | % | |
| `SPO2_CLAMP_MAX` | 100.0 | % | |
| `SPO2_MEDIAN_COUNT` | 9 | nhịp | |
| `SPO2_MIN_PI_PERCENT` | 0.05 | % | |
| `SPO2_MAX_PI_PERCENT` | 3.5 | % | |
| `SPO2_SETTLE_MS` | 2000 | ms | Chờ sau khi đặt tay |
| `SPO2_STALE_MS` | 8000 | ms | Gắn nhãn "cu" |
| `SPO2_EXPIRE_MS` | 20000 | ms | Ẩn hẳn |
| `WAVE_BUFFER_SAMPLES` | 128 | mẫu | Đệm sóng 2,56 s (lũy thừa của 2) |

## 15. Lớp an toàn và còi (`safety.cpp`, `buzzer.cpp`, `main.cpp`)

- Đầu vào: BPM sau Kalman và SpO₂ đã đếm tuổi. Giá trị ≤ 0 nghĩa là "chưa có", không phải bất thường.
- Điều kiện: BPM < 40 **hoặc** BPM > 150 **hoặc** SpO₂ < 90, đúng **liên tục 5 s**.
- **Độc lập với SQI và mức tin cậy** (cố ý: khi cơ thể bất thường thì tín hiệu cũng hay xấu).
- Báo động: OLED chuyển khung `CANH BAO` kèm lý do (ưu tiên `SpO2 THAP` > `NHIP NHANH` > `NHIP CHAM`); còi kêu 250 ms / im 350 ms lặp lại. Hết điều kiện → tắt **ngay**. Nhấc tay → về S1, tắt còi.
- Dải lọc RR (30–200 bpm) phải rộng hơn dải an toàn (40–150 bpm); `static_assert` chặn lúc biên dịch.
- Không có mức "chú ý" trung gian, không dùng thang NEWS2 trong code.

| Hằng số | Giá trị | Đơn vị | Ý nghĩa |
|---|---|---|---|
| `SAFE_BPM_MIN` | 40.0 | bpm | |
| `SAFE_BPM_MAX` | 150.0 | bpm | |
| `SAFE_SPO2_MIN` | 90.0 | % | |
| `SAFE_HOLD_MS` | 5000 | ms | Thời gian giữ liên tục |
| `BUZZER_ON_MS` | 250 | ms | |
| `BUZZER_OFF_MS` | 350 | ms | |
| `BUZZER_TEST_MS` | 600 | ms | Lệnh `b` |

## 16. Màn hình, Serial, CSV

- OLED vẽ lại mỗi 200 ms (~23 ms bus mỗi lần). Vắng tay 10 s → tắt màn hình. Chuỗi hiển thị không dấu: `HR`, `O2`, `cu`, `GIU YEN TAY`, `PI x.xx` + trạng thái tiếp xúc, `CANH BAO`.
- Lệnh Serial: `c` bật/tắt CSV, `z` reset bộ đo, `s` thống kê phiên, `b` thử còi 0,6 s (bỏ qua lớp an toàn), `a` giả lập bất thường 20 s (đi qua lớp an toàn), `r <bpm> <spo2>` ghi giá trị tham chiếu, `?` trợ giúp.
- CSV 33 cột, **không đổi thứ tự** nếu chưa sửa đồng bộ script Python:
  `idx, ir_raw, red_raw, ir_dc, red_dc, ir_filt, ssf, thr, beat, rr_ms, bpm_raw, bpm, unc, conf, spo2, R, pi, sqi, skew_score, pi_score, reg_score, rmssd, sdnn, rr_cv, rr_n, accel_rms, still, trust, alarm, ref_bpm, ref_spo2, pi_cv, contact`

| Hằng số | Giá trị | Đơn vị | Ý nghĩa |
|---|---|---|---|
| `OLED_WIDTH` | 128 | px | |
| `OLED_HEIGHT` | 64 | px | |
| `DISPLAY_INTERVAL_MS` | 200 | ms | |
| `DISPLAY_SLEEP_AFTER_MS` | 10000 | ms | |
| `SERIAL_BAUD` | 115200 | bit/s | |
| `FEATURE_INTERVAL_MS` | 1000 | ms | Chu kỳ vector đặc trưng (dự phòng, chưa dùng) |
| `FEATURE_MIN_RR` | 6 | khoảng | Điều kiện cờ `trust` |

## 17. Hằng số cục bộ trong `.cpp`

Những số này chưa nằm trong `config.h` (vi phạm nhẹ quy ước). Ghi ở đây để không bị bỏ sót.

| Hằng số | Giá trị | Đơn vị | Ý nghĩa |
|---|---|---|---|
| `SPO2_BEAT_DELAY_SAMPLES` | 20 | mẫu | `spo2.cpp`: chờ sau nhịp trước khi đo biên độ |
| `PEAK_SEARCH_BACK` | 2 | mẫu | `spo2.cpp`: tìm đỉnh từ −2 |
| `PEAK_SEARCH_FORWARD` | 15 | mẫu | `spo2.cpp`: đến +15 |
| `FOOT_SEARCH_BACK` | 25 | mẫu | `spo2.cpp`: tìm chân từ −25 |
| `FOOT_SEARCH_FORWARD` | 2 | mẫu | `spo2.cpp`: đến +2 |
| `BUF_SIZE` | 128 | mẫu | `spo2.cpp`: = `WAVE_BUFFER_SAMPLES` |
| `BUF_MASK` | 127 | — | `spo2.cpp` |
| `SSF_HIST_SIZE` | 64 | mẫu | `beat.cpp`: lịch sử SSF cho nội suy |
| `SSF_HIST_MASK` | 63 | — | `beat.cpp` |
| `TWO_PI_F` | 6.28318530717958647692 | — | `filters.cpp` |
| `MPU_REG_PWR_MGMT_1` | 0x6B | — | `sensors.cpp`: thanh ghi MPU6050 |
| `MPU_REG_SMPLRT_DIV` | 0x19 | — | |
| `MPU_REG_CONFIG` | 0x1A | — | |
| `MPU_REG_ACCEL_CONFIG` | 0x1C | — | |
| `MPU_REG_ACCEL_XOUT_H` | 0x3B | — | |

Số viết thẳng trong code, không có tên (nên chuyển vào `config.h` khi có dịp):
- `beat.cpp`: hệ số EMA 0,99 / 0,01 của `mean` trong ngưỡng tầng 3.
- `sqi.cpp`: mốc "< 3 RR" để cho điểm đều nhịp trung tính.

## 18. Kiểm tra lúc biên dịch (`static_assert` cuối `config.h`)

- 60000 / `RR_MIN_MS` > `SAFE_BPM_MAX` và 60000 / `RR_MAX_MS` < `SAFE_BPM_MIN` (dải RR rộng hơn dải an toàn)
- `FEATURE_MIN_RR` ≤ `RR_HISTORY_MAX`; `CONF_HIGH_MIN_RR` ≤ `RR_HISTORY_MAX`
- Ba trọng số SQI cộng lại bằng 1
- `WAVE_BUFFER_SAMPLES` là lũy thừa của 2
- `FINGER_THRESHOLD` > `FINGER_THRESHOLD_LOW`
- `AGC_SAT_LOW` < `AGC_DC_TARGET` < `AGC_SAT_HIGH`
- Ngưỡng tiếp xúc có trễ đúng chiều và đạt được

## 19. Những thứ firmware KHÔNG có

Liệt kê để báo cáo không mô tả nhầm. Thứ nào trong danh sách này mà xuất hiện trong báo cáo như một phần của thiết bị là **sai**.

- Lọc trung vị trên tín hiệu thô; lọc Savitzky–Golay; trung bình nhiều chu kỳ theo tương quan; matched filter; lọc Hampel; trung bình cắt bớt (trimmed mean) cho R.
- Lọc chặn (notch) 50 Hz; lọc thích nghi NLMS; trừ gia tốc vào PPG.
- Thang NEWS2 hay mức cảnh báo "chú ý"; giới hạn thời gian kêu của còi.
- Gửi dữ liệu không dây (WiFi/BLE); Mahalanobis, Isolation Forest (chỉ có cờ `trust` và các cột đặc trưng trong CSV); phát hiện té ngã; lưu dữ liệu vào flash.

## 20. Sai lệch đã biết giữa tài liệu khác và code

| Tài liệu | Ghi | Code đúng là |
|---|---|---|
| Báo cáo v12, mục 3.2.7 (bản sửa 27/11) | Không ghi RR khi gia tốc > 0,060 g | Không ghi RR khi rms ≥ **0,020 g**; 0,060 g chỉ dùng cho cổng SQI |
| Báo cáo v12, mục 3.2.2 | AGC "một bước nhảy" | Tối đa 3 bước nhảy (mẫu 25/50/75) + giảm ngay ×0,75 khi bão hòa |
| Báo cáo v12, mục 2.2.1 | Lý do chọn chip: Savitzky–Golay, bộ đệm trung bình nhiều nhát bóp | Hai khâu này không tồn tại (mục 19) |
