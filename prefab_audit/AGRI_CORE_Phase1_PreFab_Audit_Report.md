# AGRI-CORE Rev.1 — Báo Cáo Kiểm Toán Pre-Fab (Khối 1)

**Dự án:** AGRI-CORE Main PCB 6 lớp (`186.69 × 144.27 mm`, 9 khối chức năng `BLK01`–`BLK09`)
**Phạm vi kiểm toán:** Gộp Master BOM (`819` linh kiện / `163` mã MPN), kiểm tra vòng đời & giá linh kiện, soi mạch điện & điện áp ngưỡng từng khối, tính toán Power Budget & Thermal Budget trong vỏ kín ABS (`224.7 × 171.3 × 38 mm`).

---

## 1. Các Lỗi Nghiêm Trọng & Quan Trọng Phát Hiện Trước Khi In Mạch (Cần Xử Lý Ngay!)

Toàn bộ các lỗi bên dưới đều đã được **kiểm chứng trực tiếp trên file schematic `.SchDoc`, 9 file BOM gốc và datasheet chính hãng** — đặc biệt **4/5 lỗi có thể sửa ngay trên BOM mà KHÔNG cần sửa layout PCB**!

| Mức độ | Vị trí | Vấn đề phát hiện | Tác động nếu in mạch ngay | Cách sửa chuẩn xác (Zero-PCB-Change) |
| :---: | :--- | :--- | :--- | :--- |
| 🔴 **CRITICAL #1** | `BLK08_FN04` (`U807`) | **`LM393BDR` vi phạm dải điện áp đầu vào chung ($V_{ICR}$)!** File `BLK08_FN04.SchDoc` cấp nguồn `+3V3_DIG` (`3.318 V`) cho `U807`, trong khi cầu chia `R888/R889` (`10k/56k`) đặt ngưỡng so sánh ở **`2.815 V`**. Theo datasheet TI `LM393B`, $V_{ICR(\max)} = V_{CC} - 1.5\text{ V} = 1.82\text{ V}$ (ở 25°C) và $V_{CC} - 2.0\text{ V} = 1.32\text{ V}$ (toàn dải nhiệt). | Cả 2 ngõ vào `U807A` đều vượt trần $V_{ICR}$ `+1.0` đến `+1.5 V` → tầng vi sai PNP khóa cứng → **mạch cắt quá dòng cứng `2.80 A` (`ACT_SAFE`) sẽ KHÔNG HOẠT ĐỘNG trên mạch thật!** | Đổi BOM `U807`: `LM393BDR` → **`TLV1702AIDR`** (TI dual Rail-to-Rail input, open-drain, **giống hệt sơ đồ chân SOIC-8 100%**, không cần sửa PCB!). |
| 🔴 **CRITICAL #2** | `BLK05_FN01` (`D501`) | **`SMBJ24CA` đặt trực tiếp trên rail `VIN_PROT` (`+VIN_WTR`).** Hệ 24V pin LiFePO₄ / Solar khi sạc nổi đạt **`28.8–29.2 VDC`**, trong khi `SMBJ24CA` có $V_{RWM} = 24.0\text{ V}$ và đánh thủng ngay từ $V_{BR(\min)} = \mathbf{26.7\text{ V}}$! | Cắm nguồn 24V solar là `D501` dẫn kẹp liên tục, nhảy cầu chì `F501` (500 mA PPTC) và cháy nóng diode. | Đổi BOM `D501`: `SMBJ24CA` → **`SMBJ33CA`** (cùng vỏ DO-214AA SMB, trùng mã đã dùng ở `BLK01`/`BLK06`/`BLK08`). |
| 🔴 **CRITICAL #3** | `BLK08_FN04` (`U807A` + `Q808`) | **Thiếu chốt SR-Latch cứng trên `ACT_SAFE_OK` → Nguy cơ dao động đóng/ngắt (Chattering) khi ngắn mạch!** Khi quá `2.80 A`, `Q808` ngắt `+V_ACT_SAFE` → dòng qua `R884` về `0 A` ngay lập tức → `INA240A2` về `0 V` → `U807A` (chỉ có trễ `R891 = 1 MΩ` ~50 mV) bật lại `Q808` ngay sau vài µs. | Nếu chạm chập trực tiếp dây `+V_ACT_SAFE` xuống GND, `Q808` (`DMP6050SSD`) đóng/ngắt ở hàng chục kHz vào tải ngắn mạch đến khi cháy MOSFET hoặc đứt cầu chì `F801` (3A). | **Bước 1 (Khối 2):** Mô phỏng SPICE đo thời gian sống sót & biên độ dao động.<br>**Bước 2 (Khối 3):** Viết ngắt cứng `EXTI` (`DI_CH7`) tắt toàn bộ `VALVE_CH1..6` trong `< 20 µs`.<br>**Bước 3 (Khuyến nghị Rev.1/Rev.2):** Nếu còn chỉnh Altium, thêm mạch chốt Latch / trễ hồi phục RC (`~500 ms` hiccup) dùng nửa trống `U807B`! |
| 🔴 **CRITICAL #4** | `BLK02_FN03` (`U203`) | **`ESP32-S3-WROOM-2-N16R8V` đã chính thức EOL (ngừng sản xuất)** trên Espressif/DigiKey/Mouser (cả bản `-N32R8V` cũng đã EOL). | Không mua được linh kiện chính hãng khi đặt gia công PCBA. | Đổi BOM `U203` → **`ESP32-S3-WROOM-2-N32R16V`** (Active flagship, **giống hệt footprint 41-pad `18.0 × 25.5 mm`**, nâng cấp lên 32 MB Flash / 16 MB PSRAM, không cần sửa PCB!). |
| 🟠 **HIGH #5** | `BLK06_FN01` (`R602, R610`) | **Điện trở `0805` (`RC0805FR-071ML`, điện áp làm việc tối đa `150 V`, creepage ~`1.0 mm`) bắc ngang rào cách ly `3 kVDC / 5 kVrms` RS-485** song song tụ `C605/C610` (`1 nF / 2 kV 1206`). | Phá vỡ hoàn toàn khoảng cách cách ly điện áp cao khi có xung sét cảm ứng > 300–400 V trên dây RS-485. | Đánh dấu **`R602, R610 = DNP`** (không hàn) trên BOM lắp ráp Rev.1 (`C605/C610` đã đủ khử nhiễu EMI cao tần). |
| 🟡 **MEDIUM #6** | `BLK02_Mouser_BOM.csv` | **Lỗi cú pháp CSV (thiếu dấu ngoặc kép)** tại dòng 32 (`R205,R207,R209`) & dòng 33 (`R206,R208`), làm lệch cột `Quantity` thành `207` và `208` con trở! Ngoài ra `BLK01` dùng ký hiệu `R13..R18`. | Tải file BOM gốc lên Mouser/JLCPCB sẽ đặt nhầm số lượng và sai MPN. | **Đã sửa sạch 100%** trong file hợp nhất [`AGRI_CORE_Master_BOM_v1_Clean.csv`](./AGRI_CORE_Master_BOM_v1_Clean.csv). |
| 🟡 **MEDIUM #7** | `BLK09_FN01` (`J901`) vs Vỏ 3D | Header màn hình `J901` cấp **`+3V3_DIG`** (chuẩn OLED 0.96"/1.3" `0x3C`), trong khi vỏ hộp SolidWorks thiết kế hốc cho **LCD 20×4 I2C** (đa số LCD 20×4 phổ thông cần **`+5V`** cho tương phản & đèn nền). | Gắn LCD 20×4 bản 5V vào `J901` (`3.3V`) sẽ tối mờ không đọc được chữ. | Mua đúng loại **LCD 20×4 I2C bản 3.3V** (có IC bơm áp tích hợp) hoặc cấp dây nguồn riêng từ `+5V_SYS` (lưu ý kéo I2C về 3.3V). |

