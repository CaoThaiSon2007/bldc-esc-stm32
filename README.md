# ESC_HTDD: Mạch điều khiển động cơ BLDC 3 pha

Bài tập lớn môn **Hệ truyền động điện**, đề 8, ĐH Bách Khoa TP.HCM.

ESC (bộ nghịch lưu 3 pha) tự thiết kế để điều khiển động cơ BLDC **không cảm biến Hall** theo phương pháp **6-step sensorless**, bắt điểm cắt 0 của sức phản điện động (BEMF) **thuần bằng ADC** của STM32, không dùng comparator ngoài.

| Yêu cầu đề 8 | Giá trị |
|---|---|
| Cầu công suất | 6 MOSFET + gate driver rời |
| Điện áp vào | 12–24 VDC |
| Dòng ra | ≤ 3 A (tính trên dòng bus DC, thiết kế chạy tốt dải 3–5 A) |
| Vi điều khiển | Board phát triển (Blue Pill STM32F103C8T6) |
| An toàn | Bảo vệ đầu vào, quá dòng, thấp/quá áp, mất tín hiệu ga |

Động cơ thử nghiệm: **XXD A2212-1400KV** (outrunner, 14 cực / 7 cặp cực, định mức 2S–3S ≤ 12,6 V). Nghiệm thu chạy **không lắp cánh quạt**.

---

## Mục lục

