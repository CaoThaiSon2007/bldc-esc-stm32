# ESC_HTDD: Mạch điều khiển động cơ BLDC 3 pha

Bài tập lớn môn **Hệ truyền động điện (ME-2179)**, Đề 8, ĐH Bách Khoa TP.HCM (HCMUT).

ESC (bộ nghịch lưu 3 pha) tự thiết kế để điều khiển động cơ BLDC **không cảm biến Hall** theo phương pháp **6-step sensorless**, bắt điểm cắt 0 của sức phản điện động (BEMF) **thuần bằng ADC** của STM32, không dùng comparator ngoài.

| Yêu cầu Đề 8 | Thông số thiết kế |
|---|---|
| Cầu công suất | 6 MOSFET `IRFZ44N` + 3 gate driver rời `IR2113` |
| Điện áp vào | 12–24 VDC (biên trên 25,2 V ứng với pin 6S sạc đầy) |
| Dòng ra | ≤ 3 A (tính trên dòng bus DC đầu vào; thiết kế chịu tốt dải 3–5 A) |
| Vi điều khiển | Board phát triển rời **Blue Pill `STM32F103C8T6`** (72 MHz) |
| An toàn | Cầu chì chậm, chống ngược cực, TVS quá áp, OCP/OVP/UVP, mất ga, watchdog |

Động cơ thử nghiệm: **XXD A2212-1400KV** (outrunner, 12 rãnh – 14 cực / 7 cặp cực, định mức 2S–3S ≤ 12,6 V). Nghiệm thu chạy **không lắp cánh quạt**.

---

## Mục lục