---

## 2. Kết Quả Hợp Nhất Master BOM & Dự Toán Chi Phí Rev.1

- **Tổng linh kiện trong 9 BOM khối:** **`817` linh kiện** (`815` hàn + `2` DNP sẵn `C632, C633`; nếu đánh dấu thêm `R602, R610 = DNP` thì còn `813` hàn + `4` DNP; chênh `2` so với `819` trên PCB là các phần tử phụ/Net-Tie không nằm trong BOM mua hàng), gồm **`163` mã MPN duy nhất**.
- **File Master BOM sạch:** [`PreFab_Audit/AGRI_CORE_Master_BOM_v1_Clean.csv`](./AGRI_CORE_Master_BOM_v1_Clean.csv)

### 2.1. Top linh kiện đắt tiền nhất (Giá tham khảo 1-qty DigiKey/Mouser)

| RefDes | MPN | Vai trò | Giá lẻ (~USD) | Ghi chú thay thế / Tối ưu |
| :--- | :--- | :--- | :---: | :--- |
| `U301` | `ADS124S08IPBS` | ADC 24-bit 12 kênh | ~$18.80 | Lõi đo lường — giữ nguyên |
| `U704` | `DS3231MZ+TRL` | RTC ±5 ppm | ~$15.99 | Có thể mua LCSC (~$3–5) hoặc dùng tạm RTC nội LSE của STM32H563 ở bản test |
| `U201` | `STM32H563ZIT6` | MCU chính Cortex-M33 | ~$12.40 | Lõi xử lý — giữ nguyên |
| `U303` | `DAC80502DRXR` | DAC 16-bit BIST | ~$10.00 | Có thể DNP ở bản test tối thiểu, hàn ở bản Full BIST |
| `U703` | `FM25V02A-G` | FRAM 256 Kbit | ~$9.80 | Có thể DNP ở bản test đầu (dùng Flash nội STM32H563) |
| `U601,U602` | `2× ISO1410BDWR` | RS-485 cách ly 5 kV | ~$10.86 | Hàn trước 1 kênh (`U601`) ở bản test để tiết kiệm |
| `U603,U604` | `2× R1SX-0505/H-R` | Nguồn cách ly 1W | ~$9.80 | Đi kèm `U601/U602` |
| `U608` | `SX1262IMLTRT` | Radio LoRa Sub-GHz | ~$9.04 | Có thể DNP ở bản test đầu nếu chưa test RF |
| `U203` | `ESP32-S3-WROOM-2-N32R16V` | Wi-Fi/BLE Co-MCU | ~$5.50 | **Bắt buộc thay cho bản `N16R8V` đã EOL** |
| `U5` | `INA238AIDGSR` | Giám sát nguồn 85V | ~$4.80 | Second-source pin-compatible: **`INA228AIDGSR`** (20-bit) |
| `U806` | `INA240A2DR` | Đo dòng tải `ACT_SAFE` | ~$4.21 | Giữ nguyên |
| `U2` | `LMR36520ADDAR` | Buck 65V→5V 2A | ~$4.18 | Giữ nguyên (hoặc `LMR33630ADDAR` nếu chỉ dùng ≤36V cần 3A) |
| `U302` | `REF5025AIDGKR` | Chuẩn áp 2.500V | ~$4.13 | Giữ nguyên |
| `J1..J807` | `18× Phoenix Contact` | Terminal block công nghiệp | ~$30–45 | Nếu thay bằng terminal tương thích pitch 3.81/5.08mm LCSC giảm còn **~$5–8**! |

