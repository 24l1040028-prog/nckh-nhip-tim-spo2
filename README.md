# Firmware thiết bị đo nhịp tim và SpO₂ đeo cổ tay

Đề tài nghiên cứu khoa học sinh viên — Khoa Cơ khí và Công nghệ, Trường Đại học Nông Lâm, Đại học Huế, 2026.

Thiết bị đeo ở cổ tay. Người dùng đặt đầu ngón tay của bàn tay kia lên cảm biến MAX30102 để đo **nhịp tim** và **SpO₂** theo yêu cầu. Kết quả hiển thị trên OLED, còi cảnh báo khi giá trị vượt ngưỡng nguy hiểm liên tục 5 s. Toàn bộ xử lý tín hiệu chạy **thời gian thực trên vi điều khiển**, không cần máy tính.

> **Giới hạn sử dụng.** Đây là thiết bị nghiên cứu, **không phải thiết bị y tế**. SpO₂ chỉ là chỉ số xu hướng: hệ số A hiệu chỉnh trên 5 người khỏe mạnh, hệ số B lấy từ tài liệu, chưa kiểm chứng ở vùng SpO₂ thấp. Thiết bị chỉ đo đúng khi **ngồi yên**.

## 1. Mô tả kỹ thuật

Mọi thuật toán, thứ tự xử lý và **toàn bộ hằng số** (kèm đơn vị, ý nghĩa, nguồn tài liệu) nằm trong **[docs/firmware-spec.md](docs/firmware-spec.md)**. Mỗi lần build, script `cong_cu/kiem_tra_spec.py` tự kiểm tra tài liệu này khớp với code.

Tóm tắt chuỗi xử lý: tự chỉnh độ sáng LED và chuẩn hóa (I − DC)/DC → lọc Butterworth 0,5–8 Hz → Slope Sum Function → ngưỡng thích nghi hai trung bình trượt → nội suy parabol → lọc khoảng RR theo trung vị → Kalman có nhiễu đo điều chỉnh theo chỉ số chất lượng tín hiệu (SQI). SpO₂ tính theo tỉ số R từng nhịp, lấy trung vị 9 nhịp.

## 2. Phần cứng

| Linh kiện | Kết nối |
|---|---|
| Seeed Studio XIAO ESP32-S3 | — |
| MAX30102 (cảm biến PPG đỏ + hồng ngoại) | I2C, địa chỉ 0x57 |
| MPU6050 (gia tốc kế) | I2C, địa chỉ 0x68 (chân AD0 nối GND) |
| OLED SSD1306 128×64 | I2C, địa chỉ 0x3C |
| Module còi chủ động 3 chân (VCC, GND, I/O), kích mức thấp | I/O → GPIO2 (nhãn D1), **VCC → 3V3** |
| Pin LiPo 3,7 V | Cổng pin trên board |

- Ba thiết bị I2C dùng chung bus: **SDA = GPIO5 (nhãn D4)**, **SCL = GPIO6 (nhãn D5)**, 400 kHz.
- Module còi phải cấp **3V3**. Cấp 5V thì mức HIGH 3,3 V của GPIO không khóa được transistor PNP trên module và còi kêu liên tục.
- Nếu dùng module còi kích mức **cao**, đổi `BUZZER_ACTIVE_LOW` thành `false` trong `include/config.h`.

## 3. Phần mềm cần cài

| Thành phần | Phiên bản đã dùng |
|---|---|
| Visual Studio Code + extension PlatformIO IDE | PlatformIO Core 6.2.0 |
| Nền tảng espressif32 | 7.1.0 (Arduino core 3.20017) |
| SparkFun MAX3010x Pulse and Proximity Sensor Library | 1.1.2 |
| Adafruit SSD1306 / GFX Library / BusIO | 2.5.17 / 1.12.6 / 1.17.4 |

Các phiên bản đã được chốt trong `platformio.ini`. PlatformIO tự tải về ở lần build đầu tiên (cần Internet).

## 4. Build và nạp

1. Giải nén vào thư mục có đường dẫn **ngắn, không dấu tiếng Việt, không dấu cách** (ví dụ `D:\firmware_nckh`). Đường dẫn có dấu làm PlatformIO lỗi build. Đường dẫn quá dài (ví dụ giải nén trong thư mục Temp hay nhiều cấp OneDrive) làm lỗi `WinError 206 ... too long` khi tải thư viện SparkFun, do Windows giới hạn đường dẫn 260 ký tự.
2. Mở thư mục bằng VS Code (File → Open Folder).
3. Bấm ✓ (**Build**) ở thanh dưới cùng. Thành công khi thấy `[SUCCESS]` và dòng `[kiem_tra_spec] OK`.
4. Cắm board qua USB-C, bấm → (**Upload**).
5. Bấm biểu tượng ổ cắm (**Serial Monitor**, 115200 baud).

