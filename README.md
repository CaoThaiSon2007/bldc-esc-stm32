# ESC_HTDD: Mạch điều khiển động cơ BLDC 3 pha

Bài tập lớn môn **Hệ truyền động điện**, đề 8, ĐH Bách Khoa TP.HCM.

Mạch nghịch lưu 3 pha (ESC) điều khiển động cơ BLDC không cảm biến, nguồn 12–24 VDC, dòng tối đa 3 A.

## Thông số chính

| Khối | Linh kiện |
|---|---|
| Cầu nghịch lưu | 6 × IRFZ44N (TO-220) |
| Gate driver | 3 × IR2113 (DIP-14), bootstrap UF4007 |
| Vi điều khiển | STM32F103C8T6 trên board Blue Pill, PWM bù từ TIM1 |
| Nguồn phụ | Buck LMR54406 cho +12 V, LM7805 cho +5 V |
| Đo dòng | INA186A3 + shunt 2 mΩ phía cao |
| Phản hồi BEMF | Cầu chia áp 3 pha + điểm trung tính ảo |

## Cấu trúc thư mục

```
ESC.kicad_pro         project KiCad
ESC.kicad_sch         sơ đồ nguyên lý
ESC.kicad_pcb         mạch in (chưa vẽ)
sym-lib-table         khai báo thư viện symbol của project
fp-lib-table          khai báo thư viện footprint của project
libs/BluePill_KiCad/  symbol + footprint Blue Pill tự tạo (xem README.txt bên trong)
```

Thư viện Blue Pill được tham chiếu bằng `${KIPRJMOD}`, nên clone về là mở được, không cần cài thêm.

## Mở project

Cần **KiCad 10.0** trở lên. Mở `ESC.kicad_pro`.

Kiểm tra bằng dòng lệnh:

```sh
kicad-cli sch erc ESC.kicad_sch
kicad-cli sch export bom ESC.kicad_sch -o bom.csv
```

## Trạng thái

- [x] Sơ đồ nguyên lý (đang rà soát)
- [ ] ERC sạch
- [ ] Gán đủ footprint
- [ ] Vẽ PCB
- [ ] Đặt mạch, hàn, thử nghiệm

## Tham khảo

Sơ đồ dựa trên nguyên mẫu OpenESC-30x30.