### 2.2. Dự toán chi phí chế tạo 1 bộ hoàn chỉnh (Rev.1)

| Hạng mục | Phương án A: **Full 819 linh kiện (Mouser/DigiKey)** | Phương án B: **Tối ưu LCSC + Prototype tối thiểu (Bỏ tạm LoRa/FRAM/1 kênh RS485/Phoenix)** |
| :--- | :---: | :---: |
| **Gia công PCB 6 lớp (`187×145 mm`, 5 tấm, JLCPCB JLC06161H-3313, ENIG)** | ~$55 – $75 *(cho 5 tấm)* | ~$55 – $75 *(cho 5 tấm)* |
| **Linh kiện cho 1 board** | ~$220 – $260 | **~$95 – $135** *(tiết kiệm ~50% cho bản Rev.1 bring-up!)* |
| **In 3D vỏ hộp ABS (`224.7 × 171.3 × 38 mm`)** | ~$15 – $25 | ~$15 – $25 |
| **Tổng dự kiến làm sống 1 bộ Rev.1** | **~$290 – $360** | **~$165 – $235** |

---

## 3. Phân Tích Power Budget & Thermal Budget (Vỏ Kín ABS @ Nhà Kính 45°C)

### 3.1. Bảng cân bằng dòng điện các rail nguồn

| Rail nguồn | IC cấp nguồn | Giới hạn tối đa | Trạng thái Nghỉ (Idle) | Tải đỉnh Cơ bản *(STM32 + ESP32 TX + LoRa TX + SD + cảm biến nền)* | Tải đỉnh Full Mở rộng *(+ `05_OPT` + `06_VIS` + 6 nhánh 5V)* | Đánh giá |
| :--- | :--- | :---: | :---: | :---: | :---: | :---: |
| **`+3V3_DIG`** | `U3` (`TPS563201`) | `3,000 mA` | `41 mA` | `836 mA` | `1,421 mA` | 🟢 **Dư tải tốt (47%)** |
| **`+3V3_ANA`** | `U4` (`TPS7A2033` LDO) | `300 mA` *(nhiệt giới hạn ≤ 150 mA)* | `12 mA` | `38 mA` | `120 mA` | 🟢 **An toàn** *(không rút > 150 mA để giữ $T_J < 105^\circ\text{C}$)* |
| **`+5V_SYS`** | `U2` (`LMR36520ADDAR`) | **`2,000 mA`** | `124 mA` | **`1,077 mA`** *(54%)* | **`2,974 mA`** *(QUÁ TẢI!)* | 🟡 **Đạt cho bản Cơ bản; KHÔNG cấp tải nặng đồng thời cả 6 cổng 5V + Vision!** |
| **`+V_ACT_SAFE`** | `Q808` (`DMP6050SSD`) | `2,800 mA` trip / `3 A` fuse | `0 mA` | `1,500–2,500 mA` | `2,800 mA` cắt cứng | 🟢 **Đạt** *(sau khi đổi `U807` → `TLV1702AIDR`)* |