Hoặc dùng dòng lệnh: `pio run -t upload -t monitor`.

> Nếu Serial Monitor trống: kiểm tra hai cờ `-D ARDUINO_USB_MODE=1` và `-D ARDUINO_USB_CDC_ON_BOOT=1` trong `platformio.ini`. XIAO ESP32-S3 không có chip USB-Serial riêng; thiếu hai cờ này thì Serial bị đẩy ra chân UART.
>
> Nếu không nạp được: giữ nút **BOOT**, bấm **RESET**, thả BOOT, rồi nạp lại.

## 5. Kiểm tra sau khi nạp

1. Khi khởi động, Serial in `# fs THUC = 49.8xx Hz`. Giá trị phải nằm trong khoảng 49,5–50,2.
2. Đặt đầu ngón trỏ lên cảm biến, ngồi yên. Nhịp tim hiện sau khoảng 5 s, SpO₂ sau khoảng 5 s, dòng dưới báo `PI x.xx TOT` sau khoảng 9 s.
3. Gõ `b` rồi Enter: còi kêu 0,6 s. Gõ `a`: giả lập bất thường 20 s. Phải đặt ngón tay trước khi gõ; còi kêu ngắt quãng sau khoảng 5 s.

## 6. Lệnh Serial và ghi dữ liệu

| Lệnh | Tác dụng |
|---|---|
| `c` | Bật/tắt luồng CSV (33 cột, danh sách cột trong spec mục 16) |
| `z` | Đặt lại bộ đo |
| `s` | In thống kê phiên đo |
| `r <bpm> <spo2>` | Ghi giá trị máy tham chiếu vào CSV (ví dụ `r 76 98`) |
| `b` | Thử còi, bỏ qua lớp an toàn |
| `a` | Thử toàn tuyến cảnh báo 20 s |
| `?` | Trợ giúp |

## 7. Cấu trúc thư mục

```
platformio.ini            cấu hình build, phiên bản thư viện đã chốt
include/config.h          TẤT CẢ hằng số điều chỉnh được, kèm lý do chọn
include/*.h               khai báo từng module
src/main.cpp              máy trạng thái, nhịp lấy mẫu 50 Hz, nối các module
src/sensors.cpp           đọc MAX30102 + MPU6050, tự chỉnh độ sáng, tách DC (tầng 0)
src/filters.cpp           lọc Butterworth biquad (tầng 1)
src/beat.cpp              SSF, ngưỡng thích nghi, nội suy, lọc RR (tầng 2–5)
src/kalman.cpp            Kalman trên nhịp tim (tầng 6)
src/motion.cpp            cổng chuyển động từ gia tốc kế
src/sqi.cpp               chỉ số chất lượng tín hiệu, chỉ báo tiếp xúc
src/spo2.cpp              SpO₂ theo từng nhịp
src/safety.cpp            lớp cảnh báo an toàn độc lập
src/buzzer.cpp            điều khiển còi
src/display.cpp           màn hình OLED
src/logger.cpp            lệnh Serial, xuất CSV
docs/firmware-spec.md     đặc tả đầy đủ (bản gốc mô tả firmware)
cong_cu/kiem_tra_spec.py  kiểm tra spec khớp code, chạy tự động khi build
```

## 8. Giấy phép

Phát hành theo giấy phép **MIT** (xem file [LICENSE](LICENSE)): được tự do dùng, sửa và chia sẻ, kể cả cho mục đích thương mại, với điều kiện giữ nguyên ghi chú bản quyền. Phần mềm được cung cấp "nguyên trạng", không kèm bất kỳ bảo đảm nào, và **không được dùng làm thiết bị chẩn đoán y tế**.

## 9. Khi sửa code

Sửa hằng số trong `include/config.h`, không viết số trực tiếp trong `.cpp`. Sửa code thì **sửa `docs/firmware-spec.md` cùng lúc**. Build xong phải thấy `[kiem_tra_spec] OK`; nếu thấy `CANH BAO` nghĩa là tài liệu đã lệch khỏi code.
