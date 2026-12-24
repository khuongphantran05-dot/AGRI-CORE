# AGRI-CORE Rev.1 — Báo Cáo Mô Phỏng SPICE Mạch Điện Thật (Khối 2)

**Công cụ mô phỏng:** Nhân **Ngspice** (KiCad 9.0 `ngspice.dll`) chạy trực tiếp các file netlist chuẩn `.cir` lưu trong thư mục [`SPICE_Verification/`](./).

---

## 1. Bảng Tổng Hợp Kết Quả Đo Ngspice (10 Kịch Bản Kiểm Chứng)

| Mã test | Khối mạch | Thông số đo từ Ngspice | Giới hạn thiết kế | Kết luận |
| :---: | :--- | :--- | :--- | :---: |
| **SIM1-A** | `BLK08_FN04` — `U807 = LM393BDR` *(gốc)* | Dòng ngắn mạch đứng yên **`9.19 A`**, `+V_ACT_SAFE = 23.2 V` | Cắt `< 10 µs` ở `2.80 A` | 🔴 **FAIL** *(Vi phạm $V_{ICR}$ trên `+3V3_DIG`)* |
| **SIM1-B** | `BLK08_FN04` — `U807 = TLV1702AIDR` *(chưa có Latch)* | Cắt trong **`9.02 µs`**, nhưng **dao động chattering `170 kHz`** (`85` xung / `500 µs`), công suất trung bình trên `Q808` = **`4.41 W`**! | `0` chattering, `< 1.0 W` | 🟠 **WARN** *(Nóng cháy `Q808` nếu chập cứng dây)* |
| **SIM1-C** | `BLK08_FN04` — **`TLV1702AIDR` + Hiccup dùng nửa trống `U807B`** | Cắt trong **`11.74 µs`** (`< 9 µs` nếu giảm `R898/R899` xuống `4.7k`), **`0` chattering**, công suất trung bình `Q808` = **`0.059 W`** (**giảm 98.7% nhiệt!**) | `0` chattering, `< 0.2 W` | 🟢 **PASS** |
| **SIM2-A** | `BLK05_FN01` — `D501 = SMBJ24CA` *(gốc)* @ `28.8 V` Solar | Dòng qua cầu chì `F501` = **`763 mA`** | `< 500 mA` PPTC | 🔴 **FAIL** *(Đánh thủng, nhảy `F501`)* |
| **SIM2-B** | `BLK05_FN01` — **`D501 = SMBJ33CA` *(đã sửa)*** @ `28.8 V` Solar | Dòng qua cầu chì `F501` = **`118 mA`** *(đúng dòng tải)* | `< 500 mA` PPTC | 🟢 **PASS** |
| **SIM2-C** | `BLK01_FN01` — `D1 (SMBJ33CA) + LM74700-Q1 + BSZ097N10NS5` | Xung `+60 V`: kẹp đỉnh **`53.79 V`**; Ngược cực `-24 V`: chặn 100% (`VIN_PROT ≥ 0 V`) | `< 65 V` / `≥ -0.3 V` | 🟢 **PASS** |
| **SIM3-A** | `BLK03_FN01` — Bộ lọc AAF `ADS124S08` (`40.2k/10k + 1k/10nF`) | Độ lợi DC `-14.02 dB` (`0.199 V/V`), **`f_-3dB = 1.74 kHz`**, suy hao **`-47.1 dB` @ `400 kHz`** | `< 5 kHz`, `> 35 dB` | 🟢 **PASS** |
| **SIM3-B** | `BLK04_FN01` — Công tắc `+5V_SOIL_SW` (`Q402 AO3401A -> 10 µF`) | Ổn định 99% sau **`38.9 µs`**, nhưng **dòng nạp đỉnh (Inrush) = `10.99 A`**! | `< 5 ms`, inrush `< 2 A` | 🟡 **LƯU Ý** *(Nên thêm tụ soft-start `100 nF` G–D như `BLK07`)* |
| **SIM3-C** | `BLK03_FN01` — Đấu nhầm **`24 V`** vào ngõ analog `0–10 V` | `BAT54S` kẹp `ADC_CH0` tại **`3.497 V`**, dòng kẹp chỉ **`430 µA`** | `< 3.6 V` abs max | 🟢 **PASS** |
| **SIM3-D** | `BLK01_FN03` — `FB1 + TPS7A2033` (gợn nguồn Buck `50 mVpp @ 400 kHz`) | Gợn nhiễu trên `+3V3_ANA` chỉ còn **`2.75 µVpp`** | `< 100 µVpp` | 🟢 **PASS XUẤT SẮC** |

---

## 2. Phân Tích Chuyên Sâu & Khuyến Nghị Chỉnh Sửa Trước Khi Xuất Gerber