1. [Sơ đồ khối](#1-sơ-đồ-khối)
2. [Linh kiện chính](#2-linh-kiện-chính)
3. [Mô tả từng khối](#3-mô-tả-từng-khối)
4. [Bản đồ chân STM32](#4-bản-đồ-chân-stm32)
5. [Firmware (kế hoạch)](#5-firmware-kế-hoạch)
6. [Trạng thái dự án](#6-trạng-thái-dự-án)
7. [Cấu trúc thư mục & cách mở](#7-cấu-trúc-thư-mục--cách-mở)
8. [Lưu ý an toàn khi thử mạch](#8-lưu-ý-an-toàn-khi-thử-mạch)
9. [Tham khảo](#9-tham-khảo)

---

## 1. Sơ đồ khối

```mermaid
flowchart TD
    subgraph IN["Nguồn vào & bảo vệ (12–24 VDC)"]
        direction LR
        J1["J1<br/>KF-5.08-2-V"] --> F1["F1<br/>Cầu chì chậm T4A"]
        F1 --> Q1["Q1 IRF4905S<br/>chống ngược cực"]
        Q1 --> BIN["BATT_IN<br/>TVS SMAJ28A"]
        BIN --> RS1["RS1 10 mΩ<br/>shunt high-side"]
        RS1 --> BATT["+BATT"]
    end

    subgraph POW["Tầng công suất"]
        direction LR
        CBUS["Tụ bus<br/>470 µF + 3×4,7 µF"] --> BRIDGE["Cầu 3 pha<br/>6× IRFZ44N"]
        BRIDGE --> J2["J2<br/>Phase A/B/C"]
        J2 --> MOTOR["Motor<br/>A2212-1400KV"]
    end

    subgraph AUX["Nguồn phụ"]
        direction LR
        BUCK["Buck XL4015E1"] --> V12["+12V (11,67 V)"]
        V12 --> LDO["LM7805 + SS34"]
        LDO --> V5["+5V"]
        V5 -->|"LDO Blue Pill"| V33["+3.3V"]
    end

    subgraph CTRL["Điều khiển & cảm biến"]
        direction LR
        INA["Khuếch đại dòng<br/>INA193 (gain 20)"] --> MCU["STM32F103C8T6<br/>Blue Pill"]
        VSENSE["Chia áp VSENSE"] --> MCU
        BEMF["Chia áp BEMF<br/>+ trung tính ảo"] --> MCU
        J3["J3 ga RC PWM"] --> MCU
        MCU -->|"HIN/LIN, /SD"| DRV["3× IR2113<br/>+ bootstrap"]
    end

    IN -->|"+BATT"| POW
    IN -->|"+BATT"| AUX
    AUX -->|"+12V, +3.3V"| CTRL
    CTRL -->|"Gate 6 FET"| POW
    POW -->|"Phase A/B/C"| CTRL
```

---

## 2. Linh kiện chính

| Khối | Linh kiện | Ghi chú |
|---|---|---|
| Đầu vào | Domino rút cắm KF-5.08-2-V, cầu chì chậm T4A 250 V (TE5), P-MOSFET IRF4905S + Zener BZX84C12, TVS SMAJ28A-E3/61 | Chống ngược cực sụt áp chỉ vài chục mV thay cho diode Schottky |
| Cầu nghịch lưu | 6 × IRFZ44N (TO-220, 55 V, 17,5 mΩ), ra động cơ qua domino KF-5.08-3-R | R gate 22 Ω, pull-down G–S 47 kΩ |
| Tụ bus | Panasonic FC 470 µF 35 V low-ESR + 100 nF + 3 × 4,7 µF 50 V (1206) sát cầu | |
| Gate driver | 3 × IR2113 (DIP-14), bootstrap UF4007 + 1 µF | IR2113 không có dead-time nội, dead-time tạo bằng TIM1 |
| Vi điều khiển | STM32F103C8T6 trên Blue Pill (72 MHz) | PWM từ TIM1, nạp qua ST-LINK V2 |
| Nguồn phụ | Buck XL4015E1 (+11,67 V), LM7805 + SS34B (+5 V), LDO 3,3 V có sẵn trên Blue Pill | Tải +12 V khoảng 85–130 mA |
| Đo dòng | Shunt RS1 10 mΩ 1 % 1 W (2512) high-side + INA193 (SOT-23-5, gain 20) | 0,20 V/A, thang đo lý thuyết ~16 A (giới hạn bởi mức bão hòa đầu ra INA193) |
| Báo nguồn | LED D8 (+12 V, R32 10 kΩ), LED D9 (+5 V, R33 1 kΩ) | |
| Đo điện áp | Chia áp 10 kΩ / 1 kΩ (1/11) + 100 nF | Đỉnh 2,29 V ở 25,2 V |
| Phản hồi BEMF | 3 cầu chia 10 kΩ / 1 kΩ + mạng sao 3 × 10 kΩ | Không gắn tụ lọc để không trễ pha điểm cắt 0 |
| Ga | Header 1×03 cho mạch test servo STV2.3 (RC PWM 50 Hz, 1–2 ms) | ESC cấp +5 V cho STV2.3 |

---

## 3. Mô tả từng khối

### 3.1. Nguồn vào & bảo vệ

`J1 → F1 (T4A) → Q1 (IRF4905S) → BATT_IN → RS1 → +BATT`

- **Cầu chì tác động chậm** chịu được dòng nạp tụ bus lúc cắm nguồn, cắt khi ngắn mạch hoặc chập MOSFET.
- **P-MOSFET chống ngược cực**: cắm đúng cực thì Q1 dẫn bão hòa (R<sub>DS(on)</sub> 20 mΩ); cắm ngược thì Q1 khóa. Zener 12 V giữa G–S kẹp V<sub>GS</sub> khi cấp 24 V.
- **TVS SMAJ28A** (V<sub>RWM</sub> 28 V, V<sub>C</sub> ≤ 45,4 V) xả xung quá áp khi cắm nóng hoặc khi năng lượng hồi về từ động cơ.

### 3.2. Đo dòng high-side

`BATT_IN → RS1 (10 mΩ) → +BATT`, khuếch đại bằng U7 INA193 (gain 20 V/V). Thiết kế gốc dùng INA186A3 + 2 mΩ, đổi sang INA193 do INA186 hết hàng tại TP.HCM; độ nhạy giữ nguyên 0,20 V/A.

Shunt đặt ở **phía dương** (giữa `BATT_IN` và `+BATT`) thay vì phía GND. Nhờ vậy toàn bộ mass của cầu công suất, IR2113 và STM32 nằm chung một mặt phẳng `GND`, tránh ground bounce làm nhiễu ADC BEMF và vượt giới hạn V<sub>SS</sub>–COM ±5 V của IR2113.

- INA193 đo vi sai 2 đầu shunt theo kiểu **Kelvin 4 dây** qua R29/R30.
- Lọc đầu vào: R29/R30 22 Ω + C28 100 nF vi sai, f<sub>3dB</sub> ≈ 36 kHz. Khi hàn nên dùng **10 Ω** (datasheet INA19x khuyến nghị trở nối tiếp ≤ 10 Ω để giảm sai số gain), f<sub>3dB</sub> khi đó ≈ 80 kHz.
- Đầu ra qua R31 1 kΩ + C30 100 nF (f<sub>3dB</sub> ≈ 1,6 kHz) vào `PA0`. INA193 cấp từ +3.3 V, tụ C29 100 nF.
- Tại 3 A: sụt áp shunt 30 mV, ra 0,60 V, tỏa nhiệt 0,09 W.
- Tùy chọn cho bản PCB sau (bản hiện tại **không có**): comparator LM393 so ngưỡng ~5 A nối vào `PB12 (TIM1_BKIN)` để phần cứng khóa PWM tức thì; khi đó `/SD` dời sang `PB5`.

### 3.3. Tầng công suất

| Pha | High-side | Low-side | Driver |
|---|---|---|---|
| A | Q3 | Q4 | U1 |
| B | Q5 | Q6 | U2 |
| C | Q7 | Q8 | U3 |

- Tại mỗi bước 6-step: 1 FET cao băm PWM, 1 FET thấp dẫn liên tục, pha còn lại thả nổi để đo BEMF.
- Ở 3 A / 24 V / 48 kHz, tổn hao ước tính ~0,51 W/FET, không cần tản nhiệt. Nếu thử tải > 5 A thì phải lắp tản nhiệt TO-220.
- **Tab TO-220 là cực Drain**: 3 FET cao chung `+BATT` (có thể chung tản nhiệt, cách ly với vỏ); 3 FET thấp có tab là Phase A/B/C nên **không được bắt chung một tản nhiệt trần**.

### 3.4. Nguồn phụ 3 tầng

| Rail | Nguồn tạo | Cấp cho |
|---|---|---|
| +12 V | Buck XL4015E1, L1 47 µH, diode SS34B, FB 10 kΩ / 1,2 kΩ → 11,67 V | VCC 3 × IR2113, anode diode bootstrap, đầu vào LM7805 |
| +5 V | LM7805 → Schottky SS34B | Chân 5V Blue Pill, chân 2 của J3 |
| +3.3 V | LDO trên Blue Pill | VDD 3 × IR2113, V+ của INA193, pull-up `/SD` |

- Phải có rail +12 V riêng vì gate IRFZ44N và VCC IR2113 không chịu được 24 V.
- XL4015E1 dùng P-MOSFET nội nên đạt duty 100 %: ngay cả khi cấp 12 V, rail vẫn giữ ~11,5–11,7 V. Sau sụt áp ~1 V trên UF4007, điện áp bootstrap còn ~10,7 V, trên ngưỡng UVLO V<sub>BSUV+</sub> max 9,7 V của IR2113.
- XL4015E1 chịu tối đa 40 V; TVS SMAJ28A kẹp xung thực tế ở ~36–39 V.
- SS34B chặn dòng ngược khi vừa cấp nguồn ESC vừa cắm USB-C / ST-LINK.

### 3.5. Gate driver & bootstrap

- Tụ bootstrap 1 µF nạp qua UF4007 mỗi khi FET thấp cùng pha dẫn, giữ V<sub>B</sub>–V<sub>S</sub> ≈ 11 V để lái FET cao. Vì vậy firmware giới hạn duty ≤ 95 %.
- Tụ VCC–COM của mỗi IR2113 nâng lên 10 µF + 100 nF (≥ 10 × tụ bootstrap, theo Infineon AN-978).
- `/SD` có pull-up 10 kΩ lên +3.3 V: MCU reset hoặc treo thì driver mặc định tắt.

### 3.6. Phản hồi BEMF & điện áp bus

- Mỗi pha qua cầu chia 10 kΩ / 1 kΩ ra `FBA/FBB/FBC`; mạng sao 3 × 10 kΩ tạo điểm trung tính ảo `FBCOMMON`.
- Khi tính cả tải mạng sao:
  - V<sub>FBCOMMON</sub> = V̄ / 11
  - V<sub>FBx</sub> − V<sub>FBCOMMON</sub> = (V<sub>x</sub> − V̄) / 12, tức ~9,7 mV/count ADC quy về pha.
- Trở kháng nguồn ~859 Ω (FBx) và ~3,64 kΩ (FBCOMMON), đều dưới giới hạn ~7 kΩ của ADC STM32F103 khi lấy mẫu 7,5 chu kỳ ở 12 MHz.
- `VSENSE` (1/11) dùng cho UVP/OVP và giới hạn duty D<sub>max</sub> = min(0,95; 12,6 / V<sub>BUS</sub>) để motor 3S không bị quá áp khi chạy 24 V.

---

## 4. Bản đồ chân STM32

| Chân | Net | Ngoại vi | Chức năng |
|---|---|---|---|
| PA8 / PA9 / PA10 | `HINA` / `HINB` / `HINC` | TIM1_CH1–3 | PWM FET cao pha A/B/C |
| PB13 / PB14 / PB15 | `LINA` / `LINB` / `LINC` | TIM1_CH1N–3N | Điều khiển FET thấp pha A/B/C |
| PB12 | `/SD` | GPIO (mặc định HIGH = tắt) | Ngắt khẩn cả 3 IR2113 |
| PA0 | `ISENSE` | ADC_IN0 | Dòng bus từ INA193 |
| PA1 | `VSENSE` | ADC_IN1 | Điện áp bus |
| PA2 | `FBCOMMON` | ADC_IN2 | Điểm trung tính ảo |
| PA3 / PA4 / PA5 | `FBA` / `FBB` / `FBC` | ADC_IN3–5 | Điện áp pha thả nổi |

> Bản đồ chân ADC trên lấy theo schematic/PCB đã đặt mạch (03/12/2026). Kênh nào đọc bằng ADC1, kênh nào bằng ADC2 do firmware chọn khi cấu hình chế độ Dual Simultaneous (PA0–PA5 đều dùng được cho cả hai ADC).
| PB6 | `THROTTLE` | TIM4_CH1 (chân FT, chịu 5 V) | Đọc xung RC PWM từ J3 |
| PA11 / PA12 | USB | USB CDC | Telemetry qua cổng Type-C của Blue Pill |
| PC13 | LED | GPIO | Báo trạng thái / mã lỗi |

Các chân không dùng của Blue Pill được gắn cờ No-Connect trong schematic.

---

## 5. Firmware (kế hoạch)

Firmware **chưa viết**; sẽ triển khai sau khi hàn xong PCB. Các firmware mở có sẵn không dùng được cho mạch này:

| Firmware | Lý do không dùng |
|---|---|
| AM32 | Không hỗ trợ STM32F103, cần comparator nội/ngoài |
| VESC | Yêu cầu STM32F4 và đo dòng từng pha |
| SimpleFOC | Thiết kế cho FOC có cảm biến góc hoặc đo dòng pha |
| ST X-CUBE-MCSDK 6.x | Đã ngừng hỗ trợ STM32F103 |

Công cụ: **STM32CubeIDE** (HAL để khởi tạo, LL / thanh ghi trong ngắt ADC/TIM).

### 5.1. Kiến trúc

| Ngoại vi | Vai trò |
|---|---|
| TIM1 | PWM `H-PWM / L-ON`, 2 dải tần 20 kHz (khởi động, tốc độ thấp) ↔ 48 kHz (tốc độ cao); dead-time 1 µs; kênh ẩn CH4 kích ADC |
| ADC1 + ADC2 | Dual Injected Simultaneous, 2 rank: (pha thả nổi, FBCOMMON) rồi (ISENSE, VSENSE), lấy mẫu giữa xung ON |
| TIM2 | Đếm 1 µs: ghi dấu thời gian, nội suy tuyến tính điểm cắt 0, hẹn chuyển bước sau 30° điện |
| TIM3 | Vòng 1 kHz: lọc VSENSE/ISENSE, tính D<sub>max</sub>, kiểm tra bảo vệ, telemetry |
| TIM4 | PWM Input đọc độ rộng xung ga trên PB6 |

Debounce và hysteresis điểm cắt 0 thay đổi theo tốc độ (N = 3 → 2 → 1 mẫu). Duty khởi động tính theo điện áp bus thực đo (D = I<sub>target</sub>·R<sub>LL</sub> / V<sub>BUS</sub>), vì ở `H-PWM / L-ON` dòng bus chỉ ≈ D × dòng pha nên shunt không thấy được dòng pha lớn ở duty thấp.

### 5.2. Máy trạng thái

```mermaid
flowchart TD
    BOOT["BOOT<br/>/SD = HIGH, MOE = 0"]
    DISARMED["DISARMED"]
    READY["READY<br/>6 FET tắt, chờ ga"]

    subgraph RUN["Khởi động & chạy"]
        direction LR
        PRE["PRECHARGE<br/>nạp bootstrap tuần tự<br/>Q4 → Q6 → Q8"]
        ALIGN["ALIGN<br/>gióng rotor"]
        OPEN["OPEN_LOOP<br/>ramp tốc độ"]
        CLOSED["CLOSED_LOOP<br/>bám BEMF"]
        PRE --> ALIGN --> OPEN -->|"T60 ≤ 0,6–0,8 ms"| CLOSED
    end

    COAST["COASTING<br/>thả nổi, chờ rotor dừng"]
    FAULT["FAULT<br/>MOE = 0, /SD = HIGH"]

    BOOT -->|"V_BUS hợp lệ"| DISARMED
    DISARMED -->|"ga min ≥ 1 s"| READY
    READY -->|"T_on > 1100 µs"| RUN
    RUN -->|"T_on ≤ 1080 µs"| COAST
    COAST -->|"BEMF ≈ 0 ≥ 200 ms"| READY
    RUN -->|"lỗi"| FAULT
    FAULT -->|"hạ ga, xóa lỗi"| DISARMED
```

Trạng thái `COASTING` tránh việc nạp bootstrap khi rotor còn quay trớn: bật FET thấp lúc đó sẽ ngắn mạch 3 pha động cơ, dòng hãm không đi qua shunt nên bảo vệ quá dòng không thấy.

### 5.3. Ngưỡng bảo vệ

| Bảo vệ | Ngưỡng | Hành động |
|---|---|---|
| Giới hạn duty | D<sub>max</sub> = min(0,95; 12,6 / V<sub>BUS</sub>), ~52 % ở 24 V | Kẹp duty liên tục |
| Quá dòng mềm | I<sub>BUS</sub> > 4,0 A (chỉnh được 3,5–5,0 A) hoặc dòng pha ước lượng > 8 A | Giảm duty |
| Quá dòng cứng | I<sub>BUS</sub> > 5,5 A hoặc dòng pha ước lượng > 10 A trong 3–5 ms | FAULT |
| Thấp áp | V<sub>BUS</sub> < 11,0 V trong 50 ms | FAULT |
| Quá áp | V<sub>BUS</sub> > 26,5 V | FAULT |
| Kẹt rotor / mất đồng bộ | Không bắt được điểm cắt 0 quá 50 ms | FAULT |
| Mất tín hiệu ga | Không có xung trên PB6 quá 200 ms | Tắt PWM, về DISARMED |

Telemetry xuất dạng CSV qua USB CDC mỗi 50–100 ms (`t_ms, state, vbus_mV, ibus_mA, ipha_est_mA, throttle_pct, duty_pct, pwm_khz, rpm, fault`) để vẽ đồ thị cho báo cáo.

---

## 6. Trạng thái dự án

**Schematic**

- [x] Khối nguồn vào & bảo vệ (J1, F1, Q1, D4, R25, D5)
- [x] Cầu 3 pha, 3 × IR2113, mạng BEMF và VSENSE (trở dưới đã đổi 2,2 kΩ → 1 kΩ)
- [x] J2 (motor), J3 (ga, có R26 1 kΩ vào PB6), pull-up `/SD` R27 10 kΩ
- [x] Tách rail `+12V` khỏi `+BATT` cho VCC IR2113 và diode bootstrap; gộp `PGND` vào `GND`; bỏ shunt low-side cũ
- [x] Gán footprint cho toàn bộ linh kiện hiện có, gắn No-Connect chân Blue Pill thừa
- [x] Buck XL4015E1 tạo +12 V; nâng tụ VCC IR2113 lên 10 µF + 100 nF
- [x] 3 tụ gốm 4,7 µF 50 V sát cầu (C14–C16)
- [x] LM7805 + SS34B tạo +5 V cho Blue Pill (P0-2)
- [x] Shunt RS1 10 mΩ + INA193 đo dòng high-side, nối `BATT_IN` sang `+BATT` (P0-3)
- [x] LED báo nguồn D8/D9, đủ 5 `PWR_FLAG`
- [x] ERC sạch: 0 lỗi, 0 cảnh báo

**PCB (bản 1)**

- [x] Xuất BOM chốt, mua linh kiện
- [x] Vẽ PCB 2 lớp 90 × 100 mm: đổ `GND` cả 2 lớp, vùng đồng `+BATT` và `Phase A/B/C`, 4 lỗ M3
- [x] DRC 0 lỗi (còn 115 cảnh báo silkscreen), PCB khớp schematic, không còn chân chưa nối
- [x] Xuất gerber và đặt mạch (03/12/2026)
- [ ] Hàn tay, kiểm tra nguội và nguồn phụ
- [ ] Viết firmware, bring-up từng bước (ngoại vi → vòng hở → vòng kín 12 V → nghiệm thu 12 V / 24 V)

**Điểm cần lưu ý ở PCB bản 1** (mạch vẫn chạy được, bù khi hàn):

| Vấn đề | Xử lý khi hàn | Sửa ở bản PCB sau |
|---|---|---|
| 3 × IR2113 nằm hàng trên, xa cột FET: dây gate dài (GLA ≈ 84 mm, GHA ≈ 60 mm, GLB ≈ 51 mm) | Giữ R gate 22 Ω; nếu scope thấy gate dao động thì tăng R1–R6 lên 33–47 Ω. Giữ dead-time 1 µs | Đặt mỗi IR2113 sát cặp FET, HO/LO → gate < 15 mm, dây VS đi sát HO |
| Tụ bus C10, C14–C16 cách cột FET 12–20 mm | Hàn thêm mỗi pha 1 tụ gốm 1–4,7 µF 50 V ở mặt dưới, nối chân Drain FET cao ↔ Source FET thấp | Mỗi nhánh pha 1 tụ 4,7 µF sát FET |
| R29/R30 lọc vào INA193 là 22 Ω | Hàn 10 Ω (cùng footprint 0805) | Đổi value trong schematic |
| Tụ ra buck C19 cách L1 ≈ 17 mm | Không cần | Kéo C19 sát L1/D6, lấy FB tại tụ ra |
| Silkscreen đè nhau (D6/C10, R4/R20, R2/R18, C11/C14) | Đối chiếu vị trí khi hàn | Dời chữ |
| TVS D5 SMAJ28A một chiều | Vạch cathode hướng về `BATT_IN`; hàn ngược sẽ đứt F1 ngay khi cấp nguồn | — |

---

## 7. Cấu trúc thư mục & cách mở

```
ESC.kicad_pro         project KiCad
ESC.kicad_sch         sơ đồ nguyên lý
ESC.kicad_pcb         mạch in 2 lớp 90 × 100 mm (bản 1, đã đặt mạch 03/12/2026)
sym-lib-table         khai báo thư viện symbol của project
fp-lib-table          khai báo thư viện footprint của project
libs/BluePill_KiCad/  symbol + footprint Blue Pill tự tạo (xem README.txt bên trong)
```

Thư viện Blue Pill được tham chiếu bằng `${KIPRJMOD}`, nên clone về là mở được, không cần cài thêm.

Cần **KiCad 10.0** trở lên. Mở `ESC.kicad_pro`.

Kiểm tra bằng dòng lệnh:

```sh
kicad-cli sch erc ESC.kicad_sch
kicad-cli sch export netlist ESC.kicad_sch -o ESC.net
kicad-cli sch export bom ESC.kicad_sch -o bom.csv
kicad-cli pcb drc --schematic-parity ESC.kicad_pcb
```

Gerber không lưu trong repo (`.gitignore` loại `gerbers/`, `*.gbr`, `*.drl`); xuất lại từ `ESC.kicad_pcb` khi cần.

---

## 8. Lưu ý an toàn khi thử mạch

> [!CAUTION]
> Hàn và kiểm tra **từng khối** trước khi cấp nguồn cho cả mạch. Chưa cắm Blue Pill, IR2113 và motor cho đến khi các rail +12 V và +5 V đo đúng.

- Cấp nguồn lần đầu bằng **nguồn lab có giới hạn dòng** (12 V, 0,2–0,3 A), theo thứ tự:
  1. Khối vào (J1, F1, Q1, D4, D5) → đo `+BATT`.
  2. Buck XL4015 → đo `+12V` ≈ 11,6 V.
  3. LM7805 + D7 → đo `+5V`, rồi mới cắm Blue Pill.
  4. Hàn đế DIP-14 trước, cắm IR2113 sau khi các rail đúng.
- Chạy motor lần đầu ở 12 V, duty thấp, giới hạn dòng nguồn 1–2 A; ổn định rồi mới lên 24 V.
- Kiểm tra dead-time bằng chế độ test complementary riêng trước khi nối motor.
- Khi đo gate phía cao bằng dao động ký, **không kẹp mass que đo vào Phase**; kẹp mass vào GND bo mạch và dùng phép trừ CH1 − CH2.
- Đo điện trở dây–dây R<sub>LL</sub> của motor trước khi chạy khởi động, nhập vào cấu hình firmware.
- Nếu dùng pin: ưu tiên pack 4S 18650 có BMS (12,8–16,8 V). Pack 3S khi vơi có thể làm V<sub>BS</sub> chạm ngưỡng UVLO của IR2113.

---

## 9. Tham khảo

- Thiết kế dựa trên nguyên mẫu **OpenESC-30x30** (OpenDrone), rút gọn còn 1 động cơ và đổi sang linh kiện hàn tay.
- Mã mẫu cùng kiến trúc: [avislab/STM32F103 – Example_BLDC_Sensorless](https://github.com/avislab/STM32F103/tree/master/STM32F103/Example_BLDC_Sensorless)

Datasheet:

- [IR2110/IR2113 (PD60147)](https://docs.rs-online.com/7ee1/0900766b80a19e85.pdf) · [Infineon AN-978](https://www.infineon.com/dgdl/Infineon-ApplicationNote_HV_Floating_MOS_Gate_Drivers-ApplicationNotes-v01_00-EN.pdf)
- [IRFZ44NPbF](https://www.infineon.com/dgdl/irfz44npbf.pdf?fileId=5546d462533600a40153563b3a9f220d)
- [UF4001–UF4007](https://www.vishay.com/docs/88755/uf4001.pdf)
- [XL4015E1](https://www.alldatasheet.com/datasheet-pdf/view/1134362/XLSEMI/XL4015E1.html)
- [INA193–INA198 (SBOS307)](https://www.ti.com/lit/ds/symlink/ina193.pdf) · [INA186](https://www.ti.com/lit/ds/symlink/ina186.pdf) (thiết kế gốc)
- [LM393](https://www.ti.com/lit/ds/symlink/lm393.pdf)
- [L78 / L7805](https://www.st.com/resource/en/datasheet/l78.pdf)
- [STM32F103C8 (DS5319)](https://www.st.com/resource/en/datasheet/stm32f103c8.pdf)
- [SS32–SS36 (SS34)](https://www.vishay.com/docs/88751/ss32.pdf)
