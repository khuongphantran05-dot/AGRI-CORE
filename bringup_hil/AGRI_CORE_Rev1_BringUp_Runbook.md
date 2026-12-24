# AGRI-CORE Main PCB Rev.1 — Cẩm Nang Bring-Up & Kiểm Thử Phần Cứng (Khối 4)

**Mục tiêu:** Cấp nguồn, nạp firmware và kiểm chứng toàn bộ `9` khối (`BLK01`–`BLK09`) theo trình tự an toàn công nghiệp, đảm bảo **tuyệt đối không cháy linh kiện** ngay lần bật điện đầu tiên.

**Thiết bị cần chuẩn bị trên bàn lab:**
- Nguồn DC Bench chỉnh được áp & **giới hạn dòng (Current Limit)** (`0–30 V / 0–5 A`).
- Đồng hồ vạn năng (DMM / VOM) có thang đo thông mạch, điện trở `MΩ` và đo áp chính xác `±1 mV`.
- Mạch nạp **ST-Link V2/V3** (cáp `10-pin 1.27 mm` cho `J202`) + mạch **USB-UART 3.3V** (cho `J206` ESP32-S3) + cáp USB-C (cho `J203`).
- Máy hiện sóng (Oscilloscope, khuyến nghị 2 kênh) để đo gợn nguồn và thời gian cắt `ACT_SAFE`.
- Tải giả cho bước test quá dòng: tải điện tử DC hoặc trở công suất `8 Ω / 100 W` (`~3.0 A @ 24 V`).

---

## GIAI ĐOẠN 0 — KIỂM TRA NGUỘI (TUYỆT ĐỐI CHƯA CẤP ĐIỆN!)

### 0.1. Checklist xác nhận 5 bản sửa Pre-Fab trước khi bật nguồn
- [ ] **`U807` (`BLK08_FN04`):** Đã hàn đúng **`TLV1702AIDR`** *(tuyệt đối KHÔNG hàn `LM393BDR` nếu dùng nguồn `+3V3_DIG`)*.
- [ ] **`D501` (`BLK05_FN01`):** Đã hàn đúng **`SMBJ33CA`** *(không dùng `SMBJ24CA`)*.
- [ ] **`U203` (`BLK02_FN03`):** Đã hàn đúng **`ESP32-S3-WROOM-2-N32R16V`** *(kiểm tra không chập chân dưới pad nhiệt)*.
- [ ] **`R602, R610` (`BLK06_FN01`):** Đã để trống (**DNP**) để bảo toàn rào cách ly `3 kVDC` RS-485.
- [ ] **Kiểm tra phân cực bằng kính lúp:** Chân 1 của `U1, U2, U3, U4, U5, U6, U201, U301, U302, U303, U601–U604, U806, U807`, cực dương tụ hóa `C4, C814` (`47 µF/63V`), chiều diode `D801–D814` (`B360A`) và `D2, D301–D311` (`BAT54S`).

### 0.2. Đo thông mạch & ngắn mạch nguội (Thang Ohm / Diode)

| Điểm đo (Que đỏ → Que đen) | Giá trị mong đợi | Nếu sai (Chập `< 5 Ω`) phải làm gì? |
| :--- | :---: | :--- |
| `VIN_RAW` (`J1.1`) → `GND_IN` (`J1.2`) | `> 10 kΩ` *(tăng dần khi nạp tụ)* | Kiểm tra `D1 (SMBJ33CA)` & `C1` |
| `VIN_PROT` → `GND` | `> 5 kΩ` | Kiểm tra `C4` ngược cực, `Q1`, `U2 (LMR36520)` |
| `+5V_SYS` → `GND` | `> 1 kΩ` | Kiểm tra `U2`, `U3`, `U4`, `U603/U604`, `D401/D502` |
| `+3V3_DIG` → `GND` | `> 200 Ω` | Kiểm tra cầu thiếc chân `LQFP-144 (U201)` & `U203` |
| `+3V3_ANA` → `GND` | `> 500 Ω` | Kiểm tra `U4`, `U301 (ADS124S08)`, `U302 (REF5025)` |
| `+V_ACT_SAFE` → `GND` | `> 10 kΩ` | Kiểm tra `D845`, `D801–D806`, `Q808` |
| **`GND` ↔ `GND_ISO1` (`J601`)** | **`> 10 MΩ` (HỞ MẠCH)** | Kiểm tra `R602` đã DNP chưa, soi cầu thiếc dưới `U601/U603` |
| **`GND` ↔ `GND_ISO2` (`J602`)** | **`> 10 MΩ` (HỞ MẠCH)** | Kiểm tra `R610` đã DNP chưa, soi cầu thiếc dưới `U602/U604` |
| **`GND` ↔ `GND_ISO_DI` (`J801/J802`)** | **`> 10 MΩ` (HỞ MẠCH)** | Soi cầu thiếc dưới opto `U802/U803` |
| **`GND` ↔ `GND_ISO_DO` (`J805/J806`)** | **`> 10 MΩ` (HỞ MẠCH)** | Soi cầu thiếc dưới opto `U804/U805` |

