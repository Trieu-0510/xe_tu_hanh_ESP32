# xe_tu_hanh_ESP32

Firmware điều khiển xe dùng ESP32 và mạch L298N, viết bằng Arduino Framework trên PlatformIO. Máy tính hoặc ứng dụng WinForms gửi lệnh HTTP qua mạng Wi-Fi nội bộ để xe tiến, lùi, rẽ, dừng và thay đổi tốc độ.

Hiện tại, chương trình khởi động ở trạng thái dừng và chờ điều khiển HTTP. `AutoDemoService` có trong mã nguồn nhưng chưa được gọi trong `src/main.cpp`; xe chưa tự chạy theo chu trình hay tránh vật cản. API hiện báo `sensorAvailable: false` và `distanceCm: null`.

## 1. Chuẩn bị

- Board ESP32 tương thích cấu hình `esp32dev`, cáp USB truyền dữ liệu.
- Khung xe, động cơ, mạch L298N và nguồn phù hợp với động cơ/mạch điều khiển.
- Máy tính cài Visual Studio Code và extension PlatformIO IDE.
- Wi-Fi 2,4 GHz hoặc hotspot điện thoại; máy tính điều khiển và ESP32 cùng mạng, cho phép các thiết bị truy cập lẫn nhau.

Mở đúng thư mục chứa `platformio.ini` bằng **File > Open Folder**. PlatformIO dùng môi trường `esp32dev`, framework Arduino và thư viện `links2004/WebSockets` được khai báo trong cấu hình. Các endpoint điều khiển hiện tại sử dụng HTTP.

## 2. Nối phần cứng

Ngắt nguồn trước khi đấu dây. Sơ đồ chân trong `include/AppConfig.h`:

| Chân L298N | GPIO ESP32 |
| --- | --- |
| IN1 | 12 |
| IN2 | 14 |
| IN3 | 27 |
| IN4 | 26 |
| GND | GND chung |

Nối động cơ vào các ngõ ra của L298N. Cấp nguồn động cơ qua mạch công suất, không cấp động cơ trực tiếp từ GPIO ESP32. ESP32 và L298N phải chung GND.

Firmware phát PWM trực tiếp trên IN1–IN4, không dùng GPIO riêng cho ENA/ENB. ENA và ENB cần ở trạng thái cho phép hoạt động theo cấu hình của module L298N đang dùng. PWM mặc định là 20 kHz, độ phân giải 8 bit; tốc độ khởi động là 85%.

Khi thử lần đầu, kê bánh xe khỏi mặt đất và kiểm tra từng hướng ở tốc độ thấp. Chiều chuyển động thực tế phụ thuộc cách đấu động cơ.

## 3. Kết nối Wi-Fi của xe

ESP32 tự phát Wi-Fi **XeTuHanh-Nhom12** với mật khẩu **xe12nhom**. Không cần sửa SSID, mật khẩu router hoặc lấy IP từ Serial Monitor.

Trên máy tính, chọn Wi-Fi `XeTuHanh-Nhom12`, mở ứng dụng WinForms và bấm **Kết nối xe**. Ứng dụng tự tìm ESP32 tại mạng riêng của xe. Kết nối chỉ hoạt động trong vùng Wi-Fi gần xe; mạng này không cung cấp Internet.
## 4. Biên dịch và nạp chương trình

1. Kết nối ESP32 với máy tính qua USB.
2. Trong PlatformIO, chọn **Build** để biên dịch.
3. Chọn **Upload** để nạp firmware.
4. Mở **Serial Monitor** với tốc độ **115200 baud**.
5. Đợi Wi-Fi `XeTuHanh-Nhom12` xuất hiện rồi kết nối máy tính vào mạng đó.

Hoặc chạy trong terminal PlatformIO tại thư mục dự án:

```powershell
pio run -e esp32dev
pio run -e esp32dev -t upload
pio device monitor -b 115200
```

Nếu không tự nhận cổng, xem cổng bằng `pio device list`, sau đó thêm `upload_port = COM5` và `monitor_port = COM5` vào phần `[env:esp32dev]` của `platformio.ini`. Thay `COM5` bằng cổng thực tế.

## 5. Thử điều khiển bằng PowerShell

Thay IP ví dụ dưới đây bằng IP hiển thị trong Serial Monitor:

```powershell
$esp32Url = "http://192.168.1.123"

# Đọc trạng thái
Invoke-RestMethod "$esp32Url/api/status"

# Đặt tốc độ 30%; thao tác này không tự làm xe đang dừng chạy
Invoke-RestMethod "$esp32Url/api/speed" -Method Post -Body @{ percent = "30" }

# Tiến thử; xe tự dừng sau khoảng 800 ms nếu không được giữ kết nối
Invoke-RestMethod "$esp32Url/cmd?c=F"

# Dừng chủ động
Invoke-RestMethod "$esp32Url/api/stop" -Method Post
```

Bảng lệnh (phân biệt chữ hoa):

| Lệnh | Chức năng |
| --- | --- |
| F | Tiến |
| B | Lùi |
| L | Rẽ trái tại chỗ |
| R | Rẽ phải tại chỗ |
| S | Dừng |

Để thử giữ xe chạy trong khoảng 2 giây, đoạn sau gửi lại lệnh mỗi 200 ms và gửi lệnh dừng khi kết thúc:

```powershell
try {
    for ($i = 0; $i -lt 10; $i++) {
        Invoke-RestMethod "$esp32Url/cmd?c=F" -TimeoutSec 2 | Out-Null
        Start-Sleep -Milliseconds 200
    }
}
finally {
    Invoke-RestMethod "$esp32Url/api/stop" -Method Post -TimeoutSec 2
}
```