1. [Hình ảnh mạch](#1-hình-ảnh-mạch)
2. [Sơ đồ khối](#2-sơ-đồ-khối)
3. [Linh kiện chính](#3-linh-kiện-chính)
4. [Mô tả từng khối](#4-mô-tả-từng-khối)
5. [Bản đồ chân STM32](#5-bản-đồ-chân-stm32)
6. [Firmware](#6-firmware)
7. [Trạng thái dự án](#7-trạng-thái-dự-án)
8. [Cấu trúc thư mục & cách mở](#8-cấu-trúc-thư-mục--cách-mở)
9. [Lưu ý an toàn khi thử mạch](#9-lưu-ý-an-toàn-khi-thử-mạch)
10. [Tham khảo](#10-tham-khảo)

---

## 1. Hình ảnh mạch

### Mạch thực tế đã hàn & kiểm tra nguồn phụ

<p align="center">
  <img src="images/board_assembled.jpg" alt="Board ESC BLDC 3 pha thực tế đã hàn và cấp nguồn kiểm tra" width="540" />
</p>

<p align="center">
  <em>PCB bản 1 (90 × 100 mm) sau khi hàn linh kiện và cấp nguồn lab kiểm tra rail phụ: LED đỏ <code>D8</code> (+11,67 V), LED xanh dương <code>D9</code> (+5 V) và LED nguồn trên Blue Pill sáng ổn định; 3 đế DIP-14 phía trên chờ cắm <code>IR2113</code> sau khi hoàn tất kiểm tra PWM/dead-time.</em>
</p>

### Bố cục mạch in PCB 2 lớp (90 × 100 mm)

<table>
  <tr>
    <td align="center" width="50%">
      <img src="images/pcb_top.png" alt="PCB mặt trên F.Cu" />
      <br />
      <sub><b>Mặt trên (F.Cu):</b> Đế 3×IR2113 & bootstrap (trên), cầu 6 MOSFET & domino J2 (phải), Buck XL4015 & tụ bus (giữa), nguồn vào J1/F1/Q1/RS1/U7 (dưới), Blue Pill & header ga J3 (trái).</sub>
    </td>
    <td align="center" width="50%">
      <img src="images/pcb_bottom.png" alt="PCB mặt dưới B.Cu" />
      <br />
      <sub><b>Mặt dưới (B.Cu):</b> Mặt phẳng đồng <code>GND</code> phủ kín, ổn áp 5 V <code>U6</code> (<code>L7805ACD2T</code>), tụ decoupling sát chân đế <code>U1–U3</code> và 3 trở kéo mass BEMF <code>R9/R12/R15</code>.</sub>
    </td>
  </tr>
</table>

### Sơ đồ nguyên lý (Schematic)

![Sơ đồ nguyên lý mạch ESC BLDC 3 pha](images/schematic.png)

> **Lưu ý đối chiếu bản hàn thực tế so với schematic gốc:** file `ESC.kicad_sch` vẫn giữ ký hiệu gốc `INA193` (`U7`) và `LM7805` (`U6`) khi đặt mạch. Do linh kiện gốc hết hàng, board thực tế hàn thay thế tương thích 100% chân: **`U7 = INA169`** (chữ in `A69`, tách từ module GY-169) kèm **`R_L = 20 kΩ`** hàn chồng lên 2 pad **`C30 = 4,7 nF`**, và **`U6 = L7805ACD2T`** (ST, ±2 %).

---

## 2. Sơ đồ khối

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

    subgraph AUX["Nguồn phụ 3 tầng"]
        direction LR
        BUCK["Buck XL4015E1"] --> V12["+12V (11,67 V)"]
        V12 --> LDO["L7805ACD2T + SS34B"]
        LDO --> V5["+5V"]
        V5 -->|"LDO Blue Pill"| V33["+3.3V"]
    end

    subgraph CTRL["Điều khiển & cảm biến"]
        direction LR
        INA["Đo dòng INA169<br/>+ R_L 20 kΩ // C30 4,7 nF"] --> MCU["STM32F103C8T6<br/>Blue Pill"]
        VSENSE["Chia áp VSENSE (1/11)"] --> MCU
        BEMF["Chia áp BEMF<br/>+ trung tính ảo (1/12)"] --> MCU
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

## 3. Linh kiện chính

| Khối | Linh kiện | Ghi chú |
|---|---|---|
| Đầu vào | Domino rút cắm `KF-5.08-2-V`, cầu chì chậm `T4A 250 V` (TE5), P-MOSFET `IRF4905S` + Zener `BZX84C12V`, TVS `SMAJ28A-E3/61` | Chống ngược cực sụt áp chỉ vài chục mV thay cho diode Schottky |
| Cầu nghịch lưu | 6 × `IRFZ44N` (TO-220, 55 V, 17,5 mΩ), ra động cơ qua domino `KF-5.08-3-R` | R gate 22 Ω, pull-down G–S 47 kΩ |
| Tụ bus | Panasonic FC 470 µF 35 V low-ESR + 100 nF + 3 × 4,7 µF 50 V (1206) sát cầu | |
| Gate driver | 3 × `IR2113` (DIP-14, lắp trên đế), bootstrap `UF4007` + 1 µF | `IR2113` không có dead-time nội; dead-time tạo bằng `TIM1` |
| Vi điều khiển | `STM32F103C8T6` trên Blue Pill (HSE 8 MHz → 72 MHz, cắm rào cái) | PWM từ `TIM1`, nạp/debug qua `ST-LINK V2` |
| Nguồn phụ | Buck `XL4015E1` (+11,67 V), LDO `L7805ACD2T` + `SS34B` (+5 V), LDO 3,3 V có sẵn trên Blue Pill | Tải +12 V khoảng 60–130 mA (`U6` trùng chân `LM7805` trên schematic) |
| Đo dòng | Shunt `RS1` 10 mΩ 1 % 1 W (2512) high-side + **`U7 INA169`** (chữ in `A69`, SOT-23-5) + **`R_L = 20 kΩ`** // **`C30 = 4,7 nF`** | Độ nhạy thực tế `0,1957 V/A` (`4,118 mA/count`), trần ngõ ra ≈ 2,1 V (dải tuyến tính ≈ 10 A) |
| Báo nguồn | LED đỏ `D8` (+12 V, `R32` 10 kΩ), LED xanh dương `D9` (+5 V, `R33` 1 kΩ) | |
| Đo điện áp | Cầu chia áp `R23` 10 kΩ / `R24` 1 kΩ (1/11) + `C13` 100 nF | Đỉnh 2,29 V tại 25,2 V (`8,864 mV/count`) |
| Phản hồi BEMF | 3 cầu chia 10 kΩ / 1 kΩ + mạng sao 3 × 10 kΩ (`FBCOMMON`) | Không gắn tụ lọc để không trễ pha điểm cắt 0 |
| Tín hiệu ga | Header 1×03 `J3` cho mạch test servo `STV2.3` (RC PWM 50 Hz, 1–2 ms) | Board ESC tự cấp +5 V cho `STV2.3` qua chân 2 |

---

## 4. Mô tả từng khối

### 4.1. Nguồn vào & bảo vệ

`J1 → F1 (T4A) → Q1 (IRF4905S) → /BATT_IN → RS1 → +BATT`

- **Cầu chì tác động chậm (`T4A`)** chịu được dòng nạp tụ bus lúc cắm nguồn, cắt khi ngắn mạch hoặc chập MOSFET.
- **P-MOSFET chống ngược cực (`Q1`)**: cắm đúng cực thì `Q1` dẫn bão hòa (R<sub>DS(on)</sub> ≈ 20 mΩ); cắm ngược thì `Q1` khóa. Zener 12 V (`D4`) + `R25` 10 kΩ giữa G–S kẹp V<sub>GS</sub> an toàn khi cấp 24 V.
- **TVS 1 chiều `SMAJ28A` (`D5`)** (V<sub>RWM</sub> = 28 V, V<sub>C</sub> ≤ 45,4 V) xả xung quá áp khi cắm nóng hoặc năng lượng hồi về từ động cơ.

### 4.2. Đo dòng high-side (`RS1` + `U7 INA169`)

`/BATT_IN → RS1 (10 mΩ) → +BATT`, khuếch đại bằng **`U7 INA169`** (datasheet TI SBOS181F, chip tách từ module GY-169, chữ in `A69`, trùng 100 % sơ đồ chân SOT-23-5 của `INA193` trên schematic).

Shunt đặt ở **phía dương** (giữa `/BATT_IN` và `+BATT`) thay vì phía GND. Nhờ vậy toàn bộ mass của cầu công suất, `IR2113` và `STM32` nằm chung một mặt phẳng `GND` duy nhất, tránh ground bounce làm nhiễu ADC BEMF và tránh vượt giới hạn V<sub>SS</sub>–COM ±5 V của `IR2113`.

- **Đo Kelvin 4 dây & lọc vào:** `R29`/`R30` (22 Ω) + `C28` (100 nF) lọc vi sai đầu vào. Do `INA169` có trở nội 1 kΩ ở chân vào (g<sub>m</sub> = 1000 µA/V), `R29` = 22 Ω làm giảm hệ số khoảng 2,15 %; còn `R31` = 1 kΩ mắc nối tiếp ngõ ra nguồn dòng nên không đổi hệ số.
- **Tầng chuyển dòng–áp đầu ra:** hàn chồng trở tải **`R_L = 20 kΩ`** trực tiếp lên 2 pad **`C30 = 4,7 nF`** (đổi từ 100 nF gốc để giữ hằng số thời gian lọc τ = R<sub>L</sub>C<sub>30</sub> ≈ 94 µs, f<sub>−3dB</sub> ≈ 1,69 kHz, đồng thời gấp ~590 lần tụ lấy mẫu nội 8 pF của ADC STM32).
- **Hàm truyền thực tế vào `PA0`:**
  - V<sub>PA0</sub> / I<sub>BUS</sub> = 0,01 × 20 000 / (1000 + 22) ≈ **0,1957 V/A** → **4,118 mA/count** (ADC 12-bit, 3,3 V). Cần đo thực tế `R_L` bằng VOM và nhập vào `ISENSE_RL_OHM` trong `esc_config.h`.
  - Tại 3 A: sụt áp shunt 30 mV, ra ≈ 0,59 V, tỏa nhiệt trên shunt 0,09 W.
  - Trần ngõ ra `INA169` là V<sub>+</sub> − 1,2 V ≈ 2,1 V → dải đo tuyến tính đến ≈ 10 A. Ngưỡng điện áp đồng pha V<sub>CM</sub> ≥ 2,7 V nên việc đo điểm 0 (`adc_zero`) chỉ thực hiện sau khi V<sub>BUS</sub> đã lên vùng làm việc ổn định (≥ 11 V); nếu mối hàn `R_L` bị hở thì áp `PA0` vọt lên sát trần và firmware bắt lỗi `FLT_ISENSE`.
- *Ghi chú mở rộng cho bản PCB sau:* bản hiện tại chưa có comparator phần cứng (toàn bộ bảo vệ quá dòng chạy bằng phần mềm qua `PA0` và khóa `/SD` trên `PB12`).

### 4.3. Tầng công suất

| Pha | High-side | Low-side | Driver |
|---|---|---|---|
| A | `Q3` | `Q4` | `U1` |
| B | `Q5` | `Q6` | `U2` |
| C | `Q7` | `Q8` | `U3` |

- Tại mỗi bước 6-step (`H-PWM / L-ON`): 1 FET cao băm PWM, 1 FET thấp dẫn liên tục, pha còn lại thả nổi để đo BEMF.
- Ở 3 A / 24 V, tổn hao ước tính < 0,55 W/FET, chạy không cánh quạt không cần tản nhiệt. Nếu thử tải > 5 A thì phải lắp tản nhiệt TO-220.
- **Tab TO-220 là cực Drain:** 3 FET cao chung `+BATT` (có thể chung tản nhiệt nhưng cách ly với vỏ); 3 FET thấp có tab là `Phase A/B/C` nên **tuyệt đối không bắt chung một thanh tản nhiệt trần**.

### 4.4. Nguồn phụ 3 tầng

| Rail | Nguồn tạo | Cấp cho |
|---|---|---|
| `+12V` | Buck `XL4015E1`, `L1` 47 µH, `D6` SS34, FB 10 kΩ / 1,2 kΩ → **11,67 V** | `VCC` 3 × `IR2113`, anode diode bootstrap, đầu vào `U6`, LED đỏ `D8` |
| `+5V` | LDO `L7805ACD2T` → Schottky `D7` `SS34B` (~4,6–4,9 V sau diode) | Chân `5V` Blue Pill, chân 2 của `J3`, LED xanh dương `D9` |
| `+3.3V` | LDO có sẵn trên Blue Pill | `VDD` 3 × `IR2113`, `V+` của `INA169`, pull-up `/SD` (`R27`) |

- Phải có rail `+12V` riêng vì gate `IRFZ44N` và `VCC` `IR2113` không chịu được 24 V.
- `XL4015E1` dùng P-MOSFET nội nên đạt duty 100 %: ngay cả khi cấp 12 V, rail vẫn giữ ~11,5–11,7 V. Sau sụt áp ~1 V trên `UF4007`, áp tụ bootstrap còn ~10,7 V, trên ngưỡng UVLO V<sub>BSUV+,max</sub> = 9,7 V của `IR2113`.
- `D7` (`SS34B`) chặn dòng ngược khi vừa cấp nguồn ESC vừa cắm cáp USB-C / `ST-LINK`.

### 4.5. Gate driver & bootstrap

- Tụ bootstrap 1 µF (`C2`/`C5`/`C8`) nạp qua `UF4007` (`D1`–`D3`) mỗi khi nút `Phase` kéo về GND, giữ V<sub>B</sub>−V<sub>S</sub> ≈ 10,7 V để lái FET cao. Firmware có bước `ST_PRECHARGE` nạp sẵn tụ trước khi khởi động và kẹp duty tối đa ≤ 95 %.
- Tụ `VCC–COM` của mỗi `IR2113` gồm 10 µF + 100 nF (≥ 10 × tụ bootstrap, theo Infineon AN-978).
- `/SD` có pull-up `R27` 10 kΩ lên `+3.3V`: khi MCU reset, treo hoặc đang khởi động `SystemInit()`, cả 3 driver mặc định bị khóa tắt an toàn.

### 4.6. Phản hồi BEMF & điện áp bus

- Mỗi pha qua cầu chia 10 kΩ / 1 kΩ (1 %) ra `FBA`/`FBB`/`FBC`; mạng sao 3 × 10 kΩ (1 %) tạo điểm trung tính ảo `FBCOMMON`. Cả 4 đường không gắn tụ lọc.
- Khi tính đầy đủ hiệu ứng tải của mạng sao:
  - V<sub>FBCOMMON</sub> = V̄ / 11
  - V<sub>FBx</sub> − V<sub>FBCOMMON</sub> = (V<sub>x</sub> − V̄) / 12, tức **~9,67 mV/count** ADC quy về điện áp pha.
- Trở kháng nguồn Thevenin ~859 Ω (`FBx`) và ~3,64 kΩ (`FBCOMMON`), dưới giới hạn ~7,05 kΩ của ADC `STM32F103` khi lấy mẫu 7,5 chu kỳ ở `ADCCLK = 12 MHz`.
- `VSENSE` (1/11) dùng cho UVP/OVP và giới hạn duty D<sub>max</sub> = min(0,95; 12,6 / V<sub>BUS</sub>) để motor 3S không bị quá áp khi chạy nguồn 24 V.

---

## 5. Bản đồ chân STM32

| Chân | Net | Ngoại vi | Chức năng |
|---|---|---|---|
| `PA8` / `PA9` / `PA10` | `HINA` / `HINB` / `HINC` | `TIM1_CH1–3` | PWM FET cao pha A/B/C (`HIGH` = mở) |
| `PB13` / `PB14` / `PB15` | `LINA` / `LINB` / `LINC` | `TIM1_CH1N–3N` | Điều khiển FET thấp pha A/B/C (`HIGH` = mở) |
| `PB12` | `/SD` | GPIO Out (`R27` pull-up) | Ngắt khẩn cả 3 `IR2113` (`HIGH` = khóa tắt, `LOW` = cho phép) |
| `PA0` | `ISENSE` | `ADC12_IN0` | Dòng bus từ `INA169` (`0,1957 V/A`, trần ≈ 2,1 V) |
| `PA1` | `VSENSE` | `ADC12_IN1` | Điện áp bus (`1/11`, 25,2 V → 2,29 V) |
| `PA2` | `FBCOMMON` | `ADC12_IN2` | Điểm trung tính ảo (V̄ / 11) |
| `PA3` / `PA4` / `PA5` | `FBA` / `FBB` / `FBC` | `ADC12_IN3–5` | Điện áp chia 3 pha đo BEMF (vi sai 1/12 so với `FBCOMMON`) |
| `PB6` | `THROTTLE` | `TIM4_CH1` (chân FT, chịu 5 V) | Đọc độ rộng xung RC PWM 50 Hz (1–2 ms) từ `J3` |
| `PB10` | *(header BP)* | `USART3_TX` (115200 8N1) | Xuất log CSV telemetry mỗi 100 ms (gắn module USB-UART 3,3 V) |
| `PA11` / `PA12` | *(USB-C BP)* | `USB FS` | Dự phòng USB CDC (diode `D7` đã chặn dòng ngược nguồn 5 V) |
| `PC13` | *(nội bộ BP)* | GPIO Out (Active LOW) | LED xanh trên Blue Pill báo trạng thái / mã lỗi |

> Bản đồ chân ADC theo schematic/PCB đã đặt mạch (03/12/2026). Cả 6 chân `PA0–PA5` dùng chung cho `ADC1` và `ADC2`, được ghép cặp ở chế độ **Dual Injected Simultaneous**: rank 1 `(pha thả nổi, FBCOMMON)` và rank 2 `(ISENSE, VSENSE)`. Các chân không dùng trên Blue Pill được gắn cờ No-Connect trong schematic.

---

## 6. Firmware

Thư mục [`firmware/`](firmware/README.md) chứa project **STM32CubeIDE (CMSIS bare-metal, không dùng HAL)** đã biên dịch 0 lỗi trên STM32CubeIDE 2.2.0, kiểm chứng qua trình mô phỏng vật lý [`firmware/sim/sim_main.c`](firmware/sim/sim_main.c) (400/400 trường hợp ngẫu nhiên giữ đồng bộ) và kiểm tra thanh ghi trên lõi Cortex-M3 giả lập. Hiện tại firmware đã sẵn sàng cho toàn bộ quy trình **bring-up từng bước và chạy vòng hở V/f**; **vòng kín BEMF** sẽ triển khai tiếp sau khi bước 4 chạy ổn định trên mạch thật.

Lý do tự viết firmware thay vì dùng các dự án mở có sẵn:

| Firmware mở | Lý do không dùng được cho mạch này |
|---|---|
| AM32 | Không hỗ trợ `STM32F103`, yêu cầu comparator nội/ngoài |
| VESC | Yêu cầu `STM32F4` và đo dòng từng pha |
| SimpleFOC | Thiết kế cho FOC cần cảm biến góc hoặc shunt pha |
| ST X-CUBE-MCSDK 6.x | Đã ngừng hỗ trợ dòng `STM32F103` |

### 6.1. Kiến trúc ngoại vi hiện tại (`firmware/Core/Src/hw_f103.c`)

| Ngoại vi | Vai trò |
|---|---|
| `TIM1` | PWM `H-PWM / L-ON` **20 kHz** (`ARR = 3599` ở 72 MHz), dead-time **1,0 µs** (`DTG = 72`), chuyển pha đồng bộ `CCPC + COMG`; kênh ẩn `OC4REF → TRGO` (`MMS = 111`) kích ADC giữa xung ON (không chiếm chân `PA11`) |
| `ADC1 + ADC2` | Dual Injected Simultaneous ở `ADCCLK = 12 MHz` (7,5 chu kỳ): rank 1 `(pha thả nổi, FBCOMMON)`, rank 2 `(ISENSE, VSENSE)` mỗi chu kỳ PWM |
| `TIM2` | Đếm 1 µs (`CC1`): phát xung nạp tụ bootstrap tuần tự và hẹn thời điểm chuyển bước 6-step |
| `TIM3` | Vòng điều khiển 1 kHz: trung bình hóa `VSENSE`/`ISENSE`, tính D<sub>max</sub>, ramp V/f, giám sát bảo vệ & LED `PC13` |
| `TIM4` | PWM Input (`PB6`): đo độ rộng xung ga RC 50 Hz (1–2 ms) và phát hiện mất xung |
| `USART3` + `IWDG` | Xuất CSV mỗi 100 ms qua `PB10` (115200 8N1); watchdog phần cứng ~50 ms tự reset đưa `/SD = HIGH` nếu CPU treo |

*(Giai đoạn vòng kín BEMF tiếp theo sẽ bổ sung chuyển dải tần 20 kHz ↔ 48 kHz, phát hiện điểm cắt 0 + debounce thích nghi và định thời trễ 30° điện bằng `TIM2`.)*

### 6.2. Các chế độ chạy thử & máy trạng thái

Chọn chế độ trong [`firmware/Core/Inc/esc_config.h`](firmware/Core/Inc/esc_config.h) (`ESC_TEST_MODE`) và thực hiện lần lượt:

1. `TEST_MODE_SENSOR` *(mặc định)* — Chỉ đọc `V_BUS`, `I_BUS`, `BEMF`, xung ga; không bao giờ bật MOSFET.
2. `TEST_MODE_COMPLEMENTARY` — Xuất PWM bù 50 % (20 kHz, dead-time 1 µs) để kiểm tra trên dao động ký (không nối motor).
3. `TEST_MODE_STATIC_STEP` — Giữ từng bước 0–5 theo ga để thử tải giả trên từng pha (không nối motor).
4. `TEST_MODE_OPEN_LOOP_ONLY` — Quay motor vòng hở V/f (`KVF = 0,50`, `I_BOOST_A = 3,0 A`, có bù sụt áp diode thân `0,75 V`), tự đo tốc độ thật `esc.rpm_coast` từ BEMF pha A ngay khi hạ ga thả trôi để xác nhận cả tầng công suất lẫn khối cảm biến BEMF.

```mermaid
flowchart TD
    BOOT["ST_BOOT<br/>/SD = HIGH, chờ V_BUS ổn định & đo adc_zero"]
    DISARMED["ST_DISARMED<br/>6 FET tắt, chờ ga thấp"]
    READY["ST_READY<br/>sẵn sàng, chờ tăng ga"]

    subgraph RUN["Khởi động & vận hành"]
        direction LR
        PRE["ST_PRECHARGE<br/>nạp bootstrap tuần tự<br/>Q4 → Q6 → Q8"]
        ALIGN["ST_ALIGN<br/>gióng rotor 2 bước"]
        ACTIVE["ST_RUN<br/>vòng hở V/f<br/>(sau: vòng kín BEMF)"]
        PRE --> ALIGN --> ACTIVE
    end

    COAST["ST_COAST<br/>thả nổi, đo rpm_coast<br/>chờ BEMF ≈ 0"]
    FAULT["ST_FAULT<br/>MOE = 0, /SD = HIGH"]

    BOOT -->|"11–26,5 V & adc_zero ≤ 100"| DISARMED
    DISARMED -->|"ga min ≥ 1 s"| READY
    READY -->|"T_on > 1100 µs"| RUN
    RUN -->|"T_on ≤ 1080 µs"| COAST
    COAST -->|"BEMF < 8 cnt trong 250 ms"| READY
    BOOT -->|"adc_zero > 100 (hở R_L)"| FAULT
    RUN -->|"OCP / OVP / UVP"| FAULT
    FAULT -->|"hạ ga về min (lỗi 1–3)"| DISARMED
```

Trạng thái `ST_COAST` tránh bật FET thấp nạp bootstrap khi rotor còn quay trớn (gây ngắn mạch 3 pha qua các FET thấp mà shunt high-side `RS1` không thấy được), đồng thời đo tần số BEMF pha A để kiểm chứng tốc độ quay thật (`esc.rpm_coast`).

### 6.3. Ngưỡng bảo vệ mặc định trong `esc_config.h`

| Bảo vệ | Ngưỡng hiện tại (bring-up) | Hành động |
|---|---|---|
| Giới hạn áp motor & bootstrap | D<sub>max</sub> = min(0,95; 12,6 / V<sub>BUS</sub>) (~52,5 % ở 24 V) | Kẹp duty liên tục |
| Quá dòng (`FLT_OCP` – mã 1) | I<sub>BUS</sub> > 3,0 A hoặc I<sub>pha</sub> ước lượng > 10 A trong 3 ms | `ST_FAULT` (nâng lên 4,5–5,5 A khi hoàn chỉnh) |
| Quá áp (`FLT_OVP` – mã 2) | V<sub>BUS</sub> > 26,5 V | `ST_FAULT` tức thì |
| Thấp áp (`FLT_UVP` – mã 3) | V<sub>BUS</sub> < 11,0 V trong 50 ms | `ST_FAULT` |
| Mất tín hiệu ga (`FLT_FAILSAFE` – mã 4) | Mất xung hợp lệ trên `PB6` quá 200 ms | Tắt PWM, về `ST_DISARMED` |
| Lỗi cảm biến dòng (`FLT_ISENSE` – mã 5) | `adc_zero > 100 count` lúc nghỉ (phát hiện hở `R_L`) | `ST_FAULT` (khóa đến khi reset) |

Chi tiết cách nạp, hiệu chuẩn cảm biến, bảng mã nháy LED `PC13` và lệnh chạy mô phỏng xem tại [`firmware/README.md`](firmware/README.md).

---

## 7. Trạng thái dự án

**Schematic & PCB (bản 1)**

- [x] Hoàn thiện schematic: nguồn vào & bảo vệ, cầu 3 pha + 3×IR2113, Buck +12 V `XL4015E1`, LDO +5 V + `SS34B`, đo dòng high-side, mạng BEMF & `VSENSE`, LED `D8`/`D9`, đủ 5 `PWR_FLAG`
- [x] ERC sạch (0 lỗi, 0 cảnh báo); xuất BOM chốt và mua linh kiện
- [x] Vẽ PCB 2 lớp 90 × 100 mm, DRC 0 lỗi, khớp schematic 100 %, xuất gerber và đặt gia công (03/12/2026)
- [x] Hàn tay toàn bộ linh kiện trên board (đổi thực tế `U7 = INA169` + `R_L 20 kΩ` // `C30 4,7 nF`, `U6 = L7805ACD2T`), kiểm tra nguội và cấp nguồn test thành công các rail phụ `+12V` (`D8`), `+5V` (`D9`), `+3.3V` (Blue Pill) — chưa cắm `IR2113`

**Firmware & Nghiệm thu**

- [x] Viết firmware bring-up & chạy vòng hở V/f bằng CMSIS (`firmware/`) + trình mô phỏng motor (`firmware/sim/`), build 0 lỗi trên STM32CubeIDE 2.2.0
- [ ] Chạy bring-up từng bước trên mạch thật (đọc & hiệu chuẩn cảm biến → đo PWM/dead-time → cắm `IR2113` thử tải giả → quay vòng hở A2212)
- [ ] Triển khai vòng kín sensorless BEMF và nghiệm thu toàn dải 12–24 VDC

**Điểm cần lưu ý ở PCB bản 1** (mạch vẫn chạy được, đã xử lý khi hàn):

| Vấn đề | Xử lý trên bản 1 | Sửa ở bản PCB sau |
|---|---|---|
| Đổi `U7` sang `INA169` do `INA193` hết hàng | Hàn `INA169` (`A69`), đổi `C30 = 4,7 nF` và hàn chồng `R_L = 20 kΩ` lên pad `C30` | Cập nhật symbol `INA169` và tách pad riêng cho `R_L` |
| 3 × `IR2113` nằm hàng trên, dây gate dài (`GLA ≈ 84 mm`, `GHA ≈ 60 mm`, `GLB ≈ 51 mm`) | Giữ R gate 22 Ω; nếu scope thấy gate rung thì tăng `R1–R6` lên 33–47 Ω, giữ dead-time 1 µs | Đặt mỗi `IR2113` sát cặp FET, dây `HO`/`LO` < 15 mm |
| Tụ bus `C10`, `C14–C16` cách cột FET 12–20 mm | Có thể hàn bổ sung tụ gốm 1–4,7 µF 50 V ở mặt dưới sát chân Drain FET cao ↔ Source FET thấp nếu nhiễu bus cao | Mỗi nhánh pha 1 tụ 4,7 µF sát FET |
| Silkscreen đè nhau (`D6`/`C10`, `R4`/`R20`, `R2`/`R18`, `C11`/`C14`) | Đối chiếu vị trí theo bản vẽ PCB khi hàn | Dời chữ silkscreen |
| TVS `D5` `SMAJ28A` một chiều | Vạch cathode hướng về `/BATT_IN`; hàn ngược sẽ đứt cầu chì `F1` ngay khi cấp nguồn | — |

---

## 8. Cấu trúc thư mục & cách mở

```text
ESC.kicad_pro          project KiCad
ESC.kicad_sch          sơ đồ nguyên lý (KiCad 10.0)
ESC.kicad_pcb          mạch in 2 lớp 90 × 100 mm (bản 1, đặt mạch 03/12/2026)
sym-lib-table          khai báo thư viện symbol của project
fp-lib-table           khai báo thư viện footprint của project
images/                ảnh sơ đồ nguyên lý, PCB 2 mặt và mạch thực tế đã hàn
libs/BluePill_KiCad/   symbol + footprint Blue Pill tự tạo (xem README.txt bên trong)
firmware/              project STM32CubeIDE (CMSIS) + trình mô phỏng (xem firmware/README.md)
```

Thư viện Blue Pill được tham chiếu tương đối qua `${KIPRJMOD}`, nên clone repo về là mở trực tiếp được trên **KiCad 10.0+** (`ESC.kicad_pro`), không cần cài thêm thư viện ngoài.

Kiểm tra nhanh bằng dòng lệnh KiCad CLI:

```sh
kicad-cli sch erc ESC.kicad_sch
kicad-cli sch export netlist ESC.kicad_sch -o ESC.net
kicad-cli sch export bom ESC.kicad_sch -o bom.csv
kicad-cli pcb drc --schematic-parity ESC.kicad_pcb
```

Gerber không lưu trong repo (`.gitignore` loại `gerbers/`, `gerbers.zip`, `*.gbr`, `*.drl`); xuất lại từ `ESC.kicad_pcb` khi cần.

---

## 9. Lưu ý an toàn khi thử mạch

> [!CAUTION]
> Luôn cấp nguồn lần đầu bằng **nguồn lab có giới hạn dòng (CC/CV)**, không dùng pin LiPo/18650 trần. Chỉ cắm `IR2113` sau khi xác nhận xung `HIN`/`LIN` có dead-time 1 µs, và chỉ nối động cơ (không cánh quạt, kẹp chặt xuống bàn) sau khi đã thử tải giả từng pha.

- **Nạp & debug qua `ST-LINK V2`:** chỉ nối 3 dây `SWDIO`, `SWCLK`, `GND` — **không nối dây 3,3 V của ST-LINK** khi board đã có nguồn; không đặt breakpoint hoặc bấm Pause khi motor đang quay.
- **Đo dao động ký cho Gate phía cao (`GHA`/`GHB`/`GHC`):** **tuyệt đối không kẹp mass que đo vào `Phase A/B/C`** (sẽ ngắn mạch pha xuống đất qua máy hiện sóng). Kẹp mass cả hai que vào `GND` bo mạch và bật phép trừ `CH1 − CH2` (`GH − Phase`).
- **Hiệu chuẩn trước khi chạy motor:** đo thực tế `R_L` (20 kΩ trên `C30`) và nội trở dây–dây R<sub>LL</sub> của motor bằng VOM / nguồn hằng dòng 1 A rồi nhập vào `firmware/Core/Inc/esc_config.h`.
- **Xử lý kẹt rotor vòng hở:** nếu motor kêu hoặc rung tại chỗ quá 2 giây thì hạ ga hoặc tắt nguồn ngay.
- **Nguồn pin dự phòng:** ưu tiên pack 4S 18650 có BMS (12,8–16,8 V); pack 3S khi vơi có thể làm V<sub>BS</sub> chạm ngưỡng UVLO của `IR2113`.

---

## 10. Tham khảo

- Thiết kế tham khảo kiến trúc nguyên mẫu **OpenESC-30x30** (OpenDrone), rút gọn còn 1 động cơ và chuyển sang linh kiện dễ hàn tay.
- Mã mẫu cùng kiến trúc: [avislab/STM32F103 – Example_BLDC_Sensorless](https://github.com/avislab/STM32F103/tree/master/STM32F103/Example_BLDC_Sensorless)

Datasheet linh kiện:

- [IR2110/IR2113 (PD60147)](https://docs.rs-online.com/7ee1/0900766b80a19e85.pdf) · [Infineon AN-978](https://www.infineon.com/dgdl/Infineon-ApplicationNote_HV_Floating_MOS_Gate_Drivers-ApplicationNotes-v01_00-EN.pdf)
- [IRFZ44NPbF](https://www.infineon.com/dgdl/irfz44npbf.pdf?fileId=5546d462533600a40153563b3a9f220d) · [IRF4905S](https://www.infineon.com/dgdl/Infineon-IRF4905S-DataSheet-v01_01-EN.pdf)
- [INA169 (TI SBOS181F)](https://www.ti.com/lit/ds/symlink/ina169.pdf) *(hàn thực tế)* · [INA193–INA198 (SBOS307)](https://www.ti.com/lit/ds/symlink/ina193.pdf) *(schematic gốc)*
- [XL4015E1](https://www.alldatasheet.com/datasheet-pdf/view/1134362/XLSEMI/XL4015E1.html) · [L78 / L7805ACD2T](https://www.st.com/resource/en/datasheet/l78.pdf)
- [UF4001–UF4007](https://www.vishay.com/docs/88755/uf4001.pdf) · [SS32–SS36 (SS34)](https://www.vishay.com/docs/88751/ss32.pdf) · [SMAJ28A](https://www.vishay.com/docs/88390/smaj.pdf)
- [STM32F103C8 (DS5319)](https://www.st.com/resource/en/datasheet/stm32f103c8.pdf)
