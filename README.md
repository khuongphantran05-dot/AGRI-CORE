# AGRI-CORE — Industrial 6-Layer Precision Agriculture Controller

[![Status](https://img.shields.io/badge/Hardware%20Status-Rev.1%20Pre--Fab%20Verified-blue)](#)
[![PCB](https://img.shields.io/badge/PCB-6--Layer%20FR--4%20%7C%20819%20Parts%20%7C%200%20DRC-brightgreen)](#hardware-architecture)
[![Firmware](https://img.shields.io/badge/Firmware-C99%20SIL%20PASS%20%7C%208.25%20KB%20Flash%20%7C%20860%20B%20RAM-success)](#embedded-c99-firmware--sil-verification)
[![DOI](https://img.shields.io/badge/Zenodo%20DOI-10.5281%2Fzenodo.25561303-0A66C2)](https://doi.org/10.5281/zenodo.25561303)
[![ORCID](https://img.shields.io/badge/ORCID-0009--0003--6763--3654-A6CE39)](https://orcid.org/0009-0003-6763-3654)

> **End-to-end industrial hardware, 3D enclosure, Ngspice circuit verification, and bare-metal Embedded C99 fault-tolerant control platform** engineered for saline, storm-prone, and remote precision agriculture deployments.
>
> **Author:** Phan Tran Duy Khuong — B.Sc. IC & Semiconductor Design, FPT University HCMC ([GitHub](https://github.com/khuongphantran05-dot) · [ORCID](https://orcid.org/0009-0003-6763-3654))

---

## Hardware Architecture

![AGRI-CORE 6-Layer PCB Hardware & Galvanic Isolation](docs/images/Fig6_PCB_6Layer_Hardware_and_Isolation.png)

| Parameter | Verified Specification |
| :--- | :--- |
| **Board Geometry & Stackup** | `186.69 × 144.27 mm`, **6-Layer FR-4** (`JLC06161H-3313` controlled impedance), `819` PCB parts (`817` BOM + mechanical), `15,319` tracks, `2,309` vias, **`0` ERC / `0` DRC / `0` Unrouted** |
| **Dual-MCU Compute** | **Main RT MCU:** `STM32H563ZIT6` (Cortex-M33 @ 250 MHz, 2 MB Flash, 640 KB SRAM)<br>**Wireless Co-MCU:** `ESP32-S3-WROOM-2-N32R16V` (Wi-Fi/BLE, 32 MB Flash, 16 MB PSRAM) |
| **Power & Isolation Domains** | `12–24 VDC` / Solar (`29.2 V` float) via `SMBJ33CA` + `LM74700-Q1` Ideal Diode (`-65 V` reverse block) → `LMR36520` (`+5V_SYS`) → `TPS563201` (`+3V3_DIG`) + `TPS7A2033` (`+3V3_ANA`, `2.75 µVpp` ripple); **5 isolated GND domains** & **7 split power planes** |
| **24-Bit Precision Sensing** | `ADS124S08` 24-bit Delta-Sigma ADC (`REF5025` `2.500 V`), `DAC80502` 16-bit BIST DAC, `2× TMUX1108` calibration/open-short MUX, pulsed `+5V_SOIL_SW` anti-electrolysis rail, `< 5 pA` `BAV199` guarded pH/EC BNC, `NAU7802` 24-bit LoadCell |
| **Hardware Safety Interlock** | MCU-independent **`ACT_SAFE`** cutoff: `INA240A2` (`1.00 V/A`) + `TLV1702AIDR` (`2.815 A` trip `< 12 µs`) + NC E-Stop loop (`J807`) gating `+V_ACT_SAFE` (`DMP6050SSD`) & `+3V3_DO_EN` |
| **Industrial Comms & Storage** | Dual isolated **RS-485** (`ISO1410BDWR` + `R1SX-0505/H-R`), **CAN FD** (`TCAN1042`), **SDI-12**, **LoRa 915 MHz** (`SX1262` + `0900FM15D0039` + `PE4259`), power-gated 4-bit **MicroSD**, **FRAM** (`FM25V02A`), **±5 ppm RTC** (`DS3231M`) |

---

## 3D Mechanical Enclosure & PCB Fit Verification (SolidWorks + Altium)

![AGRI-CORE SolidWorks 3D Enclosure and Altium Fit Check](docs/images/Fig7_SolidWorks_3D_Enclosure_and_LCD.png)

- **2-piece ABS enclosure** (`224.7 × 171.3 × 38 mm`) with sun-hooded **20×4 I2C LCD** housing (`93 × 55 mm`), side terminal/BNC cutouts, and zero mechanical collision verified via STEP import inside Altium Designer.
- **Thermal verification (`45°C` greenhouse ambient):** Continuous PCB dissipation `~2.77 W` yields internal sealed-box temperature **`48.2°C`** ($\Delta T = +3.2^\circ\text{C}$); worst-case junction temperatures (`U2: 81.4°C`, `U3: 74.4°C`, `Q808: 65.6°C`) pass with generous margin.

---

## Pre-Fab Audit & Real Ngspice Circuit Verification

Before committing Rev.1 to PCB fabrication, a full **component-level Pre-Fab Audit** ([`prefab_audit/`](prefab_audit/AGRI_CORE_Phase1_PreFab_Audit_Report.md)) and **Ngspice (`KiCad 9.0 ngspice.dll`) simulation suite** ([`spice/`](spice/AGRI_CORE_Phase2_SPICE_Report.md)) caught and resolved **5 critical hardware risks** with zero PCB respins wasted:

![Ngspice ACT_SAFE Short-Circuit Interlock Verification](docs/images/SPICE_Fig1_ACT_SAFE_Interlock.png)

1. **`U807` Comparator $V_{ICR}$ Violation (`BLK08_FN04`):** Original `LM393BDR` on `+3V3_DIG` violated $V_{ICR(\max)} = V_{CC} - 1.5\text{ V} = 1.82\text{ V}$ at the `2.815 V` trip point and stayed stuck at `9.19 A`. **Drop-in SOIC-8 fix:** `TLV1702AIDR` (rail-to-rail input) + spare `U807B` hiccup timer eliminating `170 kHz` short-circuit chattering (`Q808` average power dropped **`4.41 W → 0.059 W`, `-98.7%`**).
2. **24V Solar Float TVS Breakdown (`BLK05_FN01`):** `D501 = SMBJ24CA` broke down at `28.8 V` solar float (`763 mA > 500 mA` PPTC). **Drop-in fix:** `SMBJ33CA` (`118 mA` normal load; `+60 V` surge clamped to `53.79 V`; `-24 V` reverse polarity blocked 100%).
3. **EOL Supply Chain Catch (`BLK02_FN03`):** Replaced EOL `ESP32-S3-WROOM-2-N16R8V` with active drop-in **`ESP32-S3-WROOM-2-N32R16V`** (identical 41-pad footprint).
4. **RS-485 Isolation Barrier Integrity (`BLK06_FN01`):** Marked `0805` `150 V` resistors `R602/R610 = DNP` to preserve `3 kVDC` isolation across `C605/C610`.
5. **24-Bit Analog Conditioning (`BLK01/03/04`):** Verified `ADS124S08` AAF (`f_-3dB = 1.74 kHz`, **`-47.1 dB @ 400 kHz`**), accidental `24 V` miswire clamp (**`3.497 V` @ `430 µA`**), and `+3V3_ANA` ripple (**`2.75 µVpp`**).

> Open [`spice/AGRI_CORE_SPICE_Interactive_Viewer.html`](spice/AGRI_CORE_SPICE_Interactive_Viewer.html) locally in any browser for an interactive offline Ngspice oscilloscope & Bode viewer.

---

## Embedded C99 Firmware & SIL Verification

All 4 control & diagnostic algorithms (6-Class BIST, 4-State Coupled EKF with Salinity Decoupling & Virtual Sensor Fallback, 25-Trajectory FCS-EMPC, Safety Supervisor FSM, and CRC-16/CCITT Inter-MCU Link) are implemented in **strict portable C99** (`-std=c99 -Os -Wall -Wextra -Werror -Wconversion`, **zero `malloc` / zero heap**) inside [`firmware/`](firmware/README_FIRMWARE.md):

| Verification Metric | Measured Embedded C99 (`float32`) | Target / Reference | Status |
| :--- | :---: | :---: | :---: |
| **Core Engine Flash (`.text + .data`, `-Os`)** | **`8,448 bytes` (`8.25 KB`)** | `< 32 KB` (`0.40%` of STM32H563) | **PASS** |
| **Core Static SRAM (`0 malloc`)** | **`860 bytes` (`0.84 KB`)** | `<= 2.2 KB` (`0.13%` of STM32H563) | **PASS** |
| **14-Day Harsh EKF VWC RMSE (Normal / 48-h Virtual)** | **`0.354%` / `0.332%`** | `~0.35%` (vs `5.58%` raw FDR) | **PASS** |
| **1,200-Trial Live 6-Class BIST Accuracy** | **`99.75%`** (`1,197 / 1,200`) | `>= 98.5%` | **PASS** |
| **Safety Interlock FSM (OVLD / Cooldown / E-Stop Ack)** | **3 / 3 Unit Tests** | `100%` | **PASS** |
| **STM32 ↔ ESP32-S3 CRC-16 Bit-Flip Rejection** | **`40 / 40` bytes (`100%`)** | `100%` | **PASS** |
| **Cross-Language Parity (C99 Encoder ↔ Python PC Tool)** | **3 / 3 Valid + 1 / 1 Reject** | Bit-Exact | **PASS** |

---

## Repository Structure

```text
AGRI-CORE/
├── docs/images/              # 6-layer PCB 3D/routing, SolidWorks enclosure, SPICE waveforms
├── prefab_audit/             # Phase 1 Pre-Fab Audit Report & consolidated 817-part Master BOM
├── spice/                    # Real Ngspice .cir decks, metrics CSV & Interactive HTML Oscilloscope
├── firmware/
│   ├── core/                 # Portable C99 BIST, 4-State EKF, FCS-EMPC, Safety FSM, CRC-16 Link
│   ├── stm32h563/            # Verified PinMux (BLK02_FN03), ADS124S08 & Safety Actuator drivers
│   ├── esp32s3/              # CRC-16 telemetry parser & 256-packet offline ring buffer
│   └── sil_test/             # Host C99 Software-in-the-Loop test harness & verification CSV
└── bringup_hil/              # Rev.1 Smoke-Test Bring-Up Runbook & Python PC Diagnostic/HIL Console
```

---

## Publication & Status

- **Hardware Architecture Preprint (Published):** Phan, T. D. K. (2026). *AGRI-CORE: A 6-Layer Industrial Multi-Sensor Precision Agriculture Controller with Galvanic Isolation, Built-In Self-Test (BIST), and Hardware Safety Interlock.* Zenodo. DOI: [10.5281/zenodo.25561303](https://doi.org/10.5281/zenodo.25561303)
- **Current Project Stage:** Pre-Fab hardware audit, Ngspice verification, Embedded C99 SIL verification, and Bring-Up/HIL tooling complete; next milestone is Rev.1 PCB fabrication, board bring-up, and live greenhouse validation.

---

## License

Firmware, SPICE decks, and verification tooling in this repository are released under the **MIT License** (see [`LICENSE`](LICENSE)). Proprietary native Altium `.PcbDoc`/`.SchDoc` manufacturing source files are maintained separately.