## 6. Kết nối ứng dụng WinForms hoặc HTTP client

Cấu hình địa chỉ gốc của ESP32 trong ứng dụng theo IP lấy từ Serial Monitor, cổng mặc định `80`. Mã ứng dụng WinForms nằm trong dự án máy tính riêng; thư mục này chứa firmware ESP32.

| Phương thức | Đường dẫn | Dữ liệu | Chức năng |
| --- | --- | --- | --- |
| GET | `/` hoặc `/api/status` | Không | Đọc trạng thái JSON |
| GET | `/cmd?c=F` | Query `c=F/B/L/R/S` | Điều khiển hướng |
| POST | `/api/control` | Form `cmd=F` | Điều khiển hướng |
| POST | `/api/speed` | Form `percent=0..100` | Đặt tốc độ PWM |
| POST | `/api/stop` | Không | Dừng xe |
| GET | `/api/ping` | Không | Heartbeat giữ kết nối |

POST dùng dữ liệu form `application/x-www-form-urlencoded`. Với `/api/control`, chỉ gửi `cmd`; đặt tốc độ riêng qua `/api/speed`. Không gửi JSON thay cho form.

Ứng dụng nên gửi heartbeat hoặc lệnh điều khiển định kỳ không quá **250 ms**, và gửi lệnh dừng khi nhả nút điều khiển. Đọc `/api/status` không gia hạn heartbeat. Heartbeat có thể giữ xe tiếp tục chạy theo lệnh cũ, nên cần chủ động gửi `S` hoặc `/api/stop` khi muốn dừng.

Các trường trạng thái gồm `cmd`, `failsafe`, `wifiConnected`, `ip`, `rssi`, `uptimeMs`, `commandAgeMs`, `timeoutMs`, `speedSupported`, `speedPercent`, `distanceCm` và `sensorAvailable`.

Lệnh sai trả HTTP `400` và yêu cầu dừng xe; không thể nhận điều khiển trả `503`; đường dẫn không tồn tại trả `404`.

## 7. Cơ chế tự dừng

- Khi khởi động, động cơ ở trạng thái dừng.
- Tác vụ an toàn kiểm tra độc lập theo chu kỳ 10 ms.
- Xe đang chạy sẽ dừng khi mất Wi-Fi hoặc khi tuổi lệnh đạt 800 ms.
- Lệnh điều khiển hợp lệ, heartbeat và cập nhật tốc độ gia hạn mốc thời gian; đọc trạng thái không gia hạn.
- Đặt tốc độ bằng 0 sẽ dừng xe. Tăng tốc độ khi xe đang dừng không tự khởi động lại xe.
- Sau khi tự dừng, cần gửi lệnh di chuyển mới để chạy tiếp.

Có thể điều chỉnh `CMD_TIMEOUT_MS`, `DEFAULT_SPEED_PERCENT` và các GPIO trong `include/AppConfig.h`, rồi biên dịch và nạp lại.

## 8. Xử lý sự cố

| Hiện tượng | Cách kiểm tra |
| --- | --- |
| Không kết nối Wi-Fi | Kiểm tra xe đã bật và chọn đúng mạng `XeTuHanh-Nhom12` với mật khẩu `xe12nhom`. |
| WinForms chưa tìm thấy xe | Kết nối máy tính vào Wi-Fi `XeTuHanh-Nhom12`, sau đó bấm `Kết nối xe`. |
| Mở IP chỉ thấy JSON | Đây là API trạng thái; dùng WinForms hoặc các lệnh PowerShell ở trên để điều khiển. |
| Xe chạy rồi dừng rất nhanh | Kiểm tra heartbeat/lệnh lặp; timeout mặc định là 800 ms. |
| Xe không chạy dù API trả thành công | Kiểm tra nguồn động cơ, GND chung, ENA/ENB, dây IN1–IN4 và tốc độ đã đặt. |
| Xe chạy ngược hướng mong muốn | Kiểm tra cách đấu từng động cơ và ánh xạ hướng trong `MotorService.cpp`. |
| Upload không nhận ESP32 | Kiểm tra cáp USB truyền dữ liệu, cổng COM và driver USB của board. |
| Báo lỗi `ledcAttach` khi build | Mã PWM dùng API LEDC của Arduino-ESP32 3.x; kiểm tra phiên bản framework thực tế do PlatformIO cài. |
| Serial báo lỗi PWM hoặc safety task | HTTP bị vô hiệu hóa khi khởi tạo thất bại; kiểm tra lỗi và khởi động lại ESP32. |

## 9. Các file chính

- `platformio.ini`: cấu hình board, framework, tốc độ Serial và dependency.
- `include/AppConfig.h`: Wi-Fi, GPIO, PWM và timeout.
- `src/main.cpp`: khởi tạo các service và vòng lặp chính.
- `src/services/WifiService.*`: kết nối và thử lại Wi-Fi.
- `src/services/HttpControlService.*`: các endpoint HTTP và JSON trạng thái.
- `src/services/SafetyService.*`: heartbeat và tự dừng an toàn.
- `src/services/MotorService.*`: hướng quay và tốc độ PWM.
- `test/native_pwm/`: mã kiểm tra với stub phần cứng.
- `docs/thiet-ke-du-an.md`: tài liệu thiết kế tham khảo; một số mô tả có thể khác firmware hiện tại. README này mô tả cách sử dụng theo mã nguồn đang có.
