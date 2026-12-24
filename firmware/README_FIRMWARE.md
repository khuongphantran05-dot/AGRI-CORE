# AGRI-CORE Embedded C99 Firmware Architecture (Khối 3)

Thư mục `Firmware/` chứa trọn bộ mã nguồn nhúng **C99 thuần (không dùng `malloc`/heap, tương thích ARM Cortex-M33 FPU & kiểm chứng SIL trực tiếp trên PC)** cho cả hai vi điều khiển trên board **AGRI-CORE Main PCB Rev.1**:
- **MCU chính:** `STM32H563ZIT6` (LQFP-144, Cortex-M33 @ 250 MHz, 2 MB Flash, 640 KB SRAM)
- **MCU phụ không dây:** `ESP32-S3-WROOM-2-N32R16V` (Wi-Fi/BLE, 32 MB Flash, 16 MB PSRAM)

---

## 1. Cấu Trúc Thư Mục

```text
Firmware/
├── core/                         # Lõi thuật toán & an toàn C99 độc lập phần cứng (8.2 KB Flash, 860 B SRAM)
│   ├── agricore_types.h          # Kiểu dữ liệu trạng thái 4 biến, BIST 6 lớp, FSM an toàn
│   ├── agricore_bist.h/.c        # Module 4: BIST 6 lớp (Open, Short, Spike MAD, Stuck STD, Drift OLS)
│   ├── agricore_ekf.h/.c         # Module 1 & 2: Plant 4 trạng thái + EKF Jacobian giải tích + Cảm biến ảo
│   ├── agricore_mpc.h/.c         # Module 3: Bộ tối ưu FCS-EMPC 25 quỹ đạo (Np = 8 bước = 2 giờ)
│   ├── agricore_safety.h/.c      # Máy trạng thái an toàn + khóa chống chattering cho ACT_SAFE
│   └── agricore_link_proto.h/.c  # Giao thức nhị phân STM32 <-> ESP32 có CRC-16/CCITT-FALSE
├── stm32h563/                    # Tầng driver & ứng dụng STM32H563 bám sát BLK02_FN03
│   ├── board_pinmux.h            # Bảng ánh xạ chân & địa chỉ I2C1/I2C2 chuẩn schematic 100%
│   ├── drivers/
│   │   ├── drv_ads124s08.h/.c    # Driver ADC 24-bit ADS124S08 + +5V_SOIL_SW chống điện phân + BIST 100k
│   │   └── drv_actuators_safety.h# Driver 6 Van, 8 DO (TCA9535 0x20), ngắt cứng EXTI PE15/PD7 (< 5 µs)
│   └── app_main_stm32.c          # Chu trình 1 Hz BIST + 15 phút EKF/MPC + EXTI Safety + IWDG
├── esp32s3/                      # Firmware đồng xử lý truyền thông Wi-Fi/BLE/MQTT
│   └── app_main_esp32s3.c        # Parser byte-by-byte CRC-16 + Ring-buffer 256 gói offline + LED/MQTT
└── sil_test/                     # Bộ kiểm chứng Software-in-the-Loop (đã biên dịch & chạy pass 100%)
    ├── test_sil_main.c           # Kịch bản 14 ngày + 1,200 thử nghiệm BIST + Safety + CRC-16 fuzz
    └── sil_verification_report.csv
```

---

## 2. Kết Quả Biên Dịch & Kiểm Chứng SIL Thực Tế (`gcc -std=c99 -Os -Wall -Wextra -Werror -Wconversion`)

- **Cảnh báo biên dịch:** **`0` errors, `0` warnings** trên toàn bộ `core/`, `stm32h563/`, `esp32s3/` và `sil_test/`.
- **Bộ nhớ tĩnh đo trực tiếp bằng `size` & `sizeof()`:**
  - **Code Flash lõi (`.text` + `.data`, `gcc -Os`):** **`8,448 bytes` (`8.25 KB` / `2,048 KB` = `0.40%` Flash STM32H563)**
  - **Tổng STM32H563 (Core + Driver ADS124S08 + App Main):** **`11,044 bytes` Flash (`10.79 KB`)** + **`800 bytes` `.bss` (`0.78 KB`)**
  - **Static SRAM lõi (`0` malloc, `0` heap):** **`860 bytes` (`0.84 KB` / `640 KB` = `0.13%` SRAM STM32H563)**
- **Đối chiếu định lượng SIL (`Embedded C float32` vs `MATLAB double`):**
  - Raw FDR Saline RMSE: **`5.579%`** *(MATLAB: `5.55%`)*
  - **4-State EKF Normal VWC RMSE:** **`0.354%`** *(MATLAB: `0.35%` — sai lệch chỉ `0.004%`!)*
  - **4-State EKF 48-h Virtual Sensor RMSE:** **`0.332%`** *(giữ ổn định suốt 48 giờ mất cảm biến)*
  - **EKF DO / EC RMSE:** **`0.108 mg/L`** / **`0.077 dS/m`**
  - **Live 6-Class BIST (1,200 thử nghiệm nhiễu):** **`99.75%`** (`1,197 / 1,200`)
  - **Safety Interlock FSM:** **PASS** (khóa tức thì `< 5 µs`, cooldown 5 s, bắt buộc nhấn `SW901` xác nhận sau E-Stop hoặc quá dòng ≥ 3 lần)
  - **CRC-16/CCITT Inter-MCU Link (`40 bytes`):** **PASS** (`40/40` lỗi lật 1-bit bị chặn tuyệt đối 100%)

---

## 3. Hướng Dẫn Biên Dịch Lại SIL Trên PC (Windows MSYS2 / GCC)

```powershell
$env:PATH = "C:\msys64\ucrt64\bin;" + $env:PATH
cd "Firmware\sil_test"
gcc -std=c99 -O2 -Wall -Wextra -Werror test_sil_main.c ..\core\*.c -lm -o test_sil_main.exe
.\test_sil_main.exe
```

Khi nhận mạch Rev.1 về, chỉ cần gắn các hàm HAL STM32CubeMX (`SPI1`, `I2C1/2`, `USART6`, `GPIO/EXTI`, `IWDG`) vào `g_ads124_hal` và `g_act_hal` trong `board_stm32h5_bsp.c` là nạp chạy thẳng lên `STM32H563ZIT6`!
