# Thiết Kế Dự Án Xe Tự Hành 4WD (ESP32 + WinForms HTTP)

## 1. Tổng quan hệ thống

Hệ thống gồm 2 thành phần chính giao tiếp qua mạng Wi-Fi nội bộ sử dụng giao thức **HTTP** (cổng `80`):

1. **Firmware trên xe (ESP32 - PlatformIO / Arduino Framework)**:
   - Chạy trực tiếp trên board `esp32dev`.
   - Khởi tạo Wi-Fi (chế độ SoftAP hoặc STA), mở HTTP Server để nhận lệnh từ WinForms và điều khiển mạch cầu H **L298N** làm xe di chuyển.
   - Tổ chức theo kiến trúc phân tách **Service** độc lập trong `src/services/`.
2. **Ứng dụng điều khiển trên máy tính (C# WinForms)**:
   - Giao diện điều khiển (D-Pad / bàn phím / thiết lập tốc độ / theo dõi trạng thái).
   - Gửi HTTP Request (`GET` / `POST`) tới địa chỉ IP của ESP32 và định kỳ nhận trạng thái (Telemetry) + gửi tín hiệu giữ kết nối (Heartbeat).

```mermaid
flowchart LR
    WF["WinForms App (PC)<br/>HttpClient"] -->|"HTTP Request (Port 80)<br/>/cmd, /api/control, /api/status"| HTTP["HttpControlService"]
    HTTP -->|"Validate & Parse"| SAFETY["SafetyService<br/>(Failsafe / E-Stop)"]
    SAFETY -->|"Allow / Override Stop"| MOTOR["MotorService<br/>(L298N GPIO / PWM)"]
    MOTOR -->|"IN1..IN4"| L298N["Driver L298N + 4 Động cơ"]
    WIFI["WifiService"] -.->|"SoftAP / STA IP"| HTTP
    STATUS["TelemetryService"] -.->|"JSON Status"| HTTP
```

---

## 2. Cấu hình phần cứng & Sơ đồ chân (Pinout)

Dựa trên cấu hình thực tế hiện tại của dự án (`src/main.cpp` & `platformio.ini`):

| Thành phần | Chân ESP32 (GPIO) | Chức năng | Ghi chú |
| :--- | :---: | :--- | :--- |
| L298N `IN1` | `12` | Động cơ trái - chiều tiến | `OUTPUT` |
| L298N `IN2` | `14` | Động cơ trái - chiều lùi | `OUTPUT` |
| L298N `IN3` | `27` | Động cơ phải - chiều tiến | `OUTPUT` |
| L298N `IN4` | `26` | Động cơ phải - chiều lùi | `OUTPUT` |
| L298N `ENA` *(mở rộng)* | `PWM` *(vd: 13)* | Điều chỉnh tốc độ bánh trái | Giai đoạn 2 (0–255) |
| L298N `ENB` *(mở rộng)* | `PWM` *(vd: 25)* | Điều chỉnh tốc độ bánh phải | Giai đoạn 2 (0–255) |

### Bảng logic điều khiển động cơ

| Lệnh | Ý nghĩa | `IN1` | `IN2` | `IN3` | `IN4` |
| :---: | :--- | :---: | :---: | :---: | :---: |
| `F` | Tiến (Forward) | `HIGH` | `LOW` | `HIGH` | `LOW` |
| `B` | Lùi (Backward) | `LOW` | `HIGH` | `LOW` | `HIGH` |
| `L` | Rẽ trái tại chỗ (Left) | `LOW` | `HIGH` | `HIGH` | `LOW` |
| `R` | Rẽ phải tại chỗ (Right) | `HIGH` | `LOW` | `LOW` | `HIGH` |
| `S` | Dừng (Stop) | `LOW` | `LOW` | `LOW` | `LOW` |

---

## 3. Cấu trúc thư mục & Chia Service

Toàn bộ mã nguồn firmware được tách module rõ ràng, không dồn toàn bộ logic vào `src/main.cpp`:

```text
xe tu hanh/
├── AGENTS.md                   # Quy tắc code (<= 20 dòng/hàm, block comment)
├── platformio.ini              # Cấu hình PlatformIO (esp32dev, monitor 115200)
├── docs/
│   └── thiet-ke-du-an.md       # Tài liệu thiết kế hệ thống
├── include/
│   └── AppConfig.h             # Tập trung hằng số: GPIO, Wi-Fi, Port, Timeout
└── src/
    ├── main.cpp                # Khởi tạo & điều phối vòng lặp chính (setup/loop)
    └── services/
        ├── WifiService.h / .cpp         # Quản lý kết nối Wi-Fi (AP/STA)
        ├── MotorService.h / .cpp        # Điều khiển L298N & trạng thái chuyển động
        ├── SafetyService.h / .cpp       # Failsafe timeout & dừng khẩn cấp
        ├── TelemetryService.h / .cpp    # Đóng gói trạng thái xe (JSON)
        └── HttpControlService.h / .cpp  # HTTP Server nhận lệnh từ WinForms
```

### Chi tiết trách nhiệm từng Service

#### 3.1. `AppConfig.h` (Cấu hình tập trung)
- Lưu toàn bộ thông số cấu hình ở một nơi để dễ chỉnh sửa:
  - Chân GPIO (`PIN_IN1=12`, `PIN_IN2=14`, `PIN_IN3=27`, `PIN_IN4=26`).
  - Thông số Wi-Fi (`WIFI_SSID = "Xe_ESP32_4WD"`, `WIFI_PASS = "12345678"`).
  - Cổng HTTP (`HTTP_PORT = 80`).
  - Thời gian Failsafe (`CMD_TIMEOUT_MS = 800`): mất tín hiệu quá thời gian này xe tự dừng.

#### 3.2. `WifiService`
- **Trách nhiệm**: Khởi tạo mạng Wi-Fi cho ESP32 và theo dõi trạng thái kết nối.
- **Chế độ mặc định**: SoftAP (`192.168.4.1`) để WinForms kết nối trực tiếp vào Wi-Fi của xe không cần router ngoài.
- **Mở rộng**: Hỗ trợ chế độ STA (kết nối vào Wi-Fi router chung với PC nếu cần debug song song Internet).
- **Hàm chính**:
  - `beginAP(ssid, password)`
  - `beginSTA(ssid, password)`
  - `getIpAddress()`
  - `getClientCount()` / `getRssi()`

#### 3.3. `MotorService`
- **Trách nhiệm**: Đóng gói toàn bộ thao tác phần cứng L298N; các service khác tuyệt đối không gọi trực tiếp `digitalWrite` vào chân động cơ.
- **Trạng thái nội bộ**: Lưu lệnh hiện tại (`currentCmd_: 'S'`) và tốc độ hiện tại (`currentSpeed_`).
- **Hàm chính**:
  - `begin()`: Cấu hình `pinMode` và ép xe về trạng thái dừng `S`.
  - `execute(char cmd)`: Kiểm tra hợp lệ (`F/B/L/R/S`), điều hướng tới hàm chạy tương ứng.
  - `moveForward()`, `moveBackward()`, `turnLeft()`, `turnRight()`, `stop()`: Mỗi hàm dưới 20 dòng, chỉ làm đúng 1 việc.
  - `getCurrentCommand()`: Trả về trạng thái đang chạy để phục vụ `TelemetryService`.

#### 3.4. `SafetyService`
- **Trách nhiệm**: Đảm bảo an toàn vận hành khi mất kết nối Wi-Fi hoặc app WinForms bị treo giữa lúc xe đang chạy.
- **Cơ chế**:
  - Lưu mốc thời gian nhận lệnh/heartbeat cuối cùng (`lastHeartbeatMs_`).
  - Hàm `touch()` được gọi mỗi khi nhận được lệnh hợp lệ hoặc ping từ WinForms.
  - Hàm `update()` chạy liên tục trong `loop()`: nếu xe đang không ở trạng thái `S` và `millis() - lastHeartbeatMs_ > CMD_TIMEOUT_MS`, tự động gọi `MotorService::stop()` và bật cờ `isFailsafeTriggered_ = true`.
  - Hàm `emergencyStop()`: Dừng ngay lập tức khi nhận lệnh dừng khẩn cấp.

#### 3.5. `TelemetryService`
- **Trách nhiệm**: Thu thập dữ liệu vận hành của xe để trả về cho WinForms hiển thị trên giao diện.
- **Hàm chính**:
  - `buildStatusJson()`: Tạo chuỗi JSON gồm: lệnh hiện tại, trạng thái failsafe, số client kết nối / RSSI, `uptimeMs`.

#### 3.6. `HttpControlService`
- **Trách nhiệm**: Chạy `WebServer` trên cổng `80`, định nghĩa các endpoint HTTP giao tiếp với WinForms, tách riêng phần xử lý HTTP khỏi logic điều khiển động cơ.
- **Hàm chính**:
  - `begin()`: Đăng ký các route HTTP và khởi chạy server.
  - `handleClient()`: Gọi `server_.handleClient()` trong `loop()`.
  - Các handler riêng biệt (mỗi handler 1 hàm ngắn):
    - `handlePing()`: Xử lý `/api/ping` (làm mới heartbeat).
    - `handleCmd()`: Xử lý `/cmd?c=...` (tương thích nhanh & đơn giản cho WinForms).
    - `handleControlPost()`: Xử lý `POST /api/control` (nhận tham số điều khiển/tốc độ).
    - `handleStop()`: Xử lý `/api/stop` (dừng khẩn cấp).
    - `handleStatus()`: Xử lý `/api/status` (trả JSON từ `TelemetryService`).
    - `handleNotFound()`: Trả mã `404`.

#### 3.7. `main.cpp` (Điều phối)
- Chỉ giữ các lời gọi khởi tạo (`setup`) và chu kỳ cập nhật (`loop`) rất gọn:
  - `setup()`: `Serial.begin(115200)` -> `motorService.begin()` -> `wifiService.beginAP(...)` -> `safetyService.begin(...)` -> `httpService.begin(...)`.
  - `loop()`: `httpService.handleClient()` -> `safetyService.update()`.

---

## 4. Thiết kế giao thức HTTP (ESP32 ↔ WinForms)

Mặc định ESP32 đóng vai trò **HTTP Server** tại `http://192.168.4.1:80`. WinForms đóng vai trò **HTTP Client**.

### 4.1. Danh sách Endpoint

| Method | Endpoint | Tham số / Body | Phản hồi (Response) | Mô tả |
| :---: | :--- | :--- | :--- | :--- |
| `GET` | `/api/ping` | Không | `200 OK` (`{"ok":true}`) | Kiểm tra kết nối & làm mới bộ đếm Failsafe |
| `GET` | `/cmd` | Query `c` (`F`,`B`,`L`,`R`,`S`) | `200 OK` (`OK`) hoặc `400` | Gửi lệnh điều khiển nhanh (giữ tương thích code cũ) |
| `POST` | `/api/control` | Form `cmd=F&speed=200` hoặc JSON `{"cmd":"F","speed":200}` | `200 OK` (`{"cmd":"F","ok":true}`) | Lệnh điều khiển chuẩn kèm tốc độ |
| `POST` | `/api/stop` | Không | `200 OK` (`{"stopped":true}`) | Dừng xe khẩn cấp ngay lập tức |
| `GET` | `/api/status` | Không | `200 OK` (JSON) | Lấy trạng thái xe hiển thị lên WinForms |

### 4.2. Mẫu JSON trả về của `GET /api/status`

```json
{
  "cmd": "F",
  "speed": 255,
  "failsafe": false,
  "clients": 1,
  "uptimeMs": 45210
}
```

### 4.3. Luồng xử lý một lệnh HTTP từ WinForms

```mermaid
sequenceDiagram
    participant UI as WinForms UI
    participant HC as WinForms HttpService
    participant ESP_HTTP as ESP32 HttpControlService
    participant SAFE as SafetyService
    participant MOT as MotorService

    UI->>HC: Nhấn nút Tiến (F)
    HC->>ESP_HTTP: GET http://192.168.4.1/cmd?c=F
    ESP_HTTP->>ESP_HTTP: Kiểm tra tham số c hợp lệ
    ESP_HTTP->>SAFE: touch() (reset timer mất kết nối)
    ESP_HTTP->>MOT: execute('F')
    MOT-->>ESP_HTTP: Cập nhật GPIO IN1..IN4
    ESP_HTTP-->>HC: HTTP 200 OK
    HC-->>UI: Cập nhật trạng thái "Đang tiến"

    Note over SAFE,MOT: Nếu quá 800ms không có request mới
    SAFE->>MOT: stop() (Failsafe tự động dừng xe)
```

---

## 5. Thiết kế tích hợp phía WinForms (C# .NET)

Phía ứng dụng Windows Forms cũng nên tách tầng giao tiếp HTTP thành service riêng để giao diện không bị đơ (`freeze`) khi mạng trễ:

1. **`VehicleHttpService.cs`**:
   - Dùng một instance `HttpClient` dùng chung (`BaseAddress = new Uri("http://192.168.4.1")`, `Timeout = TimeSpan.FromMilliseconds(800)`).
   - Các phương thức bất đồng bộ (`async Task`):
     - `SendCommandAsync(char cmd)`
     - `SendStopAsync()`
     - `PingAsync()`
     - `GetStatusAsync()`
2. **Tối ưu gửi lệnh trên UI WinForms**:
   - **Không spam HTTP liên tục khi giữ phím**: Chỉ gửi khi lệnh thay đổi (`lastSentCmd != newCmd`), ngoại trừ lệnh `'S'` luôn được gửi để đảm bảo an toàn.
   - **Heartbeat Timer**: Dùng `System.Windows.Forms.Timer` chu kỳ `250ms–300ms`:
     - Nếu xe đang chạy (`currentCmd != 'S'`), gửi lại lệnh hiện tại hoặc `/api/ping` để `SafetyService` trên ESP32 không kích hoạt Failsafe.
     - Định kỳ mỗi `500ms–1000ms` gọi `GetStatusAsync()` để cập nhật trạng thái kết nối lên giao diện.
   - **Giải phóng an toàn**: Khi form đóng (`FormClosing`) hoặc mất focus (`Deactivate`), tự động gửi `SendStopAsync()`.

---

## 6. Quy chuẩn code & Lộ trình triển khai

### 6.1. Quy chuẩn lập trình (theo `AGENTS.md`)
- Mỗi hàm chỉ đảm nhiệm **đúng 1 chức năng**, độ dài **không quá 20 dòng**.
- Trước mỗi hàm lớn bắt buộc có khối chú thích theo định dạng:
```cpp
/*===========================
Mô tả chức năng của hàm
=============================*/
```
- Không hardcode pin hay thông số Wi-Fi rải rác trong các service; lấy từ `AppConfig.h`.

### 6.2. Lộ trình thực hiện theo từng giai đoạn
- **Giai đoạn 1 — Tách Service lõi trên ESP32**:
  - Tạo `include/AppConfig.h`.
  - Tạo `WifiService`, `MotorService`, `SafetyService`, `HttpControlService`.
  - Refactor `src/main.cpp` sử dụng các service mới và nạp test qua `/cmd?c=F|B|L|R|S`.
- **Giai đoạn 2 — Hoàn thiện API & Kết nối WinForms**:
  - Bổ sung `TelemetryService` (`/api/status`, `/api/ping`, `/api/control`, `/api/stop`).
  - Viết `VehicleHttpService.cs` trên WinForms kết nối thử nghiệm với ESP32.
- **Giai đoạn 3 — Nâng cấp tự hành & Điều tốc**:
  - Thêm PWM (`ENA`, `ENB`) vào `MotorService` để điều chỉnh tốc độ từ WinForms.
  - Bổ sung `SensorService` (ví dụ cảm biến siêu âm HC-SR04) tích hợp vào `SafetyService` để tự động phanh khi gặp vật cản.
