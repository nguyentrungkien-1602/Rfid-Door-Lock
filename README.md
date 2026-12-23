# RTOS RFID Door Lock System

> Hệ thống khóa cửa thông minh sử dụng thẻ RFID, mật khẩu keypad 4×4, hiển thị TFT và kết nối IoT qua ESP32.

---

## Phần cứng

| Linh kiện | Chức năng | Giao tiếp |
|---|---|---|
| STM32F401RCT6 | Vi điều khiển chính | — |
| RC522 | Đầu đọc thẻ RFID (Mifare 13.56 MHz) | SPI1 (CS=PA4, RST=PA8) |
| TFT ILI9341 (2.4") | Hiển thị giao diện menu | SPI1 (CS=PB12, DC=PB10, RST=PB1) |
| Keypad 4×4 | Nhập mật khẩu, điều hướng menu | GPIO (Row=PA0-3, Col=PB3-6) |
| Servo Motor | Cơ cấu chốt cửa | PWM TIM3 CH3 |
| LED PC14 | Chỉ thị mở cửa | GPIO |
| ESP32 | Kết nối WiFi, MQTT → ThingsBoard | UART (RX=GPIO16, TX=GPIO17) |

---

## Cấu trúc thư mục

```
Rfid-Door-Lock/
├── Core/
│   ├── Inc/
│   │   ├── app_config.h         <- Hằng số và cấu hình
│   │   ├── app_state.h          <- Cấu trúc trạng thái trung tâm
│   │   ├── app_cards.h          <- Quản lý danh sách thẻ
│   │   ├── app_event.h          <- Gửi JSON qua UART
│   │   ├── app_menu.h           <- Cây menu với function pointer
│   │   ├── app_tasks.h          <- Khai báo các RTOS task
│   │   └── ...
│   ├── Src/
│   │   ├── main.c               <- Khởi tạo HAL + RTOS scheduler
│   │   ├── app_state.c          <- g_state, Servo, Door
│   │   ├── app_cards.c          <- CRUD thẻ + Flash R/W
│   │   ├── app_event.c          <- Send_Event, Send_All_Cards
│   │   ├── app_menu.c           <- Navigation + TFT_DrawMenu
│   │   ├── app_tasks.c          <- Keypad_Task, RFID_Task, handlers
│   │   ├── rc522.c              <- Driver RFID RC522
│   │   ├── tft_ili9341.c        <- Driver màn hình TFT
│   │   └── ...
│   └── Startup/                 <- Mã khởi động STM32F401
├── Drivers/                     <- STM32 HAL
├── Middlewares/                 <- FreeRTOS (CMSIS-RTOS v1)
├── STM32F401RCTX_FLASH.ld       <- Linker script
└── rtos_stmf4.ioc               <- CubeMX project file
```

---

## Tính năng

- **Menu 2 cấp** điều hướng bằng keypad (A=Enter, B=Back, C=Prev, D=Next)
- **Quẹt thẻ RFID** mở cửa tự động, cửa tự đóng sau 5 giây
- **Mật khẩu 4 chữ số** mở cửa, đổi mật khẩu
- **Quản lý thẻ** thêm/xóa tối đa 10 thẻ
- **Lưu Flash** (Sector 5) - dữ liệu không mất khi mất điện
- **IoT Dashboard** - gửi JSON qua UART → ESP32 → MQTT → ThingsBoard

---

## Build & Flash

1. Trong **STM32CubeIDE**, chọn `File > Import > Existing Projects into Workspace` và trỏ tới thư mục kho
2. Build: `Project > Build All`
3. Flash: `Run > Debug` hoặc dùng ST-Link

Mã nguồn cho ESP32 chưa có trong kho này.

---

## Tác giả

- **Kiên** — 2026
