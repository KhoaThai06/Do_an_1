# Distributed CAN Bus Master-Slave DC Motor Control System

Hệ thống điều khiển tốc độ động cơ DC phân tán theo kiến trúc **Master – Slave** giao tiếp qua **CAN Bus 500 kbps** (1 **ESP32 FreeRTOS Master** + 2 **STM32F103C8T6 Slaves** + **C# WinForms Dashboard** + **Altium PCB**).

![System Architecture](So_Do_He_Thong_CAN_Bus_Master_Slave_HD.png)

## Thông số kỹ thuật chính

| Khối chức năng | Công nghệ / Cấu hình |
| :--- | :--- |
| **Master Node** | ESP32 (ESP-IDF, FreeRTOS), cầu nối CAN ↔ Wi-Fi TCP `:5000` (50 Hz Telemetry) & UDP `:5001` Discovery, USB Serial |
| **Slave Nodes (×2)** | STM32F103C8T6 (`72 MHz`), **STM32F10x SPL V3.6.0**, kiến trúc module `MY_LIB` (Keil MDK-ARM) |
| **Truyền thông công nghiệp** | CAN Bus **500 kbps** (điểm mẫu ~72,2%), bộ lọc phần cứng `0x100..0x1FF`, tự khôi phục Bus-Off |
| **Vòng điều khiển động cơ** | `TIM4` ngắt **20 ms (50 Hz)** PID kín, `TIM2` PWM **1 kHz** (1000 mức), `TIM3` đọc **Encoder x4** (`ICFilter = 6`) |
| **Công suất & Phần cứng** | Mạch cầu H L298N, cảm biến DHT11 trên Slave 2, thiết kế mạch nguyên lý & PCB trên **Altium Designer** |
| **Phần mềm giám sát PC** | **C# WinForms** (`MotorControlDashboard`) kết nối song song Wi-Fi TCP / USB Serial |

## Sơ đồ hoạt động

| Tổng quan hệ thống | Ngắt điều khiển PID (`TIM4` – 20 ms) |
| :---: | :---: |
| ![Overview](Source/docs/luu_do_images/01_Tong_Quan_He_Thong.png) | ![PID Loop](Source/docs/luu_do_images/04_Ngat_PID_TIM4_20ms.png) |

## Cấu trúc thư mục

```text
Do_an_1/
├── Do_an_1/                                # Project thiết kế mạch Altium Designer (SCH/PCB)
├── Source/
│   ├── firmware/
│   │   ├── master_esp32/                   # ESP32 FreeRTOS Master (CAN, Wi-Fi TCP/UDP, UART)
│   │   ├── slave1_stm32/                   # STM32F103 Slave 1 (Motor 1, Encoder 1, LED PB12)
│   │   │   ├── KeilC/Driver stm32f1/       # CMSIS, SPL V3.6.0, ngắt mỏng stm32f10x_it.c
│   │   │   ├── MDK_ARM/                    # main.h (ánh xạ chân), main.c, project Keil
│   │   │   └── MY_LIB/                     # bsp/, motor/, encoder/, pid/, control_loop/, can_bus/
│   │   └── slave2_stm32/                   # STM32F103 Slave 2 (Motor 2, Encoder 2, DHT11 PB12)
│   ├── pc_software/MotorControlDashboard/  # Ứng dụng giám sát C# WinForms (TCP & Serial)
│   └── docs/                               # Báo cáo, lưu đồ thuật toán, sơ đồ nối dây
├── bom_list.csv                            # Danh sách linh kiện (BOM)
├── Pin_Map_He_Thong.xlsx                   # Bảng ánh xạ chân toàn hệ thống
└── So_Do_He_Thong_CAN_Bus_Master_Slave_HD.png
```

## Kiến trúc firmware STM32F1 (`MY_LIB`)

Mỗi nút Slave tuân thủ cấu trúc tách lớp rõ ràng để dễ bảo trì và tái sử dụng:
- `MDK_ARM/main.h`: ánh xạ chân `CONG_*` / `CHAN_*` và định danh `NODE_SLAVE`.
- `MY_LIB/bsp/bsp_config.{h,c}`: khởi tạo tập trung `SysTick` 1 ms, `GPIO`, `TIM2` PWM, `TIM3` Encoder x4, `TIM4` 50 Hz, `CAN1` 500 kbps và `NVIC`.
- `MY_LIB/{motor,encoder,pid,control_loop,can_bus}/`: các module độc lập, không nhồi logic vào `main.c`.
- `KeilC/Driver stm32f1/stm32f10x_it.c`: trình phục vụ ngắt mỏng, chỉ gọi callback từ `MY_LIB`.

## Cấu hình & Build

1. **ESP32 Master:** mở `Source/firmware/master_esp32/Inc/wifi_bridge.h` và điền thông tin mạng thật vào `WIFI_SSID` và `WIFI_PASS` (không commit mật khẩu thật lên Git), sau đó build/flash bằng **ESP-IDF**.
2. **STM32 Slaves:** mở `.uvprojx` trong `MDK_ARM/` của `slave1_stm32` và `slave2_stm32` bằng **Keil MDK-ARM**, build và nạp qua ST-Link (SWD).
3. **PC Dashboard:** mở `Source/pc_software/MotorControlDashboard/` và build bằng `.NET` / `build.bat`.
