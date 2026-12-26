# Xe tự hành 4WD — ESP32 | Nhóm 12, Đại học Bách khoa Hà Nội

Firmware Arduino-ESP32 trên PlatformIO. ESP32 tự phát Wi-Fi SoftAP, nhận lệnh HTTP từ WinForms, điều khiển L298N/PWM, đo HC-SR04, quét trái/phải bằng servo và giám sát an toàn.

Repo giao diện: [xe_tu_hanh_WindowForm_giao_dien](https://github.com/Trieu-0510/xe_tu_hanh_WindowForm_giao_dien).

## 1. Phần cứng và cấu hình

Các chân theo `include/AppConfig.h`:

| Tín hiệu | GPIO |
|---|---|
| L298N IN1/IN2/IN3/IN4 | 12 / 14 / 27 / 26 |
| HC-SR04 TRIG/ECHO | 4 / 5 |
| Servo | 18 |

PWM động cơ 20 kHz, 8 bit, mặc định 85%. Servo 50 Hz. Firmware dùng LEDC Arduino-ESP32 3.x. Không thay đổi wiring theo tài liệu nếu chưa đối chiếu sơ đồ và mức điện áp phần cứng; không cấp động cơ từ GPIO. Ngắt nguồn động cơ khi nạp và kiểm tra.

## 2. Build, upload, monitor

Mở thư mục chứa `platformio.ini` trong VS Code. Chọn môi trường `esp32dev` → Build → Upload → Monitor (115200 baud).

```powershell
pio run -e esp32dev
pio run -e esp32dev -t upload
pio device monitor -b 115200
```

Các lệnh trên chạy trong terminal PlatformIO. Có thể dùng nút tương ứng trong VS Code nếu PowerShell thường không nhận lệnh pio.

## 3. Wi-Fi riêng

SSID `XeTuHanh-Nhom12`, IP cố định `192.168.4.1`, HTTP cổng 80, kênh Wi-Fi 6. Mật khẩu đặt trong `include/AppConfig.h`; không đưa mật khẩu lên tài liệu chia sẻ. Kết nối laptop trực tiếp vào Wi-Fi này (không cung cấp Internet), sau đó mở `http://192.168.4.1/api/status` hoặc bấm Kết nối xe trong WinForms.

Monitor ghi thời điểm station kết nối/ngắt và lý do ESP32 reset. mDNS `xetuhanh.local` là phụ, WinForms dùng IP cố định. Không lấy RSSI STA làm cường độ tín hiệu laptop SoftAP; trường rssi hiện trả null.

## 4. HTTP API

| Method | Endpoint | Dữ liệu |
|---|---|---|
| GET | / hoặc /api/status | Đọc JSON |
| GET | /cmd?c=F | F/B/L/R/S |
| POST | /api/control | Form cmd=F |
| POST | /api/speed | Form percent=0..100 |
| POST | /api/stop | Dừng |
| GET | /api/ping | Heartbeat |

POST dùng form URL-encoded, không gửi JSON. Không dùng /api/status làm heartbeat. Phản hồi không hợp lệ hoặc không thể điều khiển cần được xử lý an toàn.

JSON trạng thái gồm cmd, failsafe, wifiConnected, ip, rssi, uptimeMs, commandAgeMs, timeoutMs, speedSupported, speedPercent, distanceCm, sensorAvailable, obstacleDetected, scanning, servoAngle, leftDistanceCm, rightDistanceCm và clearDirection.

## 5. An toàn và tránh vật cản

- Khởi động ở trạng thái dừng; tác vụ safety kiểm tra timeout và số station kết nối.
- Khi mất Wi-Fi hoặc không nhận lệnh/heartbeat đến mốc 800 ms, firmware yêu cầu dừng. Đọc trạng thái không làm mới timer.
- Khi phát hiện vật cản phía trước trong khoảng/ngưỡng 10 cm theo logic lọc đo, xe chặn lệnh tiến, servo quét trái/phải và trả hướng thoáng về WinForms. Khi đang quét, các lệnh di chuyển bị chặn. Firmware không mặc nhiên tự lái tránh theo kết quả quét.
- Chỉnh PWM lúc đang dừng không tự khởi động xe. Dừng hoặc failsafe phải được xác minh trên thiết bị thật.
- HC-SR04 không nhận echo được biểu diễn bằng giá trị ngoài tầm; không coi đó là bảo đảm không có vật cản. Dừng an toàn phụ thuộc phần cứng và môi trường đo.
- Thử ở tốc độ thấp và kê bánh xe khỏi đất trước khi thử di chuyển; không vận hành trên đường giao thông.

## 6. Cấu trúc

- `platformio.ini`: cấu hình build/board/Serial.
- `include/AppConfig.h`: chân, mạng, PWM, timeout và ngưỡng cảm biến.
- `src/main.cpp`: điều phối service.
- `src/services/WifiService.*`: SoftAP và mDNS, log kết nối.
- `src/services/HttpControlService.*`: API và telemetry.
- `src/services/MotorService.*`: động cơ/PWM.
- `src/services/SafetyService.*`: watchdog và chặn lệnh không an toàn.
- `src/services/ObstacleService.*`: HC-SR04/servo.
- `test/native_pwm/`: native tests dùng stub Arduino/Wi-Fi/FreeRTOS.

## 7. Kiểm thử native (máy có g++ C++17)

Từ thư mục gốc firmware:

```bash
g++ -std=c++17 -Iinclude -Isrc/services -Itest/native_pwm/stubs test/native_pwm/wifi_checks.cpp src/services/WifiService.cpp -o wifi_checks
./wifi_checks
g++ -std=c++17 -Iinclude -Isrc/services -Itest/native_pwm/stubs test/native_pwm/checks.cpp src/services/MotorService.cpp src/services/SafetyService.cpp src/services/ObstacleService.cpp -o pwm_checks
./pwm_checks
```

Trên Windows thêm đuôi .exe nếu cần. Đây là kiểm thử logic với giả lập, không kiểm tra chất lượng sóng, nguồn, cảm biến hay khoảng cách dừng trên xe thật.

## 8. Chẩn đoán Wi-Fi

Khi xe đứng yên, chạy `ping -t 192.168.4.1` trên laptop; đọc `/api/status` và Serial Monitor. Nếu Wi-Fi xuất hiện rồi biến mất, xem log reset và uptimeMs. Nếu ping ổn nhưng HTTP lỗi, kiểm tra phản hồi API và timeout phía WinForms. Nếu lỗi chỉ xuất hiện khi động cơ hoặc servo hoạt động, kiểm tra nguồn/nhiễu. Không tăng watchdog để che lỗi kết nối.