---

## GIAI ĐOẠN 1 — CẤP NGUỒN LẦN ĐẦU ("SMOKE TEST" HẠN DÒNG)

1. Tháo hết cảm biến ngoài, thẻ MicroSD, pin CR2032, và **nối tắt jumper E-Stop `J807`** (mô phỏng công tắc NC đóng bình thường).
2. Cài nguồn Bench: **`V = 12.0 V`**, **`I_limit = 150 mA`** (giai đoạn đầu cấp `12 V` trước khi lên `24 V` cho an toàn tối đa!).
3. Bật nguồn và quan sát ngay dòng hiển thị:
   - **PASS:** Dòng ổn định trong khoảng **`45–95 mA @ 12 V`**, đèn LED xanh nguồn **`D903 (+3V3_DIG)`** sáng, không IC nào nóng bất thường.
   - **FAIL:** Nếu nguồn nhảy sang chế độ **CC (Current Limit = 150 mA)** → **TẮT NGAY TRONG 2 GIÂY**, đo nhiệt từng khu vực bằng camera nhiệt / cồn IPA để tìm điểm chập.
4. Nếu `12 V` ổn định, tăng nguồn lên **`24.0 V` (`I_limit = 200 mA`)** và đo toàn bộ bảng điện áp chuẩn sau:

| Rail / Testpoint | Giá trị lý thuyết | Dải PASS cho phép | Ghi chú đo kiểm |
| :--- | :---: | :---: | :--- |
| `VIN_PROT` (sau `Q1`) | `23.98 V` | `23.90 – 24.00 V` | Sụt áp qua `Q1` phải `< 50 mV` |
| `PG_5V` (`U2.4`) | `5.016 V` | `> 4.5 V` | Xác nhận Power Sequencing hoạt động |
| **`+5V_SYS`** | **`5.016 V`** | **`4.92 – 5.12 V`** | `R3=100k / R4=24.9k` |
| **`+3V3_DIG`** | **`3.318 V`** | **`3.25 – 3.38 V`** | `R5=33.2k / R6=10k` |
| **`+3V3_ANA`** | **`3.300 V`** | **`3.26 – 3.34 V`** | Gợn đo AC-coupled `< 1 mVpp` |
| **`VREF_2V5` (`U302.6`)** | **`2.5000 V`** | **`2.498 – 2.502 V`** | Chuẩn đo cho ADC 24-bit `ADS124S08` |
| `+5V_ISO1` / `+5V_ISO2` | `5.00 V` | `4.75 – 5.25 V` | Đo tương đối với `GND_ISO1` / `GND_ISO2` |
| `MCU_NRST` (`U6.1`) | `3.318 V` | `> 3.1 V` | Nhấn `SW1` hoặc `SW201` phải tụt về `0 V` |
| `V_OVLD_REF` (`R888/R889`) | `2.815 V` | `2.76 – 2.87 V` | Ngưỡng cắt `2.815 A` trên `U807` |
| **`+V_ACT_SAFE`** *(khi `J807` đóng)* | `23.98 V` | `23.85 – 24.00 V` | LED xanh `D843 (ACT_SAFE_OK)` sáng |

5. **Test ngược cực an toàn (tùy chọn với `I_limit = 100 mA`):** Đảo ngược dây `-12 V` vào `J1` trong 3 giây → dòng phải `≈ 0 mA`, `VIN_PROT = 0.00 V`, cầu chì `F1` không đứt!

---

## GIAI ĐOẠN 2 — NẠP CODE, SWD, QUÉT BUS I2C & GIAO TIẾP 2 MCU

