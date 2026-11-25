THƯ VIỆN KICAD: BLUE PILL (STM32F103C8T6)
==========================================
Gồm:
  BluePill.kicad_sym                              symbol (44 chân)
  BluePill.pretty/BluePill_STM32F103C8T6.kicad_mod footprint (44 pad)
  preview.png                                     hình xem trước

Định dạng KiCad 6 (mở được trong KiCad 6, 7, 8, 9).

CÁCH THÊM VÀO KICAD
1) Symbol:  Preferences > Manage Symbol Libraries > (tab Global hoặc Project)
            nút "Add existing library" > chọn BluePill.kicad_sym
            Nickname: BluePill
2) Footprint: Preferences > Manage Footprint Libraries > Add existing library
            chọn thư mục BluePill.pretty
            Nickname: BluePill   (phải đúng tên này)
3) Trong schematic: Add Symbol (phím A) > BluePill > BluePill_STM32F103C8T6.
   Footprint đã gán sẵn là BluePill:BluePill_STM32F103C8T6.

ĐÁNH SỐ CHÂN (khớp giữa symbol và footprint)
  1-20  : hàng chân bên trái, từ trên xuống (nhìn từ mặt trên, cổng USB ở dưới)
          1 VBAT, 2 PC13, 3 PC14, 4 PC15, 5 PA0, 6 PA1, 7 PA2, 8 PA3, 9 PA4, 10 PA5,
          11 PA6, 12 PA7, 13 PB0, 14 PB1, 15 PB10, 16 PB11, 17 RESET, 18 3V3, 19 GND, 20 GND
  21-40 : hàng chân bên phải, từ trên xuống
          21 3V3, 22 GND, 23 5V, 24 PB9, 25 PB8, 26 PB7, 27 PB6, 28 PB5, 29 PB4, 30 PB3,
          31 PA15, 32 PA12, 33 PA11, 34 PA10, 35 PA9, 36 PA8, 37 PB15, 38 PB14, 39 PB13, 40 PB12
  41-44 : header SWD (trái sang phải): 41 GND, 42 SWCLK (DCLK), 43 SWDIO (DIO), 44 3V3

CÁC CHÂN DÙNG TRONG MẠCH ESC (tên net -> chân board -> số chân symbol)
  CURRENT   PA0   -> 5
  FBA       PA1   -> 6
  FBB       PA2   -> 7
  FBC       PA3   -> 8
  FBCOMMON  PA4   -> 9
  VSENSE    PA5   -> 10
  THROTTLE  PA6   -> 11
  HINA      PA8   -> 36
  HINB      PA9   -> 35
  HINC      PA10  -> 34
  LINA      PB13  -> 39
  LINB      PB14  -> 38
  LINC      PB15  -> 37
  SD        PB12  -> 40
  +3.3V cấp cho IR2113: chân 18 hoặc 21; GND: 19, 20 hoặc 22; +5V vào: chân 23

LƯU Ý
- Khoảng cách 2 hàng chân đặt là 17,78 mm (700 mil). Bo Blue Pill của các hãng
  có thể lệch nhẹ: hãy đo bo thật bằng thước kẹp trước khi đặt PCB. Muốn đổi,
  sửa hằng ROW_SPACING trong gen.py rồi chạy lại, hoặc sửa tọa độ x của các pad.
- Vị trí 4 pad SWD (41-44) là ước lượng (ngang hàng pad 1). Kiểm tra lại với bo thật,
  hoặc xóa 4 pad này nếu bạn dùng cáp ST-Link cắm trực tiếp lên bo.
- Chân 3V3 và VBAT để loại "passive" để không bị lỗi ERC khi nhiều chân 3V3 nối chung.
  Nối PWR_FLAG vào net 3V3 và 5V nếu ERC báo "power pin not driven".
- Chức năng thay thế (alternate) của chân dựa theo sơ đồ chân Blue Pill và datasheet
  STM32F103; đối chiếu datasheet nếu dùng chức năng remap.
- Thư viện chưa được kiểm tra trực tiếp trong KiCad (chỉ kiểm tra cú pháp và số chân).
  Nếu KiCad báo lỗi khi nạp, hãy gửi lại thông báo lỗi để chỉnh.
