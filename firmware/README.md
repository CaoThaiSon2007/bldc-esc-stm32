# Firmware chạy thử ESC BLDC (STM32F103C8T6)

Code để thử mạch lần đầu: đọc cảm biến → đo PWM → thử từng nhánh pha → quay motor **vòng hở**.
Vòng kín BEMF **chưa viết**; làm sau khi bước 4 bên dưới chạy ổn.

> **Trạng thái (20/12/2026):** build 0 lỗi trên STM32CubeIDE 2.2.0; phần điều khiển đã chạy trong mô phỏng motor; thanh ghi đã kiểm trên lõi Cortex-M3 giả lập. **Chưa chạy trên mạch thật.**

## 1. Mở và nạp

1. CubeIDE → **File → Import → General → Existing Projects into Workspace** → chọn thư mục `firmware` này. Không tick *Copy projects into workspace*.
2. Nối ST-LINK V2 với Blue Pill: `SWDIO`, `SWCLK`, `GND`. **Không nối dây 3,3 V của ST-LINK** khi board đã có nguồn.
3. Bấm **Build** (búa), rồi **Debug** → STM32 C/C++ Application → **Resume (F8)**.
4. Mở cửa sổ **Live Expressions**, gõ `esc` để xem mọi số đo khi đang chạy.

**Không đặt breakpoint, không bấm Pause khi motor đang quay.** Nếu lỡ dừng CPU, watchdog sẽ reset sau khoảng 50 ms và tắt FET.

## 2. Sửa trước khi chạy: `Core/Inc/esc_config.h`

| Tên | Nhập gì |
|---|---|
| `ISENSE_RL_OHM` | Giá trị đo bằng VOM của con trở 20 kΩ trên pad `C30` |
| `R_LOOP_OHM` | Điện trở dây–dây motor + khoảng 0,05 Ω (2 FET và dây). Mặc định 0,15 |
| `ESC_TEST_MODE` | Chế độ chạy, theo mục 3 |

## 3. Trình tự chạy thử

Làm đúng thứ tự, bước trước đạt mới sang bước sau. Luôn dùng nguồn lab có giới hạn dòng.

### Bước 1. `TEST_MODE_SENSOR` (mặc định, không bao giờ bật FET)

Nguồn 12 V / 0,3 A. Chưa cắm IR2113, chưa nối motor.

| Biến | Đạt khi |
|---|---|
| `esc.vbus_mv` | Lệch không quá 2 % so với VOM (lệch thì chỉnh `VBUS_MV_PER_CNT`) |
| `esc.state` | `ST_DISARMED`; nếu đứng ở `ST_BOOT` thì nguồn ngoài dải 11–26,5 V |
| `esc.adc_zero` | 0–60 |
| `esc.rc_us` | 1000 → 2000 khi vặn núm servo tester; về 0 khi rút dây |

**Hiệu chuẩn dòng:** mắc tải giữa 2 chân `C10` (12 Ω/25 W ≈ 1 A, rồi 4 Ω/50 W ≈ 3 A), nâng giới hạn nguồn lên 3,5 A. Mỗi lần chờ 2 s rồi ghi `esc.isense_cnt` và số ampe kế.
`ISENSE_MA_PER_CNT` = (I₂ − I₁) / (n₂ − n₁), tính bằng mA. Giá trị đúng khoảng 4,1 nếu trở là 20 kΩ.

### Bước 2. `TEST_MODE_COMPLEMENTARY` (không motor)

1. Chưa cắm IR2113: đo chân 10 (`HIN`) và 12 (`LIN`) trên đế `U1`–`U3`. Đạt: 20 kHz, 50 %, hai xung ngược nhau, cách nhau 1 µs.
2. Tắt nguồn, cắm IR2113, cấp 15 V / 0,3 A. Đo `GL` so với GND ≈ 11 V; `GH` trừ `Phase` ≈ 10–11 V (2 que đo, **mass que chỉ kẹp vào GND**).

Chế độ này không có bảo vệ dòng. Tuyệt đối không nối motor.

### Bước 3. `TEST_MODE_STATIC_STEP` (tải giả, không motor)

Nguồn 12 V / 1,5 A. Mắc trở 10 Ω/10 W (hoặc 47 Ω/5 W) giữa pha cần thử và GND. Để ga thấp nhất 1 s, rồi tăng ga.

| `esc.static_step` (sửa ngay trong Live Expressions) | Pha được băm PWM |
|---|---|
| 0, 1 | A |
| 2, 3 | B |
| 4, 5 | C |