1. **Kết nối ST-Link vào `J202` (`SWD`):** Mở STM32CubeProgrammer → xác nhận nhận diện đúng Chip ID **`STM32H563ZIT6` (`0x484`)**, 2 MB Flash.
2. **Nạp firmware kiểm tra ngoại vi:**
   - Xác nhận LED `D902 (PB9)` nhấp nháy `1 Hz`, nút `SW901 (PE0)` đọc được ngắt, còi `LS901 (PB8)` kêu `4.0 kHz` rõ tiếng.
   - Xác nhận `USB-C (J203)` báo `USB_VBUS_DET (PC5)` mức cao (`~3.0 V`) khi cắm cáp PC.
3. **Kiểm tra Quét Địa Chỉ I2C (I2C Bus Scan — bắt buộc thấy đủ thiết bị):**
   - **Bus `I2C1` (`PB6/PB7`):**
     - `0x40` → `U5 (INA238AIDGSR)` — đọc `VBUS ≈ 24.0 V`, `I_BUS ≈ 50 mA`.
     - `0x68` → `U704 (DS3231MZ+TRL)` — lắp pin `CR2032` vào `BT701`, rút điện 1 phút, bật lại kiểm tra đồng hồ vẫn chạy đúng giây.
     - `0x3C` → Màn hình OLED / LCD 3.3V trên `J901` *(nếu gắn)*.
   - **Bus `I2C2` (`PF1/PF0`):**
     - `0x20` → `U801 (TCA9535PWR)` — kiểm tra bit `P17 (ACT_SAFE_OK) = 1`, `P16 (OVLD_FAULT_N) = 1`.
     - `0x2A` → `U504 (NAU7802SGI)` — xác nhận bật LDO nội đo được điện áp kích cầu `V_BRG_EXC` trên `J509`.
4. **Kiểm tra `ESP32-S3` (`U203`) & Cầu `USART6`:**
   - Nối USB-UART vào `J206`, nhấn `BOOT0/EN`, nạp `app_main_esp32s3.c`.
   - Chạy công cụ **`agricore_hil_console.py --live`** trên PC: xác nhận nhận đúng gói tin nhị phân `40 bytes` (`0xAA 0x55 ... CRC-16 PASS`) đều đặn không rớt gói!

---

## GIAI ĐOẠN 3 — KIỂM THỬ 7 CỤM CẢM BIẾN, BIST & BỘ NHỚ OFFLINE

1. **Khối Analog 24-bit & BIST (`BLK03`):**
   - Đọc `ADS124S08` (`SPI1`): xác nhận `DEV_ID[2:0] == 0x00`.
   - Quét 8 kênh chuẩn nội bộ `U305 (TMUX1108 → AIN8)`:
     - `GND`: `0.000 ± 0.002 V` | `VREF_HALF`: `1.250 ± 0.003 V` | `VREF_2V5`: `2.500 ± 0.003 V` | `BIST_RCAL`: `0.2273 ± 0.002 V`.
   - Bật `U306` (`BIST_OS_EN = 1`) khi để hở `J401`: xác nhận `ADC_CH0` nhảy lên **`> 2.90 V`** (BIST báo **`OPEN_WIRE`**); nối tắt `J401.3` xuống `GND`: xác nhận `< 0.15 V` (BIST báo **`SHORT_GND`**).
   - Bơm thử `5.000 V` vào `AI_CH0` (`0–10 V`): đọc ra `0.996 V` tại ADC → giải mã thành **`5.000 ± 0.015 V`**.
   - Bơm thử `12.00 mA` vào `AI_CH4` (`4–20 mA`): đọc ra **`1.200 ± 0.005 V`** qua shunt `100 Ω`.
2. **Nguồn xung cảm biến đất (`+5V_SOIL_SW`, `BLK04`):**
   - Kéo `PF13 = HIGH` → đo `+5V_SOIL_SW` tại `J401.1` = `5.0 V`; kéo `PF13 = LOW` → về `0.0 V`.
3. **Lưu trữ Offline (`BLK07`):**
   - **FRAM (`FM25V02A-G`, `SPI1`):** Ghi mẫu `0xA55A` + CRC vào địa chỉ `0x0000`, tắt nguồn, bật lại đọc khớp 100%.
   - **MicroSD (`SDMMC1`):** Kéo `PF10 (SD_PWR_EN) = HIGH` → đo `+3V3_SD = 3.30 V`, mount FAT32, tạo file `test.csv`, kéo `PF10 = LOW` xác nhận `+3V3_SD = 0.00 V` (không bị rò nguồn ma!).