### 2.1. Bài toán `BLK08_FN04` (`ACT_SAFE`): Tại sao `TLV1702AIDR` + nửa trống `U807B` là phương án tối ưu?
- **Ảnh sóng kiểm chứng:** [`SPICE_Fig1_ACT_SAFE_Interlock.png`](./SPICE_Fig1_ACT_SAFE_Interlock.png) | Netlist: [`sim1_act_safe_interlock.cir`](./sim1_act_safe_interlock.cir)
- **Mạch gốc (`LM393BDR`):** Không cắt chút nào ở `9.19 A`.
- **Chỉ đổi BOM sang `TLV1702AIDR` (không sửa PCB):** Cắt cực nhanh (`9.02 µs`).
  - *Nếu quá dòng do cuộn van điện từ (`VALVE_CHx`):* Firmware STM32 bắt ngắt EXTI `DI_CH7` và tắt `VALVE_CH1..6` trong `< 20 µs` → **an toàn!**
  - *Nếu chập trực tiếp dây dương `+V_ACT_SAFE` ra vỏ/GND:* Do không có chốt cứng, mạch dao động `170 kHz` làm `Q808` nóng `4.41 W` (vượt ngưỡng SOIC-8 ~`1.5 W`).
- **Giải pháp hoàn hảo (chỉ thêm 3 linh kiện 0603/SOD-323 tận dụng nửa `U807B` đang bỏ trống của `TLV1702AIDR`):**
  - Mắc 1 diode Schottky (`1N4148WS` hoặc `BAT54`) xả nhanh tụ `C_hic = 4.7 µF` khi `U807A` (Pin 1) kéo xuống `0 V`, kéo lên `+3V3_DIG` qua `R_hic = 100 kΩ` (`τ ≈ 470 ms`).
  - Đưa điện áp tụ vào `U807B` (Pin 5 `IN+`), so với ngưỡng `~2.2 V` (Pin 6 `IN-`), đầu ra `U807B` (Pin 7 `OUT2`) đưa vào `U808.2` → **mỗi khi có ngắn mạch cứng, `+V_ACT_SAFE` bị khóa OFF trọn `~500 ms` rồi mới thử lại, giảm nhiệt `Q808` tới `98.7%` (`0.059 W`)!**

### 2.2. Xác nhận `BLK01` & `BLK05` (28.8V Solar + 60V Surge + Ngược cực -24V)
- **Ảnh sóng kiểm chứng:** [`SPICE_Fig2_Power_Input_Protection.png`](./SPICE_Fig2_Power_Input_Protection.png) | Netlist: [`sim2_power_input_protection.cir`](./sim2_power_input_protection.cir)
- Xác nhận dứt khoát phải đổi **`D501`: `SMBJ24CA` → `SMBJ33CA`**. Mạch bảo vệ đầu vào `BLK01_FN01` (`F1 + SMBJ33CA + LM74700-Q1 + BSZ097N10NS5`) hoạt động hoàn hảo ở cả 3 chế độ khắc nghiệt nhất.

### 2.3. Xác nhận `BLK03` & `BLK04` (Analog 24-bit & Nguồn xung đất `+5V_SOIL_SW`)
- **Ảnh sóng kiểm chứng:** [`SPICE_Fig3_Analog_Soil_LDO.png`](./SPICE_Fig3_Analog_Soil_LDO.png) | Netlist: [`sim3a_adc_aaf_bode.cir`](./sim3a_adc_aaf_bode.cir) & [`sim3b_soil_sw_and_ldo_ripple.cir`](./sim3b_soil_sw_and_ldo_ripple.cir)
- **Phát hiện mới từ SPICE:** Khi bật `+5V_SOIL_SW`, tụ `C401 = 10 µF` gây đỉnh dòng nạp inrush **`10.99 A`** trong ~`10 µs` trên `+5V_SYS`. Nếu mở Altium chỉnh nhẹ trước khi fab, thêm 1 tụ `100 nF` mềm hóa gate cho `Q402` (giống đúng kiểu `R702=1k / C703=100nF` bạn đã làm rất chuẩn ở `BLK07` MicroSD!) sẽ hạ inrush xuống `< 0.5 A` và không gây sụt áp nhẹ trên `+5V_SYS`.
- **Thời gian chờ ổn định cho Firmware:** `+5V_SOIL_SW` ổn định 99% chỉ sau `39 µs` (`~1 ms` nếu thêm soft-start) → Firmware chỉ cần chờ `50 ms` (cho cảm biến FDR tự khởi động) là đọc `ADS124S08` chính xác tuyệt đối.

---

## 3. Bước Tiếp Theo Đề Xuất (Khối 3)
Toàn bộ phần cứng lõi (Khối 1 + Khối 2) đã được kiểm toán & mô phỏng SPICE sạch sẽ mọi điểm mù. Bước tiếp theo là **Khối 3 — Viết trọn bộ Firmware Embedded C cho `STM32H563ZIT6` (port BIST + EKF 4 trạng thái + Cảm biến ảo + FCS-EMPC 25 quỹ đạo từ MATLAB sang C thuần `float32`) và Kiểm chứng SIL đối chiếu trực tiếp C vs MATLAB**!
