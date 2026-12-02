# Hệ thống Điều khiển Đèn Giao Thông & Giám sát Môi trường Thời gian thực trên STM32 (CO3009)

![MCU](https://img.shields.io/badge/MCU-STM32F103RB%20(XNUCLEO--F103RB)-03234B?style=flat-square&logo=stmicroelectronics&logoColor=white)
![Architecture](https://img.shields.io/badge/Architecture-Cooperative%20Scheduler%20O(1)%20%7C%20FSM-1F6FEB?style=flat-square)
![Peripherals](https://img.shields.io/badge/Peripherals-GPIO%20%7C%20TIM2%20%7C%20I2C1%20%7C%20DHT20%20%7C%20LCD%2016x2-2EA043?style=flat-square)
![Toolchain](https://img.shields.io/badge/Toolchain-STM32CubeIDE%20%7C%20Proteus%208-8957E5?style=flat-square)

Hệ thống điều khiển đèn giao thông 2 tuyến (`ROAD_1`, `ROAD_2`) trên kit **XNUCLEO-F103RB** (`STM32F103RB`, `64 MHz`), vận hành theo **Cooperative Scheduler** $O(1)$ (Relative Delay / Delta List, hỗ trợ oneshot task) với tick `10 ms` từ `TIM2`. Tầng ứng dụng dùng **FSM** 4 chế độ (`AUTO`, `MANUAL`, `TUNING`, `BLINK AMBER`), nhận lệnh từ 5 nút nhấn `GPIO_PULLUP` chống dội `30 ms` (`BTN_1..4` và nút `USER` trên board). Bus `I2C1` (`PB8`/`PB9`) giao tiếp chung với cảm biến `DHT20` (`0x38`) non-blocking và màn hình `LCD 16x2` (`0x21`).

- **Kho mã nguồn:** `https://github.com/phamtrung1405/BTL_VXLVDK.git` (Nhánh/Tag nộp bài: `main` / `final`)
- **Video demo vận hành thực tế trên kit:** [Xem video trên Google Drive](https://drive.google.com/file/d/1eLATdSEt2ggL56rsTnY6BpYduoQu9LkN/view?usp=sharing)

---

## 1. Kiến trúc hệ thống

```mermaid
flowchart LR
    subgraph L1["Tầng 1: Input & Sensors"]
        BTN["5 Nút nhấn (BTN_1..4 & USER)<br/>PA8, PA9, PC7, PB6, PC13"]
        DHT["Cảm biến DHT20<br/>I2C1 (0x38)"]
    end

    subgraph L2["Tầng 2: Core Firmware (STM32F103RB - 64 MHz)"]
        TIM2["TIM2 ISR (10 ms)<br/>HAL_TIM_PeriodElapsedCallback"]
        SCH["Cooperative Scheduler O(1)<br/>SCH_Update / SCH_Dispatch_Tasks"]
        SWT["Software Timer<br/>timer_run / g_timer_flag[0]"]
        BTN_DRV["button.c<br/>Debounce 30 ms (10 ms)"]
        DHT_DRV["dht20.c<br/>FSM 2 pha + CRC-8 (100 ms)"]
        MGR["fsm_mode_manager<br/>Chuyển Mode an toàn (All-Red)"]
        FSM_A["fsm_automatic<br/>6 pha + đếm lùi & DHT20"]
        FSM_M["fsm_manual<br/>7 bước tay + DHT20"]
        FSM_T["fsm_tuning<br/>Chỉnh thời gian R / G / Y"]
        FSM_B["fsm_blink_amber<br/>Chớp vàng 1 Hz + DHT20"]

        TIM2 -->|"10 ms tick"| SCH
        TIM2 -->|"10 ms tick"| SWT
        SCH -->|"10 ms"| BTN_DRV
        SCH -->|"100 ms"| DHT_DRV
        SCH -->|"10 ms"| MGR
        SCH -->|"10 ms"| FSM_A
        SCH -->|"10 ms"| FSM_M
        SCH -->|"10 ms"| FSM_T
        SCH -->|"10 ms"| FSM_B
        BTN_DRV -->|"BTN_1 & USER"| MGR
        BTN_DRV -->|"BTN_2 (ACTION)"| FSM_M
        BTN_DRV -->|"BTN_2/3/4"| FSM_T
        MGR -->|"g_app_mode"| FSM_A
        MGR -->|"g_app_mode"| FSM_M
        MGR -->|"g_app_mode"| FSM_T
        MGR -->|"g_app_mode"| FSM_B
        SWT -->|"Hết pha đèn"| FSM_A
        DHT_DRV -->|"Temp / Hum cache"| FSM_A
        DHT_DRV -->|"Temp / Hum cache"| FSM_M
        DHT_DRV -->|"Temp / Hum cache"| FSM_B
    end

    subgraph L3["Tầng 3: Actuators & Output"]
        TL["traffic_light.c -> 2 Cụm Đèn GT<br/>ROAD_1 (PB3, PB5) | ROAD_2 (PB4, PB10)"]
        LCD["lcd.c -> LCD 16x2 PCF8574<br/>I2C1 (0x21, 4-bit mode)"]
    end

    BTN -->|"GPIO Input"| BTN_DRV
    DHT <-->|"I2C1 (PB8/PB9)"| DHT_DRV
    MGR -->|"set_both_roads_red()"| TL
    FSM_A -->|"traffic_set()"| TL
    FSM_M -->|"traffic_set()"| TL
    FSM_B -->|"traffic_set()"| TL
    FSM_A -->|"AT 1x:xxs 2y:yys & DHT20"| LCD
    FSM_M -->|"Trạng thái bước tay & DHT20"| LCD
    FSM_T -->|"Thông số R/G/Y"| LCD
    FSM_B -->|"NIGHT: BLINK YEL & DHT20"| LCD
```

---

## 2. Cấu trúc thư mục

```text
BTL_VXLVDK/
├── BTL.pdsprj                                  # File sơ đồ mạch mô phỏng Proteus 8
├── README.md                                   # Tài liệu kỹ thuật tổng quan dự án
└── src/                                        # Project STM32CubeIDE
    ├── BTL_CO3009.ioc                          # File cấu hình chân & xung nhịp STM32CubeMX
    ├── STM32F103RBTX_FLASH.ld                  # Linker script bộ nhớ Flash/RAM STM32F103RB
    ├── Core/
    │   ├── Inc/
    │   │   ├── main.h                          # Định nghĩa chân GPIO (TL1/2, BTN_1..4, B1) & HAL
    │   │   ├── scheduler.h                     # API Cooperative Scheduler O(1) (TICK_MS = 10)
    │   │   ├── software_timer.h                # API 5 kênh Software Timer (FSM_PHASE_TIMER)
    │   │   ├── global.h                        # Biến toàn cục g_app_mode & thời gian R/G/Y
    │   │   ├── traffic_light.h                 # API điều khiển đèn 2 tuyến (ROAD_1, ROAD_2)
    │   │   ├── button.h                        # API đọc 5 nút nhấn (Pressed/LongPressed/Held)
    │   │   ├── dht20.h                         # API cảm biến DHT20 (0x38) & quét bus I2C1
    │   │   ├── lcd.h                           # API màn hình LCD 16x2 I2C PCF8574 (0x21)
    │   │   ├── fsm_config.h                    # Ánh xạ nút nhấn & ngưỡng ràng buộc thời gian
    │   │   ├── fsm_mode_manager.h              # API điều phối 4 chế độ hoạt động
    │   │   ├── fsm_automatic.h                 # API máy trạng thái chế độ tự động
    │   │   ├── fsm_manual.h                    # API máy trạng thái chế độ bằng tay
    │   │   ├── fsm_tuning.h                    # API máy trạng thái chế độ tinh chỉnh
    │   │   ├── fsm_blink_amber.h               # API máy trạng thái chế độ chớp vàng ban đêm
    │   │   ├── stm32f1xx_it.h                  # Khai báo trình phục vụ ngắt (ISR)
    │   │   └── stm32f1xx_hal_conf.h            # Cấu hình các module thư viện STM32 HAL
    │   ├── Src/
    │   │   ├── main.c                          # Khởi tạo phần cứng, đăng ký 7 task & while(1)
    │   │   ├── scheduler.c                     # Hiện thực Delta List O(1) & SCH_Dispatch_Tasks
    │   │   ├── software_timer.c                # Hiện thực timer_run() & TIM2 PeriodElapsedCallback
    │   │   ├── global.c                        # Giá trị mặc định: Red=18s, Green=10s, Yellow=3s
    │   │   ├── traffic_light.c                 # Bảng chân trị TL_PIN_MAP[4][2] điều khiển 2 dây
    │   │   ├── button.c                        # Lọc chống dội 3 mẫu (30 ms) & nhấn giữ tự lặp
    │   │   ├── dht20.c                         # FSM đọc DHT20 non-blocking, tách 20-bit & CRC-8
    │   │   ├── lcd.c                           # Giao tiếp 4-bit HD44780 & gộp gói 64 byte/dòng
    │   │   ├── fsm_mode_manager.c              # Chuyển mode an toàn qua trạng thái All-Red
    │   │   ├── fsm_automatic.c                 # Chu trình 6 pha đèn, đếm lùi 2 tuyến & T/H mỗi 1 s
    │   │   ├── fsm_manual.c                    # Bảng 7 bước điều khiển tay & T/H dòng 1 mỗi 1 s
    │   │   ├── fsm_tuning.c                    # Chỉnh R/G/Y kèm kiểm soát bất biến an toàn
    │   │   ├── fsm_blink_amber.c               # Chớp vàng đồng pha 2 tuyến 1 Hz & T/H dòng 1
    │   │   ├── stm32f1xx_it.c                  # TIM2_IRQHandler, SysTick_Handler, EXTI15_10
    │   │   ├── stm32f1xx_hal_msp.c             # Remap SWJ_NOJTAG (PB3/PB4) & Remap I2C1 (PB8/PB9)
    │   │   ├── system_stm32f1xx.c              # Khởi tạo hệ thống CMSIS STM32F1
    │   │   ├── syscalls.c                      # Stub hàm hệ thống chuẩn Newlib
    │   │   └── sysmem.c                        # Quản lý cấp phát Heap (_sbrk)
    │   └── Startup/
    │       └── startup_stm32f103rbtx.s         # Bảng vector ngắt & mã khởi động Assembly
    └── Drivers/                                # Thư viện CMSIS & STM32F1xx_HAL_Driver
```

---

## 3. Sơ đồ nối chân (Pinout & Hardware Mapping)

Cấu hình cho kit **XNUCLEO-F103RB** (`STM32F103RBT6`, `SYSCLK = 64 MHz`, `TIM2 = 10 ms` với `Prescaler = 6399`, `Period = 99`):

| Arduino Header | Chân STM32 | User Label (`main.h`) | Chế độ cấu hình | Chức năng |
| :---: | :---: | :--- | :--- | :--- |
| **D3** | `PB3` | `TL1_A` | `GPIO_MODE_OUTPUT_PP` *(SWJ_NOJTAG)* | Tín hiệu A điều khiển Đèn Tuyến 1 (`ROAD_1`) |
| **D4** | `PB5` | `TL1_B` | `GPIO_MODE_OUTPUT_PP` | Tín hiệu B điều khiển Đèn Tuyến 1 (`ROAD_1`) |
| **D5** | `PB4` | `TL2_A` | `GPIO_MODE_OUTPUT_PP` *(SWJ_NOJTAG)* | Tín hiệu A điều khiển Đèn Tuyến 2 (`ROAD_2`) |
| **D6** | `PB10` | `TL2_B` | `GPIO_MODE_OUTPUT_PP` | Tín hiệu B điều khiển Đèn Tuyến 2 (`ROAD_2`) |
| **D7** | `PA8` | `BTN_1` | `GPIO_MODE_INPUT`, `PULLUP` | `FSM_BUTTON_MODE` — Đổi chế độ `AUTO` $\rightarrow$ `MANUAL` $\rightarrow$ `TUNING` $\rightarrow$ `AUTO` |
| **D8** | `PA9` | `BTN_2` | `GPIO_MODE_INPUT`, `PULLUP` | `FSM_BUTTON_ACTION` — Chuyển bước (Manual) / Chọn R-G-Y (Tuning) |
| **D9** | `PC7` | `BTN_3` | `GPIO_MODE_INPUT`, `PULLUP` | `FSM_BUTTON_DECREASE` — Giảm thời gian đang chọn `-1 s` |
| **D10** | `PB6` | `BTN_4` | `GPIO_MODE_INPUT`, `PULLUP` | `FSM_BUTTON_INCREASE` — Tăng thời gian đang chọn `+1 s` |
| **–** | `PC13` | `B1` (`BTN_IDX_USER`) | `GPIO_MODE_INPUT`, `PULLUP` | Nút `USER` trên mạch — Bật/tắt nhanh chế độ `BLINK AMBER` |
| **–** | `PA5` | `LD2` | `GPIO_MODE_OUTPUT_PP` | LED xanh trên mạch (Green LED) |
| **D14** | `PB9` | `I2C1_SDA` | `GPIO_MODE_AF_OD`, `HIGH` *(Remap)* | Bus dữ liệu `I2C1` (`100 kHz`) cho DHT20 (`0x38`) & LCD (`0x21`) |
| **D15** | `PB8` | `I2C1_SCL` | `GPIO_MODE_AF_OD`, `HIGH` *(Remap)* | Bus xung nhịp `I2C1` (`100 kHz`, chân 5V-tolerant) |
| **SWD** | `PA13` / `PA14` | `TMS` / `TCK` | `Serial_Wire` (`SWDIO` / `SWCLK`) | Nạp chương trình & Debug qua ST-LINK |

> **Lưu ý phần cứng:**
> - Bảng mã hóa 2 chân đèn giao thông (`traffic_light.c`): `(0,0) = TL_OFF`, `(0,1) = TL_AMBER`, `(1,0) = TL_GREEN`, `(1,1) = TL_RED`.
> - Cả 5 chân nút nhấn đều bật điện trở kéo lên nội `GPIO_PULLUP`, xử lý mức thấp tích cực (`GPIO_PIN_RESET`) kèm chống dội 3 mẫu liên tiếp (`30 ms`).

---

## 4. Danh sách tác vụ trong Scheduler

Hệ thống đăng ký cố định **7 tác vụ định kỳ** trong `main.c` trên nền tick `10 ms` (`TIM2`):

| STT | Tác vụ | Delay (ms) | Period (ms) | Mô tả |
| :---: | :--- | :---: | :---: | :--- |
| 1 | `button_read` | `0` | `10` | Quét 5 nút nhấn, chống dội `30 ms`, phát hiện nhấn giữ |
| 2 | `dht20_read_task` | `0` | `100` | Đọc cảm biến `DHT20` non-blocking 2 pha (chu kỳ đo `2.0 s`), kiểm tra CRC-8 |
| 3 | `fsm_mode_manager_run` | `0` | `10` | Xử lý `BTN_1` và `USER` để chuyển đổi 4 chế độ an toàn qua All-Red |
| 4 | `fsm_automatic_run` | `0` | `10` | Điều khiển 6 pha tự động, đếm lùi 2 tuyến (dòng 0) & cập nhật T/H mỗi `1 s` (dòng 1) |
| 5 | `fsm_manual_run` | `0` | `10` | Điều khiển 7 bước thủ công an toàn & cập nhật T/H mỗi `1 s` (dòng 1) |
| 6 | `fsm_tuning_run` | `0` | `10` | Tinh chỉnh thời gian R/G/Y và kiểm soát ràng buộc $T_{red} \ge T_{green} + T_{yellow} + 2\text{ s}$ |
| 7 | `fsm_blink_amber_run` | `0` | `10` | Chớp vàng đồng pha 2 tuyến tần số `1 Hz` (`500 ms` sáng / `500 ms` tắt) & cập nhật T/H |

---

## 5. Hướng dẫn biên dịch, nạp mạch & vận hành

### 5.1. Biên dịch và nạp mạch trên STM32CubeIDE
1. Clone mã nguồn:
   ```bash
   git clone https://github.com/phamtrung1405/BTL_VXLVDK.git
   ```
2. Mở **STM32CubeIDE** $\rightarrow$ **File** $\rightarrow$ **Open Projects from File System** (hoặc **Import** $\rightarrow$ **Existing Projects into Workspace**) $\rightarrow$ chọn thư mục `src/`.
3. *(Tùy chọn cho Proteus 8)* Chuột phải vào project $\rightarrow$ **Properties** $\rightarrow$ **C/C++ Build** $\rightarrow$ **Settings** $\rightarrow$ **MCU Post build outputs** $\rightarrow$ tích chọn **Convert to Intel Hex file (-O ihex)**.
4. Kiểm tra cấu hình `SYS -> Debug: Serial Wire`, chọn **Project** $\rightarrow$ **Clean**, sau đó nhấn **Build Project** (`Ctrl + B`).
5. Kết nối board **XNUCLEO-F103RB** qua ST-LINK và nhấn **Run** (`F11` để Debug).


### 5.2. Hướng dẫn vận hành 4 chế độ
- **AUTO (Mặc định khi khởi động):** Chạy chu kỳ 6 pha với giá trị mặc định `Đỏ = 18 s`, `Xanh = 10 s`, `Vàng = 3 s`, `All-Red = 2.5 s` (tối thiểu `1 s`). Dòng 0 LCD hiển thị trạng thái pha kèm đếm lùi 2 tuyến (ví dụ: `AT 1R:16s 2G:10s`), dòng 1 cập nhật nhiệt độ/độ ẩm (`T:28.5C  H:65.0%`).
- **MANUAL:** Nhấn `BTN_1` (`D7`) từ `AUTO` để đưa 2 tuyến về All-Red (`MAN  R1:RD R2:RD`). Nhấn `BTN_2` (`D8`) để chuyển lần lượt qua 6 bước kế tiếp (`R1 Xanh` $\rightarrow$ `R1 Vàng` $\rightarrow$ `All-Red` $\rightarrow$ `R2 Xanh` $\rightarrow$ `R2 Vàng` $\rightarrow$ `All-Red`, lặp lại từ `R1 Xanh`). Dòng 1 tiếp tục cập nhật `DHT20`.
- **TUNING:** Nhấn `BTN_1` (`D7`) từ `MANUAL` để vào chế độ chỉnh giờ (giữ All-Red, dòng 0: `TUNING  ALL-RED `). Dùng `BTN_2` (`D8`) chọn `RED` / `GREEN` / `YELLOW`, `BTN_3` (`D9`) giảm `1 s`, `BTN_4` (`D10`) tăng `1 s` (ràng buộc: Xanh `3–90 s`, Vàng `1–10 s`, Đỏ $\le 180\text{ s}$ và $T_{red} \ge T_{green} + T_{yellow} + 2\text{ s}$). Nhấn `BTN_1` để quay lại `AUTO` và áp dụng ngay.
- **BLINK AMBER (Cảnh báo ban đêm):** Nhấn nút `USER` (`PC13`) bất kỳ lúc nào để nhấp nháy đồng pha đèn Vàng cả 2 tuyến ở tần số `1 Hz` (`500 ms` sáng / `500 ms` tắt). Dòng 0 hiển thị `NIGHT: BLINK YEL`, dòng 1 tiếp tục cập nhật `DHT20`. Nhấn lại nút `USER` hoặc `BTN_1` để trở về `AUTO`.

---

## 6. Thành viên thực hiện

**Trường Đại học Bách khoa – ĐHQG TP.HCM** | Môn: **Vi xử lý – Vi điều khiển (CO3009)** | Lớp: **L01** – Nhóm: **08**  
**Giảng viên hướng dẫn:** TS. Nguyễn Hòa Hưng

| STT | Họ và tên | MSSV | Nhiệm vụ phụ trách |
| :---: | :--- | :---: | :--- |
| 1 | Phạm Nghĩa Trung *(Trưởng nhóm)* | `2413713` | Quản lý repo, Scheduler $O(1)$, Software Timer, nút `USER` & tích hợp `fsm_blink_amber` |
| 2 | Nguyễn Tiến Minh Trí | `2413648` | Cấu hình `TIM2`/`I2C1`/`GPIO`, driver `button`, `traffic_light`, `dht20`, `lcd` & đo kiểm phần cứng |
| 3 | Dương Đức Tuấn | `2413763` | Thiết kế & hiện thực `fsm_mode_manager`, `fsm_automatic`, `fsm_manual`, `fsm_tuning`, `fsm_blink_amber` |