4. **Truyền thông (`BLK06`):**
   - **RS-485 (`J601` / `J602`):** Đóng jumper `JP601/JP602` (`120 Ω`), nối chéo `CH1 ↔ CH2` truyền 100 frame Modbus kiểm tra `0` lỗi CRC.
   - **CAN FD (`J603`):** Đóng `JP603`, nối USB-CAN adapter test truyền/nhận ở 500 kbps / 2 Mbps.
   - **LoRa `SX1262` (`SPI2`):** Gắn anten `915 MHz` vào `J605` *(tuyệt đối KHÔNG phát TX khi chưa gắn anten!)* → gọi `GetStatus()` kiểm tra chip sẵn sàng.

---

## GIAI ĐOẠN 4 — KIỂM THỬ KHÓA AN TOÀN CỨNG `ACT_SAFE` & TẢI VAN/BƠM (`BLK08`)

1. **Test 6 kênh Van (`VALVE_CH1..6`) & 8 kênh DO cách ly (`DO1..8`):**
   - Bật từng kênh 1 với tải đèn LED/trở giả `1 kΩ`: xác nhận đúng LED chỉ thị sáng và điện áp cực D kéo xuống `0 V`.
2. **Test E-Stop phần cứng (`J807`):**
   - Đang bật `VALVE_CH1 = ON` và `PUMP_EN = ON` → **Rút jumper E-Stop `J807`**.
   - **Tiêu chí PASS:** `+V_ACT_SAFE` rơi về `0 V` ngay lập tức, `+3V3_DO_EN` rơi về `0 V` cắt toàn bộ 8 DO, LED `D843` tắt, STM32 nhận ngắt EXTI `PD7`, trạng thái FSM nhảy sang `HW_SAFETY_LOCKOUT` (không tự chạy lại khi cắm `J807` nếu chưa nhấn nút xác nhận `SW901`!).
3. **Test cắt quá dòng cứng `2.80 A` (`U806 INA240A2 + U807 TLV1702AIDR`):**
   - Nâng dòng giới hạn nguồn Bench lên `4.0 A @ 24.0 V`.
   - Kẹp que đo Oscilloscope: Kênh 1 vào `V_ACT_CUR` (`PC3`), Kênh 2 vào `+V_ACT_SAFE`.
   - Nối tải điện tử vào `VALVE_OUT_1` (hoặc `+V_ACT_SAFE`) và tăng dần dòng:
     - Ở `1.00 A`: `V_ACT_CUR = 1.00 ± 0.02 V`, `+V_ACT_SAFE = 23.9 V` (**GIỮ ON**).
     - Ở `2.50 A`: `V_ACT_CUR = 2.50 ± 0.03 V`, `+V_ACT_SAFE = 23.9 V` (**GIỮ ON**).
     - Vượt **`2.815 A`** (`~2.82 V`): **PASS** khi `+V_ACT_SAFE` sập về `0 V` trong **`< 15 µs`**, ngắt EXTI `PE15` (`OVLD_FAULT_N`) khóa sạch `VALVE_CH1..6`, và không xảy ra dao động chattering nóng `Q808`!

---

## PHIẾU KÝ DUYỆT BRING-UP REV.1 (In ra bàn lab khi nhận mạch)

- **Serial Board:** `AGRI-CORE-R1-001` | **Ngày test:** `____/____/202_` | **Người thực hiện:** `Phan Trần Duy Khương`
- [ ] Giai đoạn 0 (Nguội & 5 miền GND cách ly `> 10 MΩ`) — **PASS / FAIL**
- [ ] Giai đoạn 1 (Smoke Test & 10 rail điện áp chuẩn) — **PASS / FAIL**
- [ ] Giai đoạn 2 (SWD STM32H563, 5 thiết bị I2C, ESP32-S3 CRC-16) — **PASS / FAIL**
- [ ] Giai đoạn 3 (ADS124S08 24-bit, BIST Open/Short, FRAM, MicroSD, RS-485, LoRa) — **PASS / FAIL**
- [ ] Giai đoạn 4 (E-Stop cứng & Cắt quá dòng `2.815 A` `< 15 µs`) — **PASS / FAIL**