### 3.2. Phân tích nhiệt độ vỏ hộp kín ngoài nhà kính ($T_{amb} = 45^\circ\text{C}$)
- **Diện tích tản nhiệt vỏ ABS (`224.7 × 171.3 × 38 mm`):** $A = 1,070.8\text{ cm}^2 = 0.107\text{ m}^2$.
- **Tổng công suất tỏa nhiệt liên tục trên PCB (chạy tải cơ bản):** $P_{loss} \approx 2.77\text{ W}$ → Độ tăng nhiệt không khí bên trong vỏ kín $\Delta T_{box} \approx +3.2^\circ\text{C}$ → **$T_{inside} \approx 48.2^\circ\text{C}$**.
- **Nhiệt độ tiếp giáp ($T_J$) các linh kiện nóng nhất ở $T_{inside} = 48.2^\circ\text{C}$:**
  - `U2` (`LMR36520`, `0.74 W`, HSOIC-8 EP ~45°C/W trên PCB 6 lớp): $T_J \approx \mathbf{81.4^\circ\text{C}}$ (giới hạn `150°C`) → 🟢 **PASS**
  - `U3` (`TPS563201`, `0.31 W`, SOT-23-6 ~85°C/W): $T_J \approx \mathbf{74.4^\circ\text{C}}$ (giới hạn `125°C`) → 🟢 **PASS**
  - `U4` (`TPS7A2033`, `0.065 W` nền / `0.206 W` @ 120 mA, SOT-23-5 ~212°C/W): $T_J \approx \mathbf{62.0^\circ\text{C}}$ nền / **`91.9°C`** @ 120 mA (giới hạn `125°C`) → 🟢 **PASS**
  - `Q808` (`DMP6050SSD-13`, `0.28 W` @ 2.5 A): $T_J \approx \mathbf{65.6^\circ\text{C}}$ (giới hạn `150°C`) → 🟢 **PASS**
- **Khuyến nghị cơ khí:** Không cần quạt tản nhiệt, nhưng **rất nên gắn thêm 1 van thở cân bằng áp IP65 (M12 ePTFE breathable vent)** trên đáy vỏ hộp để chống đọng sương bên trong khi chênh lệch nhiệt ngày/đêm trong nhà kính.

---

## 4. Kiểm Tra Thạch Anh, Cách Ly & Trở Kháng 6 Lớp

1. **Thạch anh (`BLK02` & `BLK06`):**
   - `Y202` (`32.768 kHz`, $C_L = 12.5\text{ pF}$, `C224/C225 = 18 pF`): $C_{eff} \approx 9.0 + 3.5 = 12.5\text{ pF}$ → 🟢 **Chuẩn xác**.
   - `Y201` (`25 MHz`, $C_L = 10\text{ pF}$, `C222/C223 = 15 pF`): $C_{eff} \approx 7.5 + 4.0 = 11.5\text{ pF}$ (chấp nhận được; nếu muốn chuẩn tuyệt đối đổi sang `12 pF`).
   - `Y601` (`SX1262` `32 MHz`, $C_L = 8\text{ pF}$): `SX1262` dùng tụ trim nội (`XTA/XTB`), không cần tụ ngoài → 🟢 **Chuẩn xác**.
2. **Định mức cách ly thực tế cổng RS-485:**
   - `ISO1410BDWR` chịu `5 kVrms`, nhưng `R1SX-0505/H-R` chịu `3 kVDC` (`~2.1 kVrms`) và tụ Y `C605/C610` chịu `2 kV`. Do đó **mức cách ly toàn hệ thống của cổng RS-485 là `2 kV / 3 kVDC`** (đã rất an toàn cho hệ 24V nông nghiệp; chỉ cần **DNP `R602/R610`** để không phá rào cách ly).
3. **Stackup 6 lớp xưởng in (`JLCPCB JLC06161H-3313`):**
   - Khi xuất Gerber ở Khối 5, cần chọn đúng tùy chọn **Impedance Control (JLC06161H-3313)** và kiểm tra lại độ rộng đường **LoRa `50 Ω`** (từ `U609 -> U610 -> J605`), **USB-C `90 Ω`** (`J203 -> U202 -> U201`), **RS-485 / CAN FD `120 Ω`**.

---

## 5. Bước Tiếp Theo Đề Xuất (Khối 2)
Chuyển sang **Khối 2 — Mô phỏng SPICE mạch thật (`ACT_SAFE` với `LM393B` cũ vs `TLV1702` mới + bài toán chống chattering khi ngắn mạch + mạch đo pH/EC & bảo vệ 24V)** để kiểm chứng bằng sóng điện áp/dòng điện thực tế trước khi chốt sửa nhỏ trên Altium và bước vào viết **Firmware Embedded C (Khối 3)**!