Đạt: áp trung bình trên pha ≈ `esc.duty` × 12 V, FET không nóng. Thử đủ 3 pha.

### Bước 4. `TEST_MODE_OPEN_LOOP_ONLY` (motor, **không cánh quạt**)

Nguồn 12 V / 2 A, kẹp chặt motor xuống bàn.

1. Để ga thấp nhất ít nhất 1 s → LED gần như sáng liên tục (`ST_READY`).
2. Tăng ga chậm. Motor khựng nhẹ (gióng rotor, 0,23 s) rồi quay tới 714 RPM; ga hết cỡ là 2000 RPM.
3. Đang chạy ở ga từ giữa trở lên thì hạ hẳn về thấp nhất, đọc `esc.rpm_before` (tốc độ đặt) và `esc.rpm_coast` (tốc độ thật, đo từ BEMF).

Đạt: motor quay đều, và `rpm_coast` bằng 90–100 % `rpm_before` (ở ga thấp nhất motor hãm nhanh nên có thể đọc thiếu tới 25 %). Khi đó cả tầng công suất lẫn khối đo BEMF đều tốt.

**Motor kêu hoặc rung mà không quay quá 2 s thì hạ ga ngay.** Vòng hở không tự nhận ra kẹt rotor: theo mô phỏng, lúc đó dòng pha khoảng 7 A nhưng dòng bus chỉ 1,3 A nên bảo vệ không ngắt.

| Hiện tượng | Chỉnh |
|---|---|
| Giật rồi dừng | Tăng `I_BOOST_A` 3 → 4 → 5 |
| Chạy chậm được, tăng ga thì mất | Giảm `RPM_OL_ACCEL` 1000 → 500 |
| Motor/FET nóng nhanh | Giảm `I_BOOST_A` 3 → 2, kiểm lại `R_LOOP_OHM` |
| Quay ngược | Tắt nguồn, đổi 2 dây motor bất kỳ |

## 4. LED và mã lỗi

| LED `PC13` | Nghĩa |
|---|---|
| Nháy rất nhanh | `ST_BOOT`: chờ nguồn 11–26,5 V |
| Nháy chậm 1 Hz | `ST_DISARMED`: chờ ga thấp 1 s |
| Gần như sáng | `ST_READY` |
| Sáng hẳn | Đang chạy hoặc đang thả trôi |
| Nháy N lần rồi nghỉ | Lỗi N: 1 quá dòng · 2 quá áp · 3 thấp áp · 5 cảm biến dòng (kiểm trở 20 kΩ, phải reset) |

Mất tín hiệu ga (`fault = 4`) thì tắt FET và quay về `ST_DISARMED`. Lỗi 1–3: hạ ga về thấp nhất để xóa.

## 5. Cấu trúc code

| File | Nội dung |
|---|---|
| `Core/Inc/esc_config.h` | Mọi thông số cần chỉnh |
| `Core/Src/esc_control.c` | Máy trạng thái, vòng hở, bảo vệ. Không đụng thanh ghi |
| `Core/Src/hw_f103.c` | Cấu hình TIM1–4, ADC1+2, watchdog và các ngắt |
| `Core/Src/main.c` | Khởi tạo, xuất log CSV ra `PB10` (115200 8N1, tùy chọn, cần module USB-UART 3,3 V) |
| `sim/sim_main.c` | Mô phỏng trên máy tính |
| `Drivers/CMSIS`, `Startup/` | File gốc của ST và ARM, không sửa |

## 6. Mô phỏng (không cần mạch)

Biên dịch nguyên văn `esc_control.c` với mô hình mạch và motor:

```sh
gcc -O3 -ffast-math -DESC_TEST_MODE=3 -ICore/Inc sim/sim_main.c Core/Src/esc_control.c -o sim/sim.exe -lm
sim/sim.exe thr=1950 Vs=12            # ga 1950 us, nguồn 12 V, in ra CSV
sim/sim.exe q thr=1400 R=0.07         # q = chỉ in kết quả; R = điện trở mỗi pha
```

Kết quả với cấu hình hiện tại: 400/400 trường hợp ngẫu nhiên giữ được đồng bộ (R 35–80 mΩ, L 8–25 µH mỗi pha, ma sát 0,8–4 mN·m, nguồn 12–25,2 V). Dòng pha hiệu dụng tối đa 5,9 A, đỉnh 13 A; dòng bus tối đa 1 A.
L, quán tính và ma sát của A2212 là **giả định**, không có trong datasheet, nên số trên mạch thật có thể khác.